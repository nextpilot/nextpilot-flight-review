#pragma once

// 对位 VSCode base/common/lifecycle.ts：Disposable 家族（工作台基础设施）。
// C++ 承载：TS 的 IDisposable/toDisposable/DisposableStore 用 std::function + 容器实现；
// Qt 依赖只有 QString（Promise 终态原因字符串），不含任何 QWidget，headless 可用。

#include <QString>

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位基准 lifecycle.ts:312 IDisposable。
class IDisposable
{
public:
    virtual ~IDisposable() = default;
    // 撤销本次注册；幂等（二次调用无效果）。
    virtual void dispose() = 0;
};

// 对位基准 lifecycle.ts:405 toDisposable(fn)：把 lambda 包成 IDisposable。
class LambdaDisposable final : public IDisposable
{
public:
    explicit LambdaDisposable(std::function<void()> fn) : m_fn(std::move(fn)) {}
    void dispose() override
    {
        if (m_fn)
        {
            auto fn = std::move(m_fn);
            m_fn = nullptr;
            fn();
        }
    }

private:
    std::function<void()> m_fn;
};

inline std::unique_ptr<IDisposable> toDisposable(std::function<void()> fn)
{
    return std::make_unique<LambdaDisposable>(std::move(fn));
}

// 对位基准 lifecycle.ts:416 DisposableStore：持有并批量释放一组 IDisposable。
// C++ 持有 std::shared_ptr 以匹配基准"注册即移交所有权"语义（调用方 new 后交 store）。
class DisposableStore final : public IDisposable
{
public:
    DisposableStore() = default;
    DisposableStore(const DisposableStore &) = delete;
    DisposableStore &operator=(const DisposableStore &) = delete;

    template <typename T, typename = std::enable_if_t<std::is_base_of_v<IDisposable, std::decay_t<T>>>>
    T *add(T *disposable)
    {
        if (!disposable)
            return disposable;
        if (m_isDisposed)
        {
            // 对位基准 add()：已 dispose 时入参立即释放（避免泄漏）。
            disposable->dispose();
            return disposable;
        }
        m_disposables.emplace_back(disposable);
        return disposable;
    }

    template <typename T, typename = std::enable_if_t<std::is_base_of_v<IDisposable, std::decay_t<T>>>>
    std::shared_ptr<T> add(std::shared_ptr<T> disposable)
    {
        if (!disposable)
            return disposable;
        if (m_isDisposed)
        {
            disposable->dispose();
            return disposable;
        }
        m_disposables.emplace_back(disposable);
        return disposable;
    }

    // 对位基准 dispose()：幂等（_isDisposed 短路），标记后 clear 内容。
    void dispose() override
    {
        if (m_isDisposed)
            return;
        m_isDisposed = true;
        clear();
    }

    // 对位基准 clear()：只释放内容，不标记 disposed（可继续 add）。
    void clear()
    {
        auto disposables = std::move(m_disposables);
        m_disposables.clear();
        for (auto &d : disposables)
            if (d)
                d->dispose();
    }

    bool isDisposed() const { return m_isDisposed; }

private:
    std::vector<std::shared_ptr<IDisposable>> m_disposables;
    bool m_isDisposed = false;
};

// 对位基准 lifecycle.ts:565 MutableDisposable：持有可替换的单个 IDisposable。
template <typename T> class MutableDisposable final : public IDisposable
{
public:
    MutableDisposable() = default;
    MutableDisposable(const MutableDisposable &) = delete;
    MutableDisposable &operator=(const MutableDisposable &) = delete;

    // 对位基准 MutableDisposable.value setter：已 dispose 或与当前值相等时为 no-op。
    void set(std::shared_ptr<T> value)
    {
        if (m_isDisposed || value == m_value)
            return;
        if (m_value)
            m_value->dispose();
        m_value = std::move(value);
    }

    T *value() const { return m_isDisposed ? nullptr : m_value.get(); }

    void clear() { set(nullptr); }

    void dispose() override
    {
        if (m_isDisposed)
            return;
        m_isDisposed = true;
        if (m_value)
            m_value->dispose();
        m_value.reset();
    }

private:
    std::shared_ptr<T> m_value;
    bool m_isDisposed = false;
};

// 对位基准 lifecycle.ts:526 Disposable：register/dispose 成对，派生类经 register 托管。
class Disposable : public IDisposable
{
public:
    Disposable() = default;
    Disposable(const Disposable &) = delete;
    Disposable &operator=(const Disposable &) = delete;
    ~Disposable() override { dispose(); }

    template <typename T, typename = std::enable_if_t<std::is_base_of_v<IDisposable, std::decay_t<T>>>>
    T *registerDisposable(T *disposable)
    {
        return m_store.add(disposable);
    }

