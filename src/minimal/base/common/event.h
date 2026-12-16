#pragma once

// 对位 VSCode base/common/event.ts：Event<T> / Emitter<T> 事件契约。
//
// 基准 Event<T> 是函数签名 `(listener, thisArgs?, disposables?) => IDisposable`；
// Emitter<T> 是生产者。C++ 承载：Event<T> 用 std::function 包装"注册监听返回 IDisposable"，
// Emitter<T> 内部持有 listener 表，fire() 逐个调用，返回句柄退订。
// 与 lifecycle.h 的 IDisposable/DisposableStore 同口径，无 Qt 依赖，headless 可用。
//
// 本文件原有的 Subscription（QMetaObject::Connection）保留，供既有 Qt signal 用户
// （PlotWorkspace 等）继续使用；新契约统一走 foundation::Event / foundation::Emitter。

#include "base/common/errors.h"
#include "base/common/lifecycle.h"

#include <QMetaObject> // QMetaObject::Connection（既有 Subscription，保留）
#include <QString>

#include <cstddef>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <type_traits>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::foundation {

// 既有：VSCode Event 模式的可撤销句柄（对标 vscode.Disposable）。
// 数据变更事件（onDidAddDocument 等）返回一个 Subscription；调用方用
// QObject::disconnect(subscription) 退订。
using Subscription = QMetaObject::Connection;

// 对位基准 event.ts:46 Event<T>。
// listener 签名 (const T&) -> void；注册返回 base::IDisposable，dispose 退订。
// 对位基准 'thisArgs?'：C++ 用 lambda 捕获代替，不额外提供 thisArgs 参数。
// 用 struct 包装以便对 void 偏特化（C++ 无 void 引用）。
template <typename T> struct EventType
{
    using Listener = std::function<void(const T &)>;
    using Fn = std::function<std::unique_ptr<base::IDisposable>(Listener)>;
};
template <typename T> using Event = typename EventType<T>::Fn;

template <> struct EventType<void>
{
    using Listener = std::function<void()>;
    using Fn = std::function<std::unique_ptr<base::IDisposable>(Listener)>;
};

// 对位基准 event.ts:1437 EventDeliveryQueue：跨多个 Emitter 保证事件投递顺序的队列契约。
// 基准靠 `_isEventDeliveryQueue: true` 标记做结构判定；C++ 由基类类型判定替代。
class EventDeliveryQueue
{
public:
    virtual ~EventDeliveryQueue() = default;

    // 对位基准 EventDeliveryQueuePrivate 的四个公开字段。
    int i = -1;                    // 当前监听表下标
    int end = 0;                   // 本次投递的末下标
    const void *current = nullptr; // 正在派发的 Emitter
    const void *value = nullptr;   // 正在派发的负载
};

// 对位基准 event.ts:1443 EventDeliveryQueuePrivate（module-private 实现，本仓同文件承载）。
class EventDeliveryQueuePrivate final : public EventDeliveryQueue
{
public:
    void reset()
    {
        i = end; // 基准：置为 end 以终止当前派发循环，主要供 dispose 期间使用
        current = nullptr;
        value = nullptr;
    }
};

// 对位基准 event.ts:1441 createEventDeliveryQueue。
inline std::shared_ptr<EventDeliveryQueue> createEventDeliveryQueue()
{
    return std::make_shared<EventDeliveryQueuePrivate>();
}

