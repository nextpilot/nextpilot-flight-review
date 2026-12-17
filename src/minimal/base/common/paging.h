#pragma once

// 对位 VSCode `src/vs/base/common/paging.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 搬入：`IPager`（:14）、`IIterativePage`（:21）、`IIterativePager`（:26）、`IPageIterator`（:31）、
// `IPage`（:38）、`createPage`（:46）、`IPagedModel`（:59）、`singlePagePager`（:67）、
// `PagedModel`（:78）、`DelayedPagedModel`（:160）、`PageIteratorPager`（:204）、
// `IterativePagedModel`（:280）、`mapPager`（:385）。
//
// 承载差异（如实标注）：
//   - 基准 `Promise<T>` 落 `std::shared_ptr<base::Deferred<T>>`（本仓异步惯例）；
//     `Promise<void>` 落 `std::shared_ptr<base::Deferred<std::monostate>>`（Deferred 必须带值对象）；
//     基准 `Promise<T> | null` 的 null 落空 `shared_ptr`。
//   - 基准 `.then(onFulfilled, onRejected)` / `.finally(fn)` / `await` 落"订阅 Deferred 两条终态事件"：
//     TerminalEvent 对晚订阅不重放，故每处订阅前先判 `isSettled()` 走一次同步路径；`finally` 的
//     "无论成败都执行"落两条终态共用同一个收尾函数。
//   - 基准 `async/await`（`loadPagesUntil`、`loadNextPage`）落递归 `std::function` 续延。
//   - 基准 `setTimeout` / `clearTimeout`（`DelayedPagedModel`）落 `QTimer::singleShot` + 取消标志：
//     基准 clearTimeout 让回调不再执行，此处同样让回调空转返回（差异仅为已排定的空回调仍存在）。
//   - 基准 `throw new Error(msg)` 落 `throw foundation::Error(msg)`；Promise 内的
//     `throw new CancellationError()` 落 `reject(QString::fromUtf8(foundation::canceledName))`
//     （对位 CancellationError 的 message 语义）。
//   - 基准 `interface` 落可直接实现的抽象类；`IPage<T>` 是基准内部（非导出）载体，仍按基准同名承载。
//   - 基准 `pages: IPage<T>[]` 里被闭包捕获的页对象落 `std::shared_ptr<IPage<T>>`（闭包保活）。
//   - 基准 `getNextPage(...): Promise<IPageIterator<T>>` 落
//     `Deferred<std::shared_ptr<IPageIterator<T>>>`：接口类无值语义，必须按引用保活。
//   - 基准对象字面量（`singlePagePager` 的返回、`mapPager` 的返回）落函数内局部类实现接口，
//     与 json.h 的 `createScanner` 同一做法，不自造模块级具名类型。
//   - 基准 `Array.isArray(arg)` 分派落构造函数重载（`IPager<T>` 与 `T[]` 两支）。
//   - `pageSize` 必须 > 0：基准除以 0 得 `Infinity` 属退化路径，C++ 整数除零未定义，不额外承载。
//   - 取消令牌按基准的引用语义传递：调用方须保证 token 在被观察期间存活（同 cancellation.h）。
//   - 基准 `Promise.then(() => page.elements[i])` 在越界时得 `undefined`；C++ 落 `T{}`。

#include "base/common/cancellation.h"
#include "base/common/errors.h"
#include "base/common/event.h"
#include "base/common/lifecycle.h"

#include <QString>
#include <QTimer>

#include <cmath>
#include <functional>
#include <memory>
#include <set>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// paging.ts:14 `export interface IPager<T>`：无状态分页集合抽象。
template <typename T> class IPager
{
public:
    virtual ~IPager() = default;

    virtual std::vector<T> firstPage() const = 0;
    virtual int total() const = 0;
    virtual int pageSize() const = 0;
    virtual std::shared_ptr<Deferred<std::vector<T>>>
    getPage(int pageIndex, const foundation::CancellationToken &cancellationToken) = 0;
};

// paging.ts:21 `export interface IIterativePage<T>`
template <typename T> struct IIterativePage
{
    std::vector<T> items;
    bool hasMore;
};