    void dispose() override { m_store.dispose(); }

private:
    DisposableStore m_store;
};

// 对位基准 Promise fulfilled 的 resolve value：事件载荷。
// C++ 无语言级 Promise，基准 resolve(value) 以事件载荷承载（见本文件 AsyncReferenceCollection 段）。
template <typename T> struct AsyncResolvedEvent
{
    T *object = nullptr;
};

// 对位基准 lifecycle.ts:682 IReference<T> extends IDisposable：唯一借条接口。
// 基准 acquire() 返回 IReference<T>（ReferenceCollection<Promise<T>> 展开后仍是它），
// 故同步/异步两条路径共用本接口，不另设名字：
//   - 基准 readonly object: T → C++ T*（异步未解析时为空，属已登记的 Promise 展开差异）；
//   - onDidResolve/onDidReject 承载基准 Promise 两条终态，是 C++ 事件化差异。
// 事件签名与 foundation::Event 结构同构（Event<T> = 同形 std::function），在此以
// 等价 std::function 写出，避免 lifecycle.h ↔ event.h 的 include 环。
// 与基准一致：调用方拿到 reference 后借 object，用完 dispose，不得直接持有对象所有权。
template <typename T> class IReference
{
public:
    virtual ~IReference() = default;
    // 未解析时为空（异步）；同步引用构造即就绪，始终非空。
    virtual T *object() = 0;

    using ResolveListener = std::function<void(const AsyncResolvedEvent<T> &)>;
    using RejectListener = std::function<void(const QString &)>;
    virtual std::function<std::unique_ptr<IDisposable>(ResolveListener)> onDidResolve() const = 0;
    virtual std::function<std::unique_ptr<IDisposable>(RejectListener)> onDidReject() const = 0;

    // 幂等。未解析时取消等待，已解析时归还引用。
    virtual void dispose() = 0;
};

// 同步引用句柄：对位基准 ReferenceCollection<T>.acquire() 返回的 IReference<T>。
// 构造即就绪，故 onDidResolve 晚订阅也立即重放一次，onDidReject 永不触发。
template <typename T> class Reference final : public IReference<T>
{
public:
    using ReleaseFn = std::function<void()>;
    using ResolveListener = typename IReference<T>::ResolveListener;
    using RejectListener = typename IReference<T>::RejectListener;
    Reference(T *object, ReleaseFn release) : m_object(object), m_release(std::move(release)) {}
    ~Reference() override
    {
        if (m_release)
            m_release();
    }
    Reference(const Reference &) = delete;
    Reference &operator=(const Reference &) = delete;

    T *object() override { return m_object; }

    std::function<std::unique_ptr<IDisposable>(ResolveListener)> onDidResolve() const override
    {
        return [this](ResolveListener listener) -> std::unique_ptr<IDisposable> {
            if (listener)
                listener(AsyncResolvedEvent<T>{m_object});
            return toDisposable([] {});
        };
    }

    std::function<std::unique_ptr<IDisposable>(RejectListener)> onDidReject() const override
    {
        return [](RejectListener) -> std::unique_ptr<IDisposable> { return toDisposable([] {}); };
    }

    void dispose() override
    {
        if (m_release)
        {
            auto fn = std::move(m_release);
            m_release = nullptr;
            fn();
        }
    }

private:
    T *m_object = nullptr;
    ReleaseFn m_release;
};

// 对位基准 lifecycle.ts:684 ReferenceCollection<T>：按 key 共享对象 + 引用计数。
// 逐字对齐 acquire 语义：references.get(key) → 无则 {counter:0, object:create()} →
// const {object} → dispose=createSingleCallFunction(--counter===0 ? destroy+delete) → counter++ →
// 返回 {object, dispose}。
//
// C++ 承载：整个集合状态装进 shared_ptr<State>（map + 两个虚钩子由派生类实现，钩子经 this
// 调用）。dispose 回调只持 weak_ptr<State> + key：State 已析构（collection 先死）则 no-op，
// 否则在 State 内完成 --counter / destroy / erase，避免 this 悬空。dispose 幂等由 Reference
// 的 ReleaseFn move 语义保证（见上）。
template <typename T> class ReferenceCollection
{
public:
    ReferenceCollection() : m_state(std::make_shared<State>()) {}
    virtual ~ReferenceCollection() = default;
    ReferenceCollection(const ReferenceCollection &) = delete;
    ReferenceCollection &operator=(const ReferenceCollection &) = delete;

    std::unique_ptr<IReference<T>> acquire(const std::string &key)
    {
        auto it = m_state->references.find(key);
        if (it == m_state->references.end())
            it = m_state->references.emplace(key, std::make_shared<Entry>(createReferencedObject(key))).first;

        const std::shared_ptr<Entry> reference = it->second; // const {object, counter}
        T *object = reference->object.get();
        ++reference->counter; // 对位基准 reference.counter++（在构造 dispose 之后、返回之前）

        std::weak_ptr<State> weakState = m_state;
        auto release = [this, weakState, key, reference] {
            auto state = weakState.lock();
            if (!state)
                return; // collection 已析构：对象随 State 一起释放，无需再 destroy
            if (--reference->counter == 0)
            {
                destroyReferencedObject(key, *reference->object);
                auto cur = state->references.find(key);
                if (cur != state->references.end() && cur->second == reference)
                    state->references.erase(cur);
            }
        };
        return std::make_unique<Reference<T>>(object, std::move(release));
    }

protected:
    virtual std::shared_ptr<T> createReferencedObject(const std::string &key) = 0;
    virtual void destroyReferencedObject(const std::string &key, T &object) = 0;

private:
    struct Entry
    {
        explicit Entry(std::shared_ptr<T> obj) : object(std::move(obj)) {}
        std::shared_ptr<T> object;
        std::size_t counter = 0;
    };
    struct State
    {
        std::unordered_map<std::string, std::shared_ptr<Entry>> references;
    };
    std::shared_ptr<State> m_state;
};