// 对位基准 event.ts:901 EmitterOptions：Emitter 的生命周期钩子与诊断选项。
// 承载：`Function` → std::function<void()>；`(e: any) => void` → std::function<void(std::exception_ptr)>；
// 可选字段用 std::optional。
struct EmitterOptions
{
    std::function<void()> onWillAddFirstListener;            // 首个监听加入之前
    std::function<void()> onDidAddFirstListener;             // 首个监听加入之后
    std::function<void()> onDidAddListener;                  // 任一监听加入之后
    std::function<void()> onDidRemoveLastListener;           // 最后一个监听移除之后
    std::function<void()> onWillRemoveListener;              // 监听移除之前
    std::function<void(std::exception_ptr)> onListenerError; // 监听抛错时的处理器
    std::optional<int> leakWarningThreshold;                 // 超过即视为泄漏
    std::optional<QString> leakWarningName;                  // 泄漏告警中的人类可读名
    std::shared_ptr<EventDeliveryQueue> deliveryQueue;       // 跨 emitter 顺序投递队列
    std::optional<QString> _profName;                        // 仅开发期使用
};

// 对位基准 event.ts:1170 Emitter<T>：事件生产者。
// fire() 用快照遍历，支持回调中增删监听（对位基准 _deliveryQueue 快照语义）。
// shared_ptr<State> 让注册句柄在 Emitter 析构后 dispose 仍安全（对位基准 dispose 幂等）。
template <typename T> class Emitter final
{
public:
    using Listener = std::function<void(const T &)>;

    explicit Emitter(EmitterOptions options = {}) : m_state(std::make_shared<State>())
    {
        m_state->options = std::move(options);
    }
    Emitter(const Emitter &) = delete;
    Emitter &operator=(const Emitter &) = delete;

    // 对位基准 Emitter.event：返回可注册的 Event<T>。
    Event<T> event() const
    {
        std::weak_ptr<State> weak = m_state;
        return [weak](Listener listener) -> std::unique_ptr<base::IDisposable> {
            auto state = weak.lock();
            if (!state)
                return base::toDisposable([] {});
            const bool isFirst = state->listeners.empty();
            if (isFirst && state->options.onWillAddFirstListener)
                state->options.onWillAddFirstListener();
            const std::size_t key = state->nextId++;
            state->listeners.emplace_back(key, std::move(listener));
            if (isFirst && state->options.onDidAddFirstListener)
                state->options.onDidAddFirstListener();
            if (state->options.onDidAddListener)
                state->options.onDidAddListener();
            return base::toDisposable([weak, key] {
                if (auto s = weak.lock())
                {
                    if (s->options.onWillRemoveListener)
                        s->options.onWillRemoveListener();
                    auto &v = s->listeners;
                    for (auto it = v.begin(); it != v.end(); ++it)
                    {
                        if (it->first == key)
                        {
                            v.erase(it);
                            break;
                        }
                    }
                    if (v.empty() && s->options.onDidRemoveLastListener)
                        s->options.onDidRemoveLastListener();
                }
            });
        };
    }

    // 对位基准 Emitter.fire(event)：逐个通知。
    void fire(const T &value)
    {
        std::vector<Listener> snapshot;
        snapshot.reserve(m_state->listeners.size());
        for (const auto &entry : m_state->listeners)
            snapshot.push_back(entry.second);
        for (const auto &listener : snapshot)
        {
            if (!listener)
                continue;
            try
            {
                listener(value);
            }
            catch (...)
            {
                // 基准默认交 onUnexpectedError 并继续派发；本仓由 options.onListenerError 承接。
                if (m_state->options.onListenerError)
                    m_state->options.onListenerError(std::current_exception());
            }
        }
    }

    // 对位基准 Emitter.dispose()：清空监听并标记。
    void dispose()
    {
        m_state->listeners.clear();
        m_disposed = true;
    }

    bool isDisposed() const { return m_disposed; }

    // 对位基准 Emitter.hasListeners()。
    bool hasListeners() const { return !m_state->listeners.empty(); }

    // 对位基准 Emitter._size。
    std::size_t size() const { return m_state->listeners.size(); }

private:
    struct State
    {
        std::vector<std::pair<std::size_t, Listener>> listeners;
        std::size_t nextId = 0;
        EmitterOptions options;
    };
    std::shared_ptr<State> m_state;
    bool m_disposed = false;
};