// paging.ts:26 `export interface IIterativePager<T>`
template <typename T> class IIterativePager
{
public:
    virtual ~IIterativePager() = default;

    virtual const IIterativePage<T> &firstPage() const = 0;
    virtual std::shared_ptr<Deferred<IIterativePage<T>>>
    getNextPage(const foundation::CancellationToken &cancellationToken) = 0;
};

// paging.ts:31 `export interface IPageIterator<T>`
template <typename T> class IPageIterator
{
public:
    virtual ~IPageIterator() = default;

    virtual std::vector<T> elements() const = 0;
    virtual int total() const = 0;
    virtual bool hasNextPage() const = 0;
    virtual std::shared_ptr<Deferred<std::shared_ptr<IPageIterator<T>>>>
    getNextPage(const foundation::CancellationToken &cancellationToken) = 0;
};

// paging.ts:38 `interface IPage<T>`（基准模块内部载体）
template <typename T> struct IPage
{
    bool isResolved;
    std::shared_ptr<Deferred<std::monostate>> promise; // 基准 `Promise<void> | null`
    std::unique_ptr<foundation::CancellationTokenSource> cts;
    std::set<int> promiseIndexes;
    std::vector<T> elements;
};

// paging.ts:46 `function createPage<T>(elements?: T[])`
template <typename T> IPage<T> createPage(const std::vector<T> *elements = nullptr)
{
    IPage<T> page;
    page.isResolved = elements != nullptr;
    page.promise = nullptr;
    page.cts = nullptr;
    page.elements = elements != nullptr ? *elements : std::vector<T>();
    return page;
}

// paging.ts:59 `export interface IPagedModel<T>`
template <typename T> class IPagedModel
{
public:
    virtual ~IPagedModel() = default;

    virtual int length() const = 0;
    virtual foundation::Event<int> onDidIncrementLength() const = 0;
    virtual bool isResolved(int index) const = 0;
    virtual T get(int index) const = 0;
    virtual std::shared_ptr<Deferred<T>> resolve(int index, const foundation::CancellationToken &cancellationToken) = 0;
};

// paging.ts:67 `export function singlePagePager<T>(elements)`
template <typename T> std::shared_ptr<IPager<T>> singlePagePager(const std::vector<T> &elements)
{
    // 基准返回对象字面量：此处用函数内局部类对位，不自造模块级具名类型。
    class SinglePagePager final : public IPager<T>
    {
    public:
        explicit SinglePagePager(const std::vector<T> &page) : m_firstPage(page) {}

        std::vector<T> firstPage() const override { return m_firstPage; }
        int total() const override { return static_cast<int>(m_firstPage.size()); }
        int pageSize() const override { return static_cast<int>(m_firstPage.size()); }
        std::shared_ptr<Deferred<std::vector<T>>>
        getPage(int pageIndex, const foundation::CancellationToken &cancellationToken) override
        {
            Q_UNUSED(pageIndex);
            Q_UNUSED(cancellationToken);
            auto resolved = std::make_shared<Deferred<std::vector<T>>>();
            resolved->resolve(std::make_shared<std::vector<T>>(m_firstPage));
            return resolved;
        }

    private:
        std::vector<T> m_firstPage;
    };

    return std::make_shared<SinglePagePager>(elements);
}

