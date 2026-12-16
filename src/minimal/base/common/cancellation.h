#pragma once

// 对位 VSCode base/common/cancellation.ts：CancellationToken / CancellationTokenSource。
// C++ 承载：Event<void> 用零参数特化 Emitter<void> 承载；None/Cancelled 用函数局部
// static 单例（对位基准 Object.freeze 的共享不可变对象）；无 Qt 依赖，headless 可用。
// 方法/成员名逐字对齐基准：isCancellationRequested / onCancellationRequested /
// throwIfCanceled / cancel / dispose / token / parent 联动。

#include "base/common/event.h"
#include "base/common/errors.h"
#include "base/common/lifecycle.h"

#include <memory>

namespace nextpilot::plotscope::foundation {

// 对位基准 CancellationToken 接口（cancellation.ts:10）。
// onCancellationRequested 只 fire 一次；取消后注册的监听也应被通知一次（Cancelled 语义）。
class CancellationToken
{
public:
    virtual ~CancellationToken() = default;
    virtual bool isCancellationRequested() const = 0;
    virtual Event<void> onCancellationRequested() const = 0;
};

// 对位基准 MutableToken：可被 cancel 的 token，内部 Emitter 只 fire 一次。
class MutableToken final : public CancellationToken
{
public:
    bool isCancellationRequested() const override { return m_cancelled; }

    Event<void> onCancellationRequested() const override
    {
        return [this](std::function<void()> listener) -> std::unique_ptr<base::IDisposable> {
            // 已取消：对位基准 shortcutEvent——立即（同步）通知一次。
            if (m_cancelled)
            {
                listener();
                return base::toDisposable([] {});
            }
            return m_emitter.event()(std::move(listener));
        };
    }

    void cancel()
    {
        if (m_cancelled)
            return;
        m_cancelled = true;
        m_emitter.fire();
    }

    void dispose() { m_emitter.dispose(); }

private:
    Emitter<void> m_emitter;
    bool m_cancelled = false;
};

// 对位基准 CancellationToken.None / CancellationToken.Cancelled：共享单例。
class NoneToken final : public CancellationToken
{
public:
    bool isCancellationRequested() const override { return false; }
    Event<void> onCancellationRequested() const override { return eventNoneVoid(); }
};

class CancelledToken final : public CancellationToken
{
public:
    bool isCancellationRequested() const override { return true; }
    Event<void> onCancellationRequested() const override
    {
        return [](std::function<void()> listener) -> std::unique_ptr<base::IDisposable> {
            listener();
            return base::toDisposable([] {});
        };
    }
};

// 对位基准 namespace CancellationToken 的静态成员（用函数返回引用，C++ 无 namespace 属性）。
inline CancellationToken &cancellationTokenNone()
{
    static NoneToken instance;
    return instance;
}
inline CancellationToken &cancellationTokenCancelled()
{
    static CancelledToken instance;
    return instance;
}

// 对位基准 CancellationToken.throwIfCanceled。
inline void throwIfCanceled(const CancellationToken &token)
{
    if (token.isCancellationRequested())
        throw CancellationError();
}

// 对位基准 CancellationTokenSource（cancellation.ts:160）。
// parent 联动：parent 取消 → 本 source 取消；token 惰性创建；dispose(cancel) 可选先取消。
class CancellationTokenSource final
{
public:
    explicit CancellationTokenSource(const CancellationToken *parent = nullptr)
    {
        if (parent)
            m_parentListener = parent->onCancellationRequested()([this]() { cancel(); });
    }
    ~CancellationTokenSource() { dispose(false); }
    CancellationTokenSource(const CancellationTokenSource &) = delete;
    CancellationTokenSource &operator=(const CancellationTokenSource &) = delete;

    // 对位基准 get token()：lazy，首次访问才创建 MutableToken。
    CancellationToken &token()
    {
        if (!m_token)
            m_token = std::make_shared<MutableToken>();
        return *m_token;
    }

    // 对位基准 cancel()：未取过 token 时用 Cancelled 单例；已取则 cancel MutableToken。
    void cancel()
    {
        if (!m_token)
            m_token = std::make_shared<MutableToken>();
        if (auto mutableToken = std::dynamic_pointer_cast<MutableToken>(m_token))
            mutableToken->cancel();
        // 若 m_token 是 Cancelled 单例则已取消，无需动作。
    }

    // 对位基准 dispose(cancel=false)：可选先取消；解绑 parent；释放 token。
    void dispose(bool cancel = false)
    {
        if (cancel)
            this->cancel();
        if (m_parentListener)
        {
            m_parentListener->dispose();
            m_parentListener.reset();
        }
        if (auto mutableToken = std::dynamic_pointer_cast<MutableToken>(m_token))
            mutableToken->dispose();
        m_token.reset();
    }

private:
    std::shared_ptr<CancellationToken> m_token;
    std::unique_ptr<base::IDisposable> m_parentListener;
};

// 对位基准 cancellation.ts:207 cancelOnDispose(store)：store 被 dispose 时取消的 token。
// C++ 承载差异：基准返回 token 引用、source 由 store 的闭包隐式持有；C++ 的引用会在 store
// 提前 dispose 后悬垂，故返回持有者（shared_ptr）——对外语义仍是「store 释放 → 该 token 取消」。
inline std::shared_ptr<CancellationTokenSource> cancelOnDispose(base::DisposableStore &store)
{
    auto source = std::make_shared<CancellationTokenSource>();
    store.add(std::shared_ptr<base::IDisposable>(base::toDisposable([source]() { source->cancel(); })));
    return source;
}

// 对位基准 cancellation.ts:214 abortOnDispose(store)：返回 AbortSignal。
// 未承载：本仓无 DOM/Node 的 AbortSignal / AbortController 实体，不在此立空壳。

// 对位基准 cancellation.ts:226 CancellationTokenPool：聚合多个 token，全部取消后才取消自身 token；
// 自身 token 取消后再 add 的 token 被忽略。
class CancellationTokenPool final
{
public:
    // 对位基准 get token()
    CancellationToken &token() { return m_source.token(); }

    // 对位基准 add(token)：已取消的 token 直接计数；自身已完成后忽略。
    void add(const CancellationToken &token)
    {
        if (m_isDone)
            return;

        m_total++;

        if (token.isCancellationRequested())
        {
            m_cancelled++;
            _check();
            return;
        }

        auto d = token.onCancellationRequested()([this]() {
            m_cancelled++;
            _check();
        });
        // 承载差异：基准在回调里先 `d.dispose()` 再计数（取消即摘监听）；C++ 里 d 尚未移入 store，
        // 回调无法安全引用它。token 按契约只 fire 一次，监听留到 store dispose 不改变计数结果。
        m_listeners.add(std::shared_ptr<base::IDisposable>(std::move(d)));
    }

    // 对位基准 dispose()：先断开监听，再释放 source。
    void dispose()
    {
        m_listeners.dispose();
        m_source.dispose();
    }

private:
    // 对位基准 _check()：总数大于 0 且全部取消时，置完成、释放监听、取消自身 source。
    void _check()
    {
        if (!m_isDone && m_total > 0 && m_total == m_cancelled)
        {
            m_isDone = true;
            m_listeners.dispose();
            m_source.cancel();
        }
    }

    CancellationTokenSource m_source;  // 对位 _source
    base::DisposableStore m_listeners; // 对位 _listeners
    int m_total = 0;                   // 对位 _total
    int m_cancelled = 0;               // 对位 _cancelled
    bool m_isDone = false;             // 对位 _isDone
};

} // namespace nextpilot::plotscope::foundation