// 对位基准 Event.None / Event<void>：永不触发的空事件（如无变更通知的只读模型）。
template <typename T> Event<T> eventNone()
{
    return
        [](std::function<void(const T &)>) -> std::unique_ptr<base::IDisposable> { return base::toDisposable([] {}); };
}

// C++ 无 void 引用：Event<void> / Emitter<void> 用零参数特化承载
// （对位基准 onCancellationRequested: Event<void>，listener 无参数）。
template <> class Emitter<void> final
{
public:
    using Listener = std::function<void()>;

    explicit Emitter(EmitterOptions options = {}) : m_state(std::make_shared<State>())
    {
        m_state->options = std::move(options);
    }
    Emitter(const Emitter &) = delete;
    Emitter &operator=(const Emitter &) = delete;

    Event<void> event() const
    {
        std::weak_ptr<State> weak = m_state;
        return [weak](Listener listener) -> std::unique_ptr<base::IDisposable> {
            auto state = weak.lock();
            if (!state)
                return base::toDisposable([] {});
            const bool isFirst = state->listeners.empty();
            if (isFirst && state->options.onWillAddFirstListener)
                state->options.onWillAddFirstListener();
            const std::size_t key = state->nextId++;
            state->listeners.emplace_back(key, std::move(listener));
            if (isFirst && state->options.onDidAddFirstListener)
                state->options.onDidAddFirstListener();
            if (state->options.onDidAddListener)
                state->options.onDidAddListener();
            return base::toDisposable([weak, key] {
                if (auto s = weak.lock())
                {
                    if (s->options.onWillRemoveListener)
                        s->options.onWillRemoveListener();
                    auto &v = s->listeners;
                    for (auto it = v.begin(); it != v.end(); ++it)
                        if (it->first == key)
                        {
                            v.erase(it);
                            break;
                        }
                    if (v.empty() && s->options.onDidRemoveLastListener)
                        s->options.onDidRemoveLastListener();
                }
            });
        };
    }

    void fire()
    {
        std::vector<Listener> snapshot;
        snapshot.reserve(m_state->listeners.size());
        for (const auto &entry : m_state->listeners)
            snapshot.push_back(entry.second);
        for (const auto &listener : snapshot)
        {
            if (!listener)
                continue;
            try
            {
                listener();
            }
            catch (...)
            {
                if (m_state->options.onListenerError)
                    m_state->options.onListenerError(std::current_exception());
            }
        }
    }

    void dispose()
    {
        m_state->listeners.clear();
        m_disposed = true;
    }
    bool isDisposed() const { return m_disposed; }
    bool hasListeners() const { return !m_state->listeners.empty(); }
    std::size_t size() const { return m_state->listeners.size(); }

private:
    struct State
    {
        std::vector<std::pair<std::size_t, Listener>> listeners;
        std::size_t nextId = 0;
        EmitterOptions options;
    };
    std::shared_ptr<State> m_state;
    bool m_disposed = false;
};

// Event<void> 的零参数特化。
inline Event<void> eventNoneVoid()
{
    return [](std::function<void()>) -> std::unique_ptr<base::IDisposable> { return base::toDisposable([] {}); };
}

// ---------------------------------------------------------------------------
// Event 算子（对位基准 event.ts 的 Event 命名空间静态函数，event.ts:142/157/96/173/183/204/192）。
// 每个算子接收一个 Event 返回新 Event：注册时挂到源 Event，退订时统一 dispose。
// C++ 承载差异：基准 disposables?/DisposableStore 是可选泄漏防护，本仓由调用方把返回的
// IDisposable 交 DisposableStore 持有（不另设可选参数）；thisArgs 由 lambda 捕获代替。
// ---------------------------------------------------------------------------

// 对位基准 event.ts:142 map<I,O>：把事件负载映射成另一类型。
template <typename I, typename O> Event<O> mapEvent(Event<I> source, std::function<O(const I &)> map)
{
    return [source = std::move(source), map = std::move(map)](typename EventType<O>::Listener listener) {
        return source([listener = std::move(listener), map](const I &value) { listener(map(value)); });
    };
}

