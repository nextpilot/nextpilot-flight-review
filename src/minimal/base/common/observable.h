#pragma once

// 对位 VSCode `src/vs/base/common/observable.ts`（1.148.0，commit 661626d0）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
//
// 基准该文件只有一行转出：`:8 export * from './observableInternal/index.js'`，自身不声明名字。
//
// 承载差异：
//   1. C++ 没有模块级 `export *`。「只从本文件导入」这条 facade 契约落成：把 observableInternal
//      里本批调用方（hotReloadHelpers）用到的观察面声明在本文件。observableInternal 是一整棵
//      子系统（derived / autorun / transaction / changeTracker / ObservableMap / ObservableSet /
//      logging / utils），另案搬迁；搬进来后本文件改为 include 那几个头，声明顺序不变。
//   2. 变更传播未搬（IObserver / ITransaction / 事务批处理 / 依赖跟踪）。基准
//      `IReader.readObservable<T>(observable)` 是泛型方法，C++ 虚函数不能模板化，而它唯一的职责
//      就是登记依赖；依赖跟踪缺席时该职责为空，故 `IReader` 只留标记身份，`IObservableWithChange`
//      也不暴露 `addObserver` / `removeObserver` / `reportChanges` / `recomputeInitiallyAndOnChange` /
//      `keepObserved` / `map` / `flatten` / `log` 与 `TChange` 字段 —— 这些都在 observableInternal 面上。
//   3. 基准 `TChange = void`（「无变更描述」）落 `std::monostate`，与 glob 的 SegmentMatcher 同口径。
//   4. 基准 `readonly debugName: string` 落 `debugName()` 取值函数：C++ 的纯虚接口容纳不了公开数据成员。
//   5. `observableSignalFromEvent(owner: DebugOwner | string, event: Event<any>)` 的 owner 落 QString
//      （DebugOwner 属 observableInternal 的调试面）；`Event<any>` 落 `foundation::Event<void>`：
//      信号只承载「发生过」。
//   6. `FromEventObservableSignal` 基准在首个观察者加入时订阅事件；观察者面未搬，故订阅在构造时
//      就地建立，并把事件次数记在自身（无观察者可分发的等价形态），dispose 由析构完成。

#include "base/common/event.h"
#include "base/common/lifecycle.h"

#include <QString>

#include <memory>
#include <optional>
#include <utility>
#include <variant>