// paging.ts:78 `export class PagedModel<T> implements IPagedModel<T>`
template <typename T> class PagedModel final : public IPagedModel<T>
{
public:
    // 基准 `constructor(arg: IPager<T> | T[])`：两支由重载承载。
    explicit PagedModel(std::shared_ptr<IPager<T>> pager) : m_pager(std::move(pager))
    {
        const int totalPages = static_cast<int>(
            std::ceil(static_cast<double>(m_pager->total()) / static_cast<double>(m_pager->pageSize())));

        const std::vector<T> firstPage = m_pager->firstPage();
        m_pages.push_back(std::make_shared<IPage<T>>(createPage(&firstPage)));
        for (int i = 0; i < totalPages - 1; i++)
            m_pages.push_back(std::make_shared<IPage<T>>(createPage<T>()));
    }

    explicit PagedModel(const std::vector<T> &elements) : PagedModel(singlePagePager(elements)) {}

    int length() const override { return m_pager->total(); }

    // 基准 `readonly onDidIncrementLength = Event.None`
    foundation::Event<int> onDidIncrementLength() const override { return foundation::eventNone<int>(); }

    bool isResolved(int index) const override
    {
        const int pageIndex = static_cast<int>(std::floor(static_cast<double>(index) / m_pager->pageSize()));
        const std::shared_ptr<IPage<T>> page = m_pages[pageIndex];

        return page->isResolved;
    }

    T get(int index) const override
    {
        const int pageIndex = static_cast<int>(std::floor(static_cast<double>(index) / m_pager->pageSize()));
        const int indexInPage = index % m_pager->pageSize();
        const std::shared_ptr<IPage<T>> page = m_pages[pageIndex];

        return page->elements[indexInPage];
    }

    std::shared_ptr<Deferred<T>> resolve(int index, const foundation::CancellationToken &cancellationToken) override
    {
        auto result = std::make_shared<Deferred<T>>();

        if (cancellationToken.isCancellationRequested())
        {
            result->reject(QString::fromUtf8(foundation::canceledName));
            return result;
        }

        const int pageIndex = static_cast<int>(std::floor(static_cast<double>(index) / m_pager->pageSize()));
        const int indexInPage = index % m_pager->pageSize();
        const std::shared_ptr<IPage<T>> page = m_pages[pageIndex];

        if (page->isResolved)
        {
            result->resolve(std::make_shared<T>(page->elements[indexInPage]));
            return result;
        }

        // 基准 `page.promise` 是 `.then(...)` 之后的 Promise<void>；此处 chain 承担该链，
        // 载荷（本页元素）由 loadPromise 保活。局部 promise 持有链引用：同步 settle 时
        // 页字段已被清空（基准靠微任务保证非同步），故后续必须用局部引用而非页字段。
        std::shared_ptr<Deferred<std::monostate>> promise = page->promise;

        if (!promise)
        {
            page->cts = std::make_unique<foundation::CancellationTokenSource>();
            const std::shared_ptr<Deferred<std::vector<T>>> loadPromise =
                m_pager->getPage(pageIndex, page->cts->token());

            auto chain = std::make_shared<Deferred<std::monostate>>();
            page->promise = chain;
            promise = chain;

            const std::function<void(const QString &)> onLoaded = [page, loadPromise, chain](const QString &reason) {
                if (!reason.isNull())
                {
                    page->isResolved = false;
                    page->promise = nullptr;
                    page->cts = nullptr;
                    chain->reject(reason);
                    return;
                }

                page->elements = *loadPromise->object();
                page->isResolved = true;
                page->promise = nullptr;
                page->cts = nullptr;
                chain->resolve(std::make_shared<std::monostate>());
            };

            if (loadPromise->isSettled())
            {
                onLoaded(loadPromise->rejectionReason());
            }
            else
            {
                loadPromise->onDidResolve()(
                    [onLoaded](const AsyncResolvedEvent<std::vector<T>> &) { onLoaded(QString()); });
                loadPromise->onDidReject()([onLoaded](const QString &reason) { onLoaded(reason); });
            }
        }

        // 基准 `cancellationToken.onCancellationRequested(...)`：最后一个等待者退出时取消整页。
        auto listener = std::make_shared<std::unique_ptr<IDisposable>>();
        *listener = cancellationToken.onCancellationRequested()([page, index]() {
            if (!page->cts)
                return;

            page->promiseIndexes.erase(index);

            if (page->promiseIndexes.empty())
                page->cts->cancel();
        });

        page->promiseIndexes.insert(index);

        // 基准 `page.promise.then(() => page.elements[indexInPage]).finally(() => listener.dispose())`
        const std::function<void()> onFulfilled = [page, indexInPage, result, listener]() {
            if (indexInPage < static_cast<int>(page->elements.size()))
                result->resolve(std::make_shared<T>(page->elements[indexInPage]));
            else
                result->resolve(std::make_shared<T>(T{})); // 基准越界得 undefined
            if (*listener)
                (*listener)->dispose();
        };
        const std::function<void(const QString &)> onRejected = [result, listener](const QString &reason) {
            result->reject(reason);
            if (*listener)
                (*listener)->dispose();
        };

        if (promise->isSettled())
        {
            const QString reason = promise->rejectionReason();
            if (reason.isNull())
                onFulfilled();
            else
                onRejected(reason);
        }
        else
        {
            promise->onDidResolve()([onFulfilled](const AsyncResolvedEvent<std::monostate> &) { onFulfilled(); });
            promise->onDidReject()([onRejected](const QString &reason) { onRejected(reason); });
        }

        return result;
    }

private:
    std::shared_ptr<IPager<T>> m_pager;
    std::vector<std::shared_ptr<IPage<T>>> m_pages;
};