// 对位基准 event.ts:157 forEach<I>：每个事件先跑一次副作用，再原样透传。
template <typename I> Event<I> forEachEvent(Event<I> source, std::function<void(const I &)> each)
{
    return [source = std::move(source), each = std::move(each)](typename EventType<I>::Listener listener) {
        return source([listener = std::move(listener), each](const I &value) {
            each(value);
            listener(value);
        });
    };
}

// 对位基准 event.ts:96 once<T>：只触发一次监听后自动退订（对 listener 而言只发一次）。
template <typename T> Event<T> onceEvent(Event<T> source)
{
    return [source = std::move(source)](typename EventType<T>::Listener listener) {
        auto store = std::make_shared<base::DisposableStore>();
        // 用 shared_ptr<bool> 而非值捕获：Emitter.fire 快照拷贝 std::function，
        // 值捕获的 fired 每份拷贝独立，无法跨 fire 阻止重复（C++ 承载差异）。
        auto fired = std::make_shared<bool>(false);
        auto sub = source([listener = std::move(listener), store, fired](const T &value) {
            if (*fired)
                return;
            *fired = true;
            store->dispose();
            listener(value);
        });
        store->add(sub.release());
        return base::toDisposable([store] { store->dispose(); });
    };
}

// 对位基准 event.ts:173 filter<T>：谓词为真才透传。
template <typename T> Event<T> filterEvent(Event<T> source, std::function<bool(const T &)> predicate)
{
    return [source = std::move(source), predicate = std::move(predicate)](typename EventType<T>::Listener listener) {
        return source([listener = std::move(listener), predicate](const T &value) {
            if (predicate(value))
                listener(value);
        });
    };
}

// 对位基准 event.ts:183 signal<T>：丢弃负载，Event<T> → Event<void>。
template <typename T> Event<void> signalEvent(Event<T> source)
{
    return [source = std::move(source)](std::function<void()> listener) {
        return source([listener = std::move(listener)](const T &) { listener(); });
    };
}

// 对位基准 event.ts:204 reduce<I,O>：把事件序列折叠成累积值并发出。
template <typename I, typename O>
Event<O> reduceEvent(Event<I> source, std::function<O(const O &, const I &)> merge, O initial = {})
{
    return [source = std::move(source), merge = std::move(merge),
            initial = std::move(initial)](typename EventType<O>::Listener listener) mutable {
        // 累积值须放 shared_ptr：Emitter.fire 用 std::function 快照拷贝 listener，
        // 值捕获的 mutable 状态每份拷贝各自独立，无法跨 fire 累积（C++ 承载差异）。
        auto output = std::make_shared<O>(std::move(initial));
        return source([listener = std::move(listener), merge, output](const I &value) {
            *output = merge(*output, value);
            listener(*output);
        });
    };
}

// 对位基准 event.ts:192 any<T>：多个事件合并，任一触发即转发。
template <typename T> Event<T> anyEvent(std::vector<Event<T>> sources)
{
    return [sources = std::move(sources)](typename EventType<T>::Listener listener) {
        auto store = std::make_shared<base::DisposableStore>();
        for (auto &source : sources)
        {
            auto sub = source(listener);
            store->add(sub.release());
        }
        return base::toDisposable([store] { store->dispose(); });
    };
}

// 对位基准 event.ts:1089 ListenerLeakError / :1118 ListenerRefusalError：
// 监听泄漏与拒收的告警错误，均派生 Error。
class ListenerLeakError : public Error
{
public:
    ListenerLeakError(const QString &message, const QString &stack) : Error(message), m_stack(stack) {}
    const QString &stack() const { return m_stack; }

private:
    QString m_stack; // 基准 `readonly name: 'ListenerLeakError'` + stack 字段，栈由调用方采集
};