// 终态事件的极简订阅表：fire 一次后清空订阅（终态只结算一次）。订阅句柄只清自己那格，
// 因此退订、fire 之后退订、宿主先析构后句柄才释放都安全（句柄不反查宿主）。
// 基准这两条事件是 Promise 内建语义（.then/.catch 只结算一次）；C++ 无语言级 Promise，
// 在此用本地订阅表承载，不 include event.h —— 否则 lifecycle.h ↔ event.h 形成头文件环
//（event.h 需要本文件的 IDisposable/DisposableStore）。
template <typename P> class TerminalEvent
{
public:
    using Listener = std::function<void(const P &)>;

    // 订阅本事件（const：AsyncReference/Deferred 的 onDidXxx 都是 const 观察方法）。
    std::unique_ptr<IDisposable> add(Listener listener) const
    {
        if (!listener)
            return toDisposable([] {});
        auto slot = std::make_shared<Slot>();
        slot->listener = std::move(listener);
        m_slots.push_back(slot);
        return toDisposable([slot] { slot->listener = nullptr; });
    }

    void fire(const P &payload)
    {
        // 变量名避开 Qt 的 slots 宏（展开为空，会把 for-range 打坏）。
        auto pending = std::move(m_slots);
        m_slots.clear();
        for (auto &slot : pending)
        {
            auto listener = slot->listener;
            slot->listener = nullptr;
            if (listener)
                listener(payload);
        }
    }

private:
    struct Slot
    {
        Listener listener;
    };
    mutable std::vector<std::shared_ptr<Slot>> m_slots; // add() 是 const，靠 mutable 追加订阅
};

// 每个 key 一份的延迟值：持有对象所有权 + 两个终态事件。
// 对位 ReferenceCollection<Promise<T>> 里的 Promise 格（Promise<T> 的 C++ 承载）。
template <typename T> class Deferred final
{
public:
    using ResolveListener = typename IReference<T>::ResolveListener;
    using RejectListener = typename IReference<T>::RejectListener;

    void resolve(std::shared_ptr<T> object)
    {
        if (m_settled)
            return;
        m_settled = true;
        m_object = std::move(object);
        m_resolved.fire(AsyncResolvedEvent<T>{m_object.get()});
    }

    void reject(const QString &reason)
    {
        if (m_settled)
            return;
        m_settled = true;
        // Promise 保留 rejection 值：晚到的 .then(_, onRejected) 也要拿到原始原因，
        // 不能被占位符替换（对位 Promise 的 rejected 状态携带 reason）。
        m_reason = reason;
        m_rejected.fire(reason);
    }

    bool isSettled() const { return m_settled; }
    T *object() const { return m_object.get(); }
    // 所有权转移：已 resolve 时取回对象（调用方接管共享引用），Deferred 壳仍保持 settled。
    // 供"Deferred 事件携带裸指针、包装层需要共享接管"的桥接场景（textModelResolverService）。
    std::shared_ptr<T> takeObject() { return std::move(m_object); }
    // 已 settle 且为 reject 时返回原始原因；resolve 或未 settle 时为空。
    QString rejectionReason() const { return m_settled && !m_object ? m_reason : QString(); }

    std::function<std::unique_ptr<IDisposable>(ResolveListener)> onDidResolve() const
    {
        return [this](ResolveListener listener) { return m_resolved.add(std::move(listener)); };
    }

    std::function<std::unique_ptr<IDisposable>(RejectListener)> onDidReject() const
    {
        return [this](RejectListener listener) { return m_rejected.add(std::move(listener)); };
    }

private:
    std::shared_ptr<T> m_object;
    QString m_reason;
    bool m_settled = false;
    TerminalEvent<AsyncResolvedEvent<T>> m_resolved;
    TerminalEvent<QString> m_rejected;
};