// paging.ts:160 `export class DelayedPagedModel<T> implements IPagedModel<T>`
template <typename T> class DelayedPagedModel final : public IPagedModel<T>
{
public:
    explicit DelayedPagedModel(std::shared_ptr<IPagedModel<T>> model, int timeout = 500)
        : m_model(std::move(model)), m_timeout(timeout)
    {
    }

    int length() const override { return m_model->length(); }
    foundation::Event<int> onDidIncrementLength() const override { return m_model->onDidIncrementLength(); }

    bool isResolved(int index) const override { return m_model->isResolved(index); }
    T get(int index) const override { return m_model->get(index); }

    std::shared_ptr<Deferred<T>> resolve(int index, const foundation::CancellationToken &cancellationToken) override
    {
        auto result = std::make_shared<Deferred<T>>();

        // 基准 `new Promise((c, e) => {...})`
        if (cancellationToken.isCancellationRequested())
        {
            result->reject(QString::fromUtf8(foundation::canceledName));
            return result;
        }

        auto cleared = std::make_shared<bool>(false); // 基准 clearTimeout 后的"回调不再执行"
        auto timeoutCancellation = std::make_shared<std::unique_ptr<IDisposable>>();

        QTimer::singleShot(m_timeout, [this, index, &cancellationToken, result, cleared, timeoutCancellation]() {
            if (*cleared)
                return;

            if (cancellationToken.isCancellationRequested())
            {
                result->reject(QString::fromUtf8(foundation::canceledName));
                return;
            }

            if (*timeoutCancellation)
                (*timeoutCancellation)->dispose();

            const std::shared_ptr<Deferred<T>> inner = m_model->resolve(index, cancellationToken);
            if (inner->isSettled())
            {
                const QString reason = inner->rejectionReason();
                if (reason.isNull())
                    result->resolve(std::make_shared<T>(*inner->object()));
                else
                    result->reject(reason);
                return;
            }
            inner->onDidResolve()(
                [result](const AsyncResolvedEvent<T> &e) { result->resolve(std::make_shared<T>(*e.object)); });
            inner->onDidReject()([result](const QString &reason) { result->reject(reason); });
        });

        *timeoutCancellation = cancellationToken.onCancellationRequested()([result, cleared, timeoutCancellation]() {
            *cleared = true;
            if (*timeoutCancellation)
                (*timeoutCancellation)->dispose();
            result->reject(QString::fromUtf8(foundation::canceledName));
        });

        return result;
    }

private:
    std::shared_ptr<IPagedModel<T>> m_model;
    int m_timeout;
};