class ListenerRefusalError : public ListenerLeakError
{
public:
    ListenerRefusalError(const QString &message, const QString &stack) : ListenerLeakError(message, stack) {}
};

// 对位基准 event.ts:986 setGlobalLeakWarningThreshold：设置全局泄漏告警阈值，返回恢复句柄。
inline std::unique_ptr<base::IDisposable> setGlobalLeakWarningThreshold(int n)
{
    static int globalLeakWarningThreshold = -1;
    const int oldValue = globalLeakWarningThreshold;
    globalLeakWarningThreshold = n;
    return base::toDisposable([oldValue] { globalLeakWarningThreshold = oldValue; });
}

// 对位基准 event.ts:1544 PauseableEmitter<T>：可暂停的 Emitter，暂停期间累积事件，
// 恢复时按 merge 合并或逐个补发。
template <typename T> class PauseableEmitter : public Emitter<T>
{
public:
    using Merge = std::function<T(const std::vector<T> &)>;

    explicit PauseableEmitter(EmitterOptions options = {}, Merge merge = {})
        : Emitter<T>(std::move(options)), m_mergeFn(std::move(merge))
    {
    }

    bool isPaused() const { return m_isPaused != 0; }

    void pause() { ++m_isPaused; }

    void resume()
    {
        if (m_isPaused != 0 && --m_isPaused == 0)
        {
            if (m_mergeFn)
            {
                // 合并语义：先把队列拷出再清空，避免合并期间再次 fire 污染本轮
                if (!m_eventQueue.empty())
                {
                    std::vector<T> events(m_eventQueue.begin(), m_eventQueue.end());
                    m_eventQueue.clear();
                    Emitter<T>::fire(m_mergeFn(events));
                }
            }
            else
            {
                // 无合并：逐个补发，并检测补发中途是否被再次暂停
                while (m_isPaused == 0 && !m_eventQueue.empty())
                {
                    const T value = m_eventQueue.front();
                    m_eventQueue.pop_front();
                    Emitter<T>::fire(value);
                }
            }
        }
    }

    void fire(const T &event)
    {
        if (this->size() != 0)
        {
            if (m_isPaused != 0)
                m_eventQueue.push_back(event);
            else
                Emitter<T>::fire(event);
        }
    }

protected:
    std::deque<T> m_eventQueue; // 基准 `_eventQueue = new LinkedList<T>()`

private:
    int m_isPaused = 0;
    Merge m_mergeFn;
};

// 对位基准 event.ts:1672 EventMultiplexer<T>：把多个事件汇入单一事件。
// 首个监听加入时才挂源事件，最后一个监听移除时全部摘钩（对位基准 hook/unhook 时机）。
template <typename T> class EventMultiplexer final : public base::IDisposable
{
public:
    EventMultiplexer()
    {
        EmitterOptions options;
        options.onWillAddFirstListener = [this] { onFirstListenerAdd(); };
        options.onDidRemoveLastListener = [this] { onLastListenerRemove(); };
        m_emitter = std::make_unique<Emitter<T>>(std::move(options));
    }

    EventMultiplexer(const EventMultiplexer &) = delete;
    EventMultiplexer &operator=(const EventMultiplexer &) = delete;

    Event<T> event() const { return m_emitter->event(); }

    std::unique_ptr<base::IDisposable> add(Event<T> event)
    {
        auto e = std::make_shared<Entry>();
        e->event = std::move(event);
        m_events.push_back(e);

        if (m_hasListeners)
            hook(*e);

        return base::toDisposable([this, e] {
            if (m_hasListeners)
                unhook(*e);
            for (auto it = m_events.begin(); it != m_events.end(); ++it)
            {
                if (*it == e)
                {
                    m_events.erase(it);
                    break;
                }
            }
        });
    }

    void dispose() override
    {
        m_emitter->dispose();
        for (auto &e : m_events)
            if (e->listener)
                e->listener->dispose();
        m_events.clear();
    }

private:
    struct Entry
    {
        Event<T> event;
        std::unique_ptr<base::IDisposable> listener;
    };

    void onFirstListenerAdd()
    {
        m_hasListeners = true;
        for (auto &e : m_events)
            hook(*e);
    }

    void onLastListenerRemove()
    {
        m_hasListeners = false;
        for (auto &e : m_events)
            unhook(*e);
    }

    void hook(Entry &e)
    {
        e.listener = e.event([this](const T &r) { m_emitter->fire(r); });
    }

    void unhook(Entry &e)
    {
        if (e.listener)
            e.listener->dispose();
        e.listener.reset();
    }

    std::unique_ptr<Emitter<T>> m_emitter;
    bool m_hasListeners = false;
    std::vector<std::shared_ptr<Entry>> m_events;
};