// 异步借条：对位基准 AsyncReferenceCollection.acquire() 在 await 成功后返回的
// IReference<T>。持有一份同步 ReferenceCollection 引用；转发 Deferred 的两个终态
// 事件，失败时自动归还引用（对位基准 acquire 的 catch 分支）。
template <typename T> class AsyncReference final : public IReference<T>
{
public:
    using ResolveListener = typename IReference<T>::ResolveListener;
    using RejectListener = typename IReference<T>::RejectListener;

    explicit AsyncReference(std::unique_ptr<IReference<Deferred<T>>> ref) : m_ref(std::move(ref))
    {
        if (!m_ref || !m_ref->object())
            return;
        Deferred<T> &deferred = *m_ref->object();
        m_resolveSub = deferred.onDidResolve()([this](const AsyncResolvedEvent<T> &e) { acceptResolved(e); });
        m_rejectSub = deferred.onDidReject()([this](const QString &reason) { acceptRejected(reason); });
        // 对位已 settled 的 Promise 上 .then()：晚订阅也立即拿到结果。
        if (deferred.isSettled())
        {
            if (T *object = deferred.object())
                acceptResolved(AsyncResolvedEvent<T>{object});
            else
                acceptRejected(deferred.rejectionReason()); // 保留原始原因，不用占位符
        }
    }

    AsyncReference(const AsyncReference &) = delete;
    AsyncReference &operator=(const AsyncReference &) = delete;

    T *object() override { return m_object; }

    std::function<std::unique_ptr<IDisposable>(ResolveListener)> onDidResolve() const override
    {
        return [this](ResolveListener listener) -> std::unique_ptr<IDisposable> {
            auto sub = m_resolved.add(listener);
            if (m_settled && m_object && listener)
                listener(AsyncResolvedEvent<T>{m_object});
            return sub;
        };
    }

    std::function<std::unique_ptr<IDisposable>(RejectListener)> onDidReject() const override
    {
        return [this](RejectListener listener) -> std::unique_ptr<IDisposable> {
            auto sub = m_rejected.add(listener);
            if (m_settled && !m_object && listener)
                listener(m_reason);
            return sub;
        };
    }

    void dispose() override
    {
        if (m_disposed)
            return;
        if (!m_settled)
        {
            m_settled = true;
            m_reason = QStringLiteral("cancelled");
            m_rejected.fire(m_reason);
        }
        m_disposed = true;
        release();
    }

private:
    void acceptResolved(const AsyncResolvedEvent<T> &e)
    {
        if (m_settled || m_disposed)
            return;
        m_settled = true;
        m_object = e.object;
        m_resolved.fire(e); // 保留引用，直到调用方 dispose
    }

    void acceptRejected(const QString &reason)
    {
        if (m_settled || m_disposed)
            return;
        m_settled = true;
        m_reason = reason;
        m_rejected.fire(reason);
        m_disposed = true;
        release();
    }

    void release()
    {
        m_resolveSub.reset();
        m_rejectSub.reset();
        m_ref.reset();
    }

    std::unique_ptr<IReference<Deferred<T>>> m_ref;
    std::unique_ptr<IDisposable> m_resolveSub;
    std::unique_ptr<IDisposable> m_rejectSub;
    TerminalEvent<AsyncResolvedEvent<T>> m_resolved;
    TerminalEvent<QString> m_rejected;
    T *m_object = nullptr;
    QString m_reason;
    bool m_settled = false;
    bool m_disposed = false;
};

// 对位基准 AsyncReferenceCollection<T>（lifecycle.ts:714）：构造包装一个
// ReferenceCollection<Promise<T>>，acquire 取引用、await 成功后返回 IReference<T>，
// reject 时归还引用。C++ 承载：Promise<T> → Deferred<T>；组合而非继承（基准是
// `constructor(private referenceCollection)`），不引入 destroyReferencedObject 空实现。
template <typename T> class AsyncReferenceCollection
{
public:
    explicit AsyncReferenceCollection(ReferenceCollection<Deferred<T>> &collection) : m_collection(collection) {}

    std::unique_ptr<IReference<T>> acquire(const std::string &key)
    {
        auto ref = m_collection.acquire(key);
        return std::make_unique<AsyncReference<T>>(std::move(ref));
    }

private:
    ReferenceCollection<Deferred<T>> &m_collection;
};
} // namespace nextpilot::plotscope::base