// paging.ts:204 `export class PageIteratorPager<T> implements IPager<T>`
template <typename T> class PageIteratorPager final : public IPager<T>
{
public:
    explicit PageIteratorPager(std::shared_ptr<IPageIterator<T>> initialIterator)
        : m_currentIterator(std::move(initialIterator))
    {
        m_firstPage = m_currentIterator->elements();
        m_pageSize = static_cast<int>(m_currentIterator->elements().size());
        if (m_pageSize == 0)
            m_pageSize = 1; // Use first page size as page size
        m_cachedPages.push_back(m_firstPage);
        m_isComplete = !m_currentIterator->hasNextPage();
        m_total = m_currentIterator->total();
    }

    std::vector<T> firstPage() const override { return m_firstPage; }
    int total() const override { return m_total; }
    int pageSize() const override { return m_pageSize; }

    std::shared_ptr<Deferred<std::vector<T>>> getPage(int pageIndex,
                                                      const foundation::CancellationToken &cancellationToken) override
    {
        auto result = std::make_shared<Deferred<std::vector<T>>>();

        if (cancellationToken.isCancellationRequested())
        {
            result->reject(QString::fromUtf8(foundation::canceledName));
            return result;
        }

        // If we already have this page cached, return it
        if (pageIndex < static_cast<int>(m_cachedPages.size()))
        {
            result->resolve(std::make_shared<std::vector<T>>(m_cachedPages[pageIndex]));
            return result;
        }

        // If we're complete and don't have this page, it doesn't exist
        if (m_isComplete)
        {
            result->reject(outOfBoundsMessage(pageIndex));
            return result;
        }

        // Check if there's already a pending request that will load this index
        // (any pending request for an index >= our requested index)
        // 基准 Map 按插入序遍历，故用有序对列表承载（std::map 会按 key 升序，偏离基准）。
        std::shared_ptr<Deferred<std::monostate>> promise;
        for (const auto &pending : m_pendingRequests)
        {
            if (pending.first >= pageIndex)
            {
                promise = pending.second;
                break;
            }
        }

        if (!promise)
        {
            promise = loadPagesUntil(pageIndex, cancellationToken);
            m_pendingRequests.emplace_back(pageIndex, promise);
        }

        const std::shared_ptr<Deferred<std::monostate>> awaited = promise;
        const std::function<void(const QString &)> settle = [this, pageIndex, result](const QString &reason) {
            const bool failed = !reason.isNull();
            erasePendingRequest(pageIndex); // 基准 try/finally
            if (failed)
            {
                result->reject(reason);
                return;
            }
            if (pageIndex >= static_cast<int>(m_cachedPages.size()))
            {
                result->reject(outOfBoundsMessage(pageIndex));
                return;
            }
            result->resolve(std::make_shared<std::vector<T>>(m_cachedPages[pageIndex]));
        };

        if (awaited->isSettled())
        {
            settle(awaited->rejectionReason());
        }
        else
        {
            const std::function<void(const QString &)> onDone = [settle](const QString &reason) { settle(reason); };
            awaited->onDidResolve()([onDone](const AsyncResolvedEvent<std::monostate> &) { onDone(QString()); });
            awaited->onDidReject()([onDone](const QString &reason) { onDone(reason); });
        }

        return result;
    }

private:
    void erasePendingRequest(int pageIndex)
    {
        for (auto it = m_pendingRequests.begin(); it != m_pendingRequests.end(); ++it)
        {
            if (it->first == pageIndex)
            {
                m_pendingRequests.erase(it);
                return;
            }
        }
    }

    QString outOfBoundsMessage(int pageIndex) const
    {
        return QStringLiteral("Page %1 is out of bounds. Total pages: %2").arg(pageIndex).arg(m_cachedPages.size());
    }

    // 基准 `private async loadPagesUntil(targetPageIndex, cancellationToken): Promise<void>`
    std::shared_ptr<Deferred<std::monostate>> loadPagesUntil(int targetPageIndex,
                                                             const foundation::CancellationToken &cancellationToken)
    {
        auto promise = std::make_shared<Deferred<std::monostate>>();
        auto step = std::make_shared<std::function<void()>>();

        *step = [this, targetPageIndex, &cancellationToken, promise, step]() {
            if (!(targetPageIndex >= static_cast<int>(m_cachedPages.size()) && m_currentIterator->hasNextPage()))
            {
                if (!m_currentIterator->hasNextPage())
                    m_isComplete = true;
                promise->resolve(std::make_shared<std::monostate>());
                return;
            }

            if (cancellationToken.isCancellationRequested())
            {
                promise->reject(QString::fromUtf8(foundation::canceledName));
                return;
            }

            const std::shared_ptr<Deferred<std::shared_ptr<IPageIterator<T>>>> next =
                m_currentIterator->getNextPage(cancellationToken);

            const std::function<void(const QString &)> onSettled = [this, promise, step](const QString &reason) {
                if (!reason.isNull())
                {
                    promise->reject(reason);
                    return;
                }
                m_cachedPages.push_back(m_currentIterator->elements());
                (*step)();
            };

            if (next->isSettled())
            {
                const QString reason = next->rejectionReason();
                if (reason.isNull())
                    m_currentIterator = *next->object();
                onSettled(reason);
            }
            else
            {
                next->onDidResolve()([this, onSettled](const AsyncResolvedEvent<std::shared_ptr<IPageIterator<T>>> &e) {
                    m_currentIterator = *e.object;
                    onSettled(QString());
                });
                next->onDidReject()([onSettled](const QString &reason) { onSettled(reason); });
            }
        };

        (*step)();

        return promise;
    }

    std::vector<std::vector<T>> m_cachedPages;
    std::shared_ptr<IPageIterator<T>> m_currentIterator;
    bool m_isComplete = false;
    std::vector<std::pair<int, std::shared_ptr<Deferred<std::monostate>>>> m_pendingRequests;

    std::vector<T> m_firstPage;
    int m_pageSize = 0;
    int m_total = 0;
};