// 对位基准 event.ts:1738 IDynamicListEventMultiplexer<TEventType>。
template <typename TEventType> class IDynamicListEventMultiplexer : public base::IDisposable
{
public:
    virtual Event<TEventType> event() const = 0;
};

// 对位基准 event.ts:1741 DynamicListEventMultiplexer<TItem, TEventType>：
// 随列表增删自动挂接/摘除每项的事件。
template <typename TItem, typename TEventType>
class DynamicListEventMultiplexer final : public IDynamicListEventMultiplexer<TEventType>
{
public:
    DynamicListEventMultiplexer(const std::vector<TItem> &items, Event<TItem> onAddItem, Event<TItem> onRemoveItem,
                                std::function<Event<TEventType>(const TItem &)> getEvent)
        : m_getEvent(std::move(getEvent))
    {
        m_multiplexer = std::make_unique<EventMultiplexer<TEventType>>();

        auto addItem = [this](const TItem &instance) {
            m_itemListeners[instance] = m_multiplexer->add(m_getEvent(instance));
        };

        for (const auto &instance : items)
            addItem(instance);

        // 基准把两段订阅挂在 _store 上，dispose 时统一退订
        m_store.add(onAddItem([addItem](const TItem &instance) { addItem(instance); }).release());
        m_store.add(onRemoveItem([this](const TItem &instance) {
                        auto it = m_itemListeners.find(instance);
                        if (it != m_itemListeners.end())
                        {
                            it->second->dispose();
                            m_itemListeners.erase(it);
                        }
                    }).release());
    }

    Event<TEventType> event() const override { return m_multiplexer->event(); }

    void dispose() override
    {
        m_store.dispose();
        for (auto &entry : m_itemListeners)
            if (entry.second)
                entry.second->dispose();
        m_itemListeners.clear();
    }

private:
    std::function<Event<TEventType>(const TItem &)> m_getEvent;
    std::unique_ptr<EventMultiplexer<TEventType>> m_multiplexer;
    std::map<TItem, std::unique_ptr<base::IDisposable>> m_itemListeners; // 基准 DisposableMap
    base::DisposableStore m_store;
};

// 对位基准 event.ts:1802 EventBufferer：在某段同步代码内延迟投递事件，段末统一 flush。
// 承载差异：基准把 items/reducedResult 存在栈层里跨监听共享，C++ 侧每个注册各持一份折叠状态，
// 折叠结果一致（reduce 为纯函数时无差别）。
class EventBufferer
{
public:
    // 对位基准 wrapEvent(event)：缓冲中入队，否则直接投递。
    template <typename T> Event<T> wrapEvent(Event<T> event)
    {
        return [this, event = std::move(event)](typename EventType<T>::Listener listener) {
            // 缓冲需保存负载副本，故按值捕获（T 需可拷贝）。
            return event([this, listener = std::move(listener)](const T &value) {
                if (!m_frames.empty())
                    m_frames.back().push_back([listener, value] { listener(value); });
                else
                    listener(value);
            });
        };
    }