namespace nextpilot::plotscope::base {

// 对位 observableInternal/base.ts:173 `export interface ITransaction`（只在 set 的签名里出现）。
struct ITransaction;

// 对位 observableInternal/base.ts:155 `export interface IReader`。
// 见文件头第 2 条：依赖跟踪未搬，读者只留标记身份。
struct IReader
{
    virtual ~IReader() = default;
};

// 对位 observableInternal/base.ts:26 `export interface IObservableWithChange<T, TChange>`。
template <typename T, typename TChange = std::monostate> struct IObservableWithChange
{
    virtual ~IObservableWithChange() = default;

    // 对位 `get(): T`
    virtual T get() const = 0;

    // 对位 `read(reader: IReader | undefined): T`
    virtual T read(const IReader *reader) const = 0;

    // 对位 `readonly debugName: string`
    virtual QString debugName() const = 0;
};

// 对位 observableInternal/base.ts:15 `export interface IObservable<T>`：
// 基准是 `IObservableWithChange<T, unknown>` 的窄化别名，只为类型渲染好看；
// C++ 落成继承，`TChange` 取 monostate（无变更描述）。
template <typename T> struct IObservable : IObservableWithChange<T, std::monostate>
{
};

// 对位 observableInternal/base.ts:162 `export interface ISettable<T, TChange = void>`：
// 只有 `set` 一项，基准把它与 IObservableWithChange 拼成 ISettableObservable。
template <typename T, typename TChange = std::monostate> struct ISettable
{
    // 对位 `set(value: T, transaction: ITransaction | undefined, change: TChange): void`
    virtual void set(const T &value, ITransaction *transaction, const TChange &change) = 0;
};

// 对位 observableInternal/base.ts:193 `export interface ISettableObservable<T, TChange>`。
// 基准写法是 `extends IObservableWithChange<T, TChange>, ISettable<T, TChange>`；基准靠结构化类型
// 让「可写值」同时被当成 `IObservable<T>` 用（createHotClass 两种返回值混在同一个 map 里）。
// C++ 的结构化没有对等物，故这里把 IObservable<T> 与 ISettable<T, TChange> 并列为基，
// 使 `shared_ptr<ISettableObservable<T>>` 能安全上转成 `shared_ptr<IObservable<T>>`；
// `TChange` 只参与 ISettable 一侧，observable 面按 monostate 呈现（本仓只用到默认情形）。
template <typename T, typename TChange = std::monostate>
struct ISettableObservable : IObservable<T>, ISettable<T, TChange>
{
};

// 对位 observableInternal/observables/constObservable.ts:13 `class ConstObservable<T>`。
template <typename T> class ConstObservable final : public IObservable<T>
{
public:
    explicit ConstObservable(T value) : m_value(std::move(value)) {}

    T get() const override { return m_value; }

    T read(const IReader *reader) const override
    {
        (void)reader; // 基准同样忽略 reader：常量值不参与依赖跟踪
        return m_value;
    }

    // 对位基准 `get debugName() { return this.toString(); }`（`Const: <value>`）：
    // 值要经 QVariant 才能拼进字符串，而对任意 T 都要求元类型注册，故只留前缀。
    QString debugName() const override { return QStringLiteral("Const"); }

private:
    T m_value;
};

// 对位 observableInternal/observables/constObservable.ts:10 `export function constObservable<T>(value: T)`。
template <typename T> std::shared_ptr<IObservable<T>> constObservable(T value)
{
    return std::make_shared<ConstObservable<T>>(std::move(value));
}

// 对位 observableInternal/observables/observableValue.ts 的 `class ObservableValue<T>`：
// 带调试名的可写值。观察者面未搬，故 `set` 只落值（见文件头第 2 条）。
template <typename T, typename TChange = std::monostate>
class ObservableValue final : public ISettableObservable<T, TChange>
{
public:
    ObservableValue(QString debugName, T initialValue)
        : m_debugName(std::move(debugName)), m_value(std::move(initialValue))
    {
    }

    T get() const override { return m_value; }

    T read(const IReader *reader) const override
    {
        (void)reader;
        return m_value;
    }

    QString debugName() const override { return m_debugName; }

    void set(const T &value, ITransaction *transaction, const TChange &change) override
    {
        (void)transaction;
        (void)change;
        m_value = value;
    }

private:
    QString m_debugName;
    T m_value;
};

// 对位 observableInternal/observables/observableValue.ts 的 `export function observableValue<T>`。
template <typename T>
std::shared_ptr<ISettableObservable<T>> observableValue(const QString &debugName, const T &initialValue)
{
    return std::make_shared<ObservableValue<T>>(debugName, initialValue);
}

// 对位 observableInternal/observables/observableSignalFromEvent.ts:19 `class FromEventObservableSignal`。
class FromEventObservableSignal final : public IObservable<void>
{
public:
    FromEventObservableSignal(QString debugName, const foundation::Event<void> &event)
        : m_debugName(std::move(debugName))
    {
        // 基准在首个观察者加入时订阅；观察者面未搬，故构造即订阅（见文件头第 6 条）。
        m_subscription = event([this]() { ++m_signalCount; });
    }

    void get() const override {}

    void read(const IReader *reader) const override { (void)reader; }

    QString debugName() const override { return m_debugName; }

    // 事件次数：观察者面缺席时，信号的可观测痕迹只有计数本身。
    int signalCount() const { return m_signalCount; }

private:
    QString m_debugName;
    std::unique_ptr<IDisposable> m_subscription;
    int m_signalCount = 0;
};

// 对位 observableInternal/observables/observableSignalFromEvent.ts:16
// `export function observableSignalFromEvent(owner, event, debugLocation?)`：
// debugLocation 是调试定位，不承载（见文件头第 5 条）。
inline std::shared_ptr<IObservable<void>> observableSignalFromEvent(const QString &owner,
                                                                    const foundation::Event<void> &event)
{
    return std::make_shared<FromEventObservableSignal>(owner, event);
}

} // namespace nextpilot::plotscope::base