// paging.ts:280 `export class IterativePagedModel<T> implements IPagedModel<T>`
template <typename T> class IterativePagedModel final : public IPagedModel<T>
{
public:
    explicit IterativePagedModel(std::shared_ptr<IIterativePager<T>> pager) : m_pager(std::move(pager))
    {
        m_items = m_pager->firstPage().items;
        m_hasNextPage = m_pager->firstPage().hasMore;
    }

    foundation::Event<int> onDidIncrementLength() const override { return m_onDidIncrementLength.event(); }

    // 基准注释：Returns actual length + 1 if there are more pages (sentinel approach)
    int length() const override { return static_cast<int>(m_items.size()) + (m_hasNextPage ? 1 : 0); }

    // 基准注释：Sentinel item is never resolved - it triggers loading
    bool isResolved(int index) const override
    {
        if (index == static_cast<int>(m_items.size()) && m_hasNextPage)
            return false; // This will trigger resolve() call
        return index < static_cast<int>(m_items.size());
    }

    T get(int index) const override
    {
        if (index < static_cast<int>(m_items.size()))
            return m_items[index];
        throw foundation::Error(QStringLiteral("Item not resolved yet"));
    }

    // 基准注释：When sentinel item is accessed, load next page
    std::shared_ptr<Deferred<T>> resolve(int index, const foundation::CancellationToken &cancellationToken) override
    {
        auto result = std::make_shared<Deferred<T>>();

        if (cancellationToken.isCancellationRequested())
        {
            result->reject(QString::fromUtf8(foundation::canceledName));
            return result;
        }

        // After loading, the requested index should now be valid
        const std::function<void()> finish = [this, index, result]() {
            if (index < static_cast<int>(m_items.size()))
            {
                result->resolve(std::make_shared<T>(m_items[index]));
                return;
            }
            result->reject(QStringLiteral("Index out of bounds"));
        };

        // If trying to resolve the sentinel item, load next page
        if (index == static_cast<int>(m_items.size()) && m_hasNextPage)
        {
            const std::shared_ptr<Deferred<std::monostate>> loading = loadNextPage(cancellationToken);
            if (loading->isSettled())
            {
                const QString reason = loading->rejectionReason();
                if (reason.isNull())
                    finish();
                else
                    result->reject(reason);
            }
            else
            {
                loading->onDidResolve()([finish](const AsyncResolvedEvent<std::monostate> &) { finish(); });
                loading->onDidReject()([result](const QString &reason) { result->reject(reason); });
            }
            return result;
        }

        finish();
        return result;
    }

    void dispose() { m_onDidIncrementLength.dispose(); }

private:
    // 基准 `private async loadNextPage(cancellationToken): Promise<void>`
    std::shared_ptr<Deferred<std::monostate>> loadNextPage(const foundation::CancellationToken &cancellationToken)
    {
        auto promise = std::make_shared<Deferred<std::monostate>>();

        if (!m_hasNextPage)
        {
            promise->resolve(std::make_shared<std::monostate>());
            return promise;
        }

        // If already loading, return the cached promise
        if (m_loadingPromise)
        {
            const std::shared_ptr<Deferred<std::monostate>> loading = m_loadingPromise;
            if (loading->isSettled())
            {
                const QString reason = loading->rejectionReason();
                if (reason.isNull())
                    promise->resolve(std::make_shared<std::monostate>());
                else
                    promise->reject(reason);
            }
            else
            {
                loading->onDidResolve()([promise](const AsyncResolvedEvent<std::monostate> &) {
                    promise->resolve(std::make_shared<std::monostate>());
                });
                loading->onDidReject()([promise](const QString &reason) { promise->reject(reason); });
            }
            return promise;
        }

        const std::shared_ptr<Deferred<IIterativePage<T>>> pagePromise = m_pager->getNextPage(cancellationToken);

        // 基准 `this.loadingPromise = pagePromise.then(page => {...}, err => {...})`：
        // loadingPromise 是链式之后的新 Promise，故先建链对象再订阅；载荷由 pagePromise 保活。
        auto chained = std::make_shared<Deferred<std::monostate>>();
        m_loadingPromise = chained;

        const std::function<void(const QString &)> onSettled = [this, chained, pagePromise](const QString &reason) {
            if (!reason.isNull())
            {
                m_loadingPromise = nullptr;
                chained->reject(reason);
                return;
            }

            const IIterativePage<T> &page = *pagePromise->object();
            m_items.insert(m_items.end(), page.items.begin(), page.items.end());
            m_hasNextPage = page.hasMore;

            // Clear the loading promise before firing the event
            // so that event handlers can trigger loading the next page if needed
            m_loadingPromise = nullptr;

            // Fire length update event
            m_onDidIncrementLength.fire(length());

            chained->resolve(std::make_shared<std::monostate>());
        };

        if (pagePromise->isSettled())
        {
            onSettled(pagePromise->rejectionReason());
        }
        else
        {
            pagePromise->onDidResolve()(
                [onSettled](const AsyncResolvedEvent<IIterativePage<T>> &) { onSettled(QString()); });
            pagePromise->onDidReject()([onSettled](const QString &reason) { onSettled(reason); });
        }

        // 基准 `await this.loadingPromise`
        const std::shared_ptr<Deferred<std::monostate>> loading = chained;
        if (loading->isSettled())
        {
            const QString reason = loading->rejectionReason();
            if (reason.isNull())
                promise->resolve(std::make_shared<std::monostate>());
            else
                promise->reject(reason);
        }
        else
        {
            loading->onDidResolve()([promise](const AsyncResolvedEvent<std::monostate> &) {
                promise->resolve(std::make_shared<std::monostate>());
            });
            loading->onDidReject()([promise](const QString &reason) { promise->reject(reason); });
        }

        return promise;
    }

    std::vector<T> m_items;
    bool m_hasNextPage = true;
    foundation::Emitter<int> m_onDidIncrementLength;
    std::shared_ptr<Deferred<std::monostate>> m_loadingPromise;

    std::shared_ptr<IIterativePager<T>> m_pager;
};