    // 对位基准 wrapEvent(event, reduce)：缓冲期内的多个负载折叠成一次投递。
    template <typename T> Event<T> wrapEvent(Event<T> event, std::function<T(const T &, const T &)> reduce)
    {
        return [this, event = std::move(event), reduce = std::move(reduce)](typename EventType<T>::Listener listener) {
            auto state = std::make_shared<ReduceState<T>>();
            return event([this, listener, reduce, state](const T &value) {
                if (m_frames.empty())
                {
                    // 基准非缓冲分支是 reduce(undefined, event)，C++ 用 T{} 代替 undefined。
                    listener(reduce(T{}, value));
                    return;
                }
                state->items.push_back(value);
                if (!state->scheduled)
                {
                    state->scheduled = true;
                    m_frames.back().push_back([listener, reduce, state] {
                        // 基准 items.reduce(reduce)：首元素作初值。
                        T acc = state->items.front();
                        for (std::size_t i = 1; i < state->items.size(); ++i)
                            acc = reduce(acc, state->items[i]);
                        listener(acc);
                    });
                }
            });
        };
    }

    // 对位基准 wrapEvent(event, reduce, initial)：带初值的折叠。
    template <typename T, typename O>
    Event<O> wrapEvent(Event<T> event, std::function<O(const O &, const T &)> reduce, O initial)
    {
        return [this, event = std::move(event), reduce = std::move(reduce),
                initial = std::move(initial)](typename EventType<O>::Listener listener) {
            auto state = std::make_shared<ReduceState<T>>();
            return event([this, listener, reduce, initial, state](const T &value) {
                if (m_frames.empty())
                {
                    listener(reduce(initial, value));
                    return;
                }
                state->items.push_back(value);
                if (!state->scheduled)
                {
                    state->scheduled = true;
                    m_frames.back().push_back([listener, reduce, initial, state] {
                        O acc = initial;
                        for (const auto &item : state->items)
                            acc = reduce(acc, item);
                        listener(acc);
                    });
                }
            });
        };
    }

    // 对位基准 bufferEvents(fn)：段内缓冲、段末按入队顺序 flush。
    template <typename Fn> auto bufferEvents(Fn &&fn) -> decltype(fn())
    {
        using R = decltype(fn());
        m_frames.emplace_back();
        if constexpr (std::is_void_v<R>)
        {
            fn();
            flushCurrentFrame();
        }
        else
        {
            R result = fn();
            flushCurrentFrame();
            return result;
        }
    }

private:
    template <typename T> struct ReduceState
    {
        std::vector<T> items;
        bool scheduled = false;
    };

    void flushCurrentFrame()
    {
        auto buffers = std::move(m_frames.back());
        m_frames.pop_back();
        for (auto &flush : buffers)
            flush();
    }

    std::vector<std::vector<std::function<void()>>> m_frames;
};

// 对位基准 event.ts:1878 Relay<T>：可换接入口的事件转发器。
template <typename T> class Relay final : public base::IDisposable
{
public:
    Relay()
    {
        EmitterOptions options;
        options.onDidAddFirstListener = [this] {
            m_listening = true;
            m_inputEventListener = m_inputEvent([this](const T &e) { m_emitter->fire(e); });
        };
        options.onDidRemoveLastListener = [this] {
            m_listening = false;
            if (m_inputEventListener)
                m_inputEventListener->dispose();
        };
        m_emitter = std::make_unique<Emitter<T>>(std::move(options));
    }

    Relay(const Relay &) = delete;
    Relay &operator=(const Relay &) = delete;

    Event<T> event() const { return m_emitter->event(); }

    // 对位基准 `set input(event)`：换接入事件时若正在监听则重挂。
    void input(Event<T> event)
    {
        m_inputEvent = std::move(event);
        if (m_listening)
        {
            if (m_inputEventListener)
                m_inputEventListener->dispose();
            m_inputEventListener = m_inputEvent([this](const T &e) { m_emitter->fire(e); });
        }
    }

    void dispose() override
    {
        if (m_inputEventListener)
            m_inputEventListener->dispose();
        m_emitter->dispose();
    }

private:
    bool m_listening = false;
    Event<T> m_inputEvent = eventNone<T>(); // 基准 Event.None
    std::unique_ptr<base::IDisposable> m_inputEventListener;
    std::unique_ptr<Emitter<T>> m_emitter;
};

