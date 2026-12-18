#pragma once

// 扩展点注册机制：对位基准 `ExtensionsRegistry` / `IExtensionPoint<T>`
// （workbench/services/extensions/common/extensionsRegistry.ts）。
//
// 基准分工（本类只做前一半）：
//   1. 机制层（本类）：使用方声明一个扩展点 id，扩展在 manifest 的 `contributes.<id>`
//      下写声明，机制按原样收集成条目交给声明方；机制**不认识任何键的字段语义**。
//   2. 语义层（使用方）：例如数据格式声明由数据引擎的 DataFormatRegistry 解释
//      （对位基准 workbench 的 `languagesExtensionPoint.ts` + `LanguagesRegistry`）。
//
// 骨架要能独立复用，就不能认识业务方言键：本类只做机制，键的语义归声明方。
//
// 与基准的有意差异：
//   - 不做 JSON Schema 引擎：`registerExtensionPoint` 只登记 id，字段校验由声明方在
//     解释原始 JSON 时自行完成（本仓无 schema 校验器，为此引一个引擎不划算）。
//   - 契约头只依赖 Qt Core，不引 IExtensionDescription：收集以 (owner, QJsonObject) 表达，
//     机制层不认识扩展描述类型，避免 extensions.hpp ↔ 机制头互相 include。
//   - 内置项注册后不撤、外置扩展按 owner 整批撤（`uncollect`）：两档只差撤不撤，
//     不维护两套注册路径。
//   - handler 每次收到的是该扩展点的全量声明（基准另带 delta 参数，本仓声明量小，不提供）。

#include "workbench/services/extensions/common/extensions.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

namespace nextpilot::plotscope::workbench {

class ExtensionsRegistry;

// 一个扩展点：对位基准 `IExtensionPoint<T>`（extensionsRegistry.ts:69）的名与 handler 两面。
//
// 基准形状：`name` + `setHandler(handler): IDisposable`，handler 只允许设一次
// （重复设置抛 Error，见 extensionsRegistry.ts 的 setHandler 实现）。本仓以「第二次返回 false」
// 表达同一约束——调用方是 C++，不抛异常。
//
// 与基准的差异：基准 `IExtensionPoint` 还带 `defaultExtensionKind` / `canHandleResolver`
// 与 JSON schema，本仓无对应机制（见文件头）。
class ExtensionPoint
{
public:
    QString name() const { return m_name; }

    // 基准 `setHandler(handler: IExtensionPointHandler<T>): IDisposable`。
    // 设置后立刻收到一次全量；此后该点每次增删都再收一次全量。
    // 已设置过返回 false（对位基准「Handler already set!」）。
    bool setHandler(std::function<void(const QList<ExtensionPointContribution> &)> handler);

    // 撤销 handler（对位基准 setHandler 返回的 IDisposable）。
    void clearHandler();

    bool hasHandler() const { return static_cast<bool>(m_handler); }

private:
    friend class ExtensionsRegistry;
    explicit ExtensionPoint(QString name) : m_name(std::move(name)) {}

    QString m_name;
    std::function<void(const QList<ExtensionPointContribution> &)> m_handler;
};

class ExtensionsRegistry
{
public:
    static ExtensionsRegistry &instance();

    // === 声明方：登记扩展点（幂等），返回该点的稳定句柄 ===
    // 对位基准 `ExtensionsRegistry.registerExtensionPoint<T>({ extensionPoint, ... })`：
    // 返回的对象即 IExtensionPoint，声明方在上面 setHandler。
    ExtensionPoint *registerExtensionPoint(const QString &extensionPoint);
    bool isExtensionPoint(const QString &extensionPoint) const;
    QStringList extensionPoints() const;

    // === 收集：manifest 声明与运行期投影都走这里 ===
    void collect(const QString &extensionPoint, const QString &owner, const QJsonObject &value);
    void uncollect(const QString &owner); // 某扩展卸载：撤它的全部声明
    void clear();                         // 仅测试

    QList<ExtensionPointContribution> contributions(const QString &extensionPoint) const;
    QStringList owners(const QString &extensionPoint) const;

    // 变更通知：返回 token，用于 offDidChange。参数为发生变化的扩展点 id。
    // 声明方通常改用 ExtensionPoint::setHandler；本接口留给不持有扩展点句柄的观察者。
    int onDidChange(const std::function<void(const QString &extensionPoint)> &listener);
    void offDidChange(int token);

private:
    ExtensionsRegistry() = default;
    void fire(const QString &extensionPoint);

    QHash<QString, QList<ExtensionPointContribution>> m_byPoint;
    QHash<QString, ExtensionPoint> m_points; // 句柄池：未登记的 key 没有条目
    QStringList m_order;                     // 扩展点声明顺序（对位基准的声明序：影响覆盖与诊断顺序）
    QHash<int, std::function<void(const QString &)>> m_listeners;
    int m_nextToken = 1;
};

} // namespace nextpilot::plotscope::workbench