// paging.ts:385 `export function mapPager<T, R>(pager, fn)`
template <typename T, typename R>
std::shared_ptr<IPager<R>> mapPager(std::shared_ptr<IPager<T>> pager, const std::function<R(const T &)> &fn)
{
    // 基准返回对象字面量：此处用函数内局部类对位。
    class MappedPager final : public IPager<R>
    {
    public:
        MappedPager(std::shared_ptr<IPager<T>> source, std::function<R(const T &)> map)
            : m_source(std::move(source)), m_map(std::move(map))
        {
            for (const T &element : m_source->firstPage())
                m_firstPage.push_back(m_map(element));
        }

        std::vector<R> firstPage() const override { return m_firstPage; }
        int total() const override { return m_source->total(); }
        int pageSize() const override { return m_source->pageSize(); }

        std::shared_ptr<Deferred<std::vector<R>>> getPage(int pageIndex,
                                                          const foundation::CancellationToken &token) override
        {
            auto mapped = std::make_shared<Deferred<std::vector<R>>>();
            const std::shared_ptr<Deferred<std::vector<T>>> inner = m_source->getPage(pageIndex, token);

            const std::function<void(std::vector<T> *)> onResolved = [this, mapped](std::vector<T> *elements) {
                auto result = std::make_shared<std::vector<R>>();
                result->reserve(elements->size());
                for (const T &element : *elements)
                    result->push_back(m_map(element));
                mapped->resolve(result);
            };

            if (inner->isSettled())
            {
                const QString reason = inner->rejectionReason();
                if (reason.isNull())
                    onResolved(inner->object());
                else
                    mapped->reject(reason);
            }
            else
            {
                inner->onDidResolve()(
                    [onResolved](const AsyncResolvedEvent<std::vector<T>> &e) { onResolved(e.object); });
                inner->onDidReject()([mapped](const QString &reason) { mapped->reject(reason); });
            }

            return mapped;
        }

    private:
        std::shared_ptr<IPager<T>> m_source;
        std::function<R(const T &)> m_map;
        std::vector<R> m_firstPage;
    };

    return std::make_shared<MappedPager>(std::move(pager), fn);
}

} // namespace nextpilot::plotscope::base