// 对位基准 event.ts:1912 IValueWithChangeEvent<T>：带变更事件的值。
template <typename T> class IValueWithChangeEvent
{
public:
    virtual ~IValueWithChangeEvent() = default;
    virtual Event<void> onDidChange() const = 0;
    virtual const T &value() const = 0;
};

// 对位基准 event.ts:1939 ConstValueWithChangeEvent<T>：永不变的常量值（Event.None）。
template <typename T> class ConstValueWithChangeEvent final : public IValueWithChangeEvent<T>
{
public:
    explicit ConstValueWithChangeEvent(T value) : m_value(std::move(value)) {}

    Event<void> onDidChange() const override { return eventNoneVoid(); }
    const T &value() const override { return m_value; }

private:
    T m_value;
};

// 对位基准 event.ts:1917 ValueWithChangeEvent<T>。
// 承载差异：基准 static 方法名 `const` 是 C++ 保留字，改名 constant。
template <typename T> class ValueWithChangeEvent final : public IValueWithChangeEvent<T>
{
public:
    static std::shared_ptr<IValueWithChangeEvent<T>> constant(T value)
    {
        return std::make_shared<ConstValueWithChangeEvent<T>>(std::move(value));
    }

    explicit ValueWithChangeEvent(T value) : m_value(std::move(value)) {}

    Event<void> onDidChange() const override { return m_onDidChange.event(); }

    const T &value() const override { return m_value; }

    // 对位基准 `set value(v)`：仅值变化时触发 onDidChange。
    void setValue(const T &value)
    {
        if (!(value == m_value))
        {
            m_value = value;
            m_onDidChange.fire();
        }
    }

private:
    mutable Emitter<void> m_onDidChange;
    T m_value;
};

// 对位基准 event.ts:1949 trackSetChanges<T>(getData, onDidChangeData, handleItem)：
// 集合变化时对新增项调用 handleItem、对移除项释放其句柄。
template <typename T>
std::unique_ptr<base::IDisposable>
trackSetChanges(std::function<std::set<T>()> getData, Event<void> onDidChangeData,
                std::function<std::unique_ptr<base::IDisposable>(const T &)> handleItem)
{
    auto map = std::make_shared<std::map<T, std::unique_ptr<base::IDisposable>>>();
    const std::set<T> oldData = getData();
    for (const auto &d : oldData)
        (*map)[d] = handleItem(d);

    auto store = std::make_unique<base::DisposableStore>();
    store->add(onDidChangeData([map, getData, handleItem] {
                   const std::set<T> newData = getData();
                   // 对位基准 diffSets(oldData, newData)：移除项释放，新增项挂接。
                   for (auto it = map->begin(); it != map->end();)
                   {
                       if (newData.find(it->first) == newData.end())
                       {
                           it->second->dispose();
                           it = map->erase(it);
                       }
                       else
                       {
                           ++it;
                       }
                   }
                   for (const auto &a : newData)
                   {
                       if (map->find(a) == map->end())
                           (*map)[a] = handleItem(a);
                   }
               }).release());
    // 对位基准 store.add(map)：map 内的句柄随 store 一起释放。
    store->add(base::toDisposable([map] {
                   for (auto &entry : *map)
                       if (entry.second)
                           entry.second->dispose();
                   map->clear();
               }).release());
    return store;
}

} // namespace nextpilot::plotscope::foundation
