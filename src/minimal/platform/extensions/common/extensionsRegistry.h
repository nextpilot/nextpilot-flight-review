#pragma once

// 扩展点注册机制：对位基准 `ExtensionsRegistry` / `IExtensionPoint`
// （platform/extensions/common/extensionsRegistry.ts）。
//
// 基准分工（本类只做前一半）：
//   1. 机制层（本类）：使用方声明一个扩展点 id，扩展在 manifest 的 `contributes.<id>`
//      下写声明，机制按原样收集成条目交给声明方；机制**不认识任何键的字段语义**。
//   2. 语义层（使用方）：例如数据格式声明由 dataset 的 DataFormatRegistry 解释
//      （对位基准 workbench 的 `languagesExtensionPoint.ts` + `LanguagesRegistry`）。
//
// 本仓此前是另一套老写法：`IExtensionContributions` 为每个键硬编码一个 struct 字段，
// 解析器逐键手写校验，`datatypes`（数据格式）这个概念因此焊进了骨架 —— 骨架要能独立
// 复用，就不该认识业务方言键。本类把机制抽出来，键的语义归声明方。
//
// 与基准的有意差异：
//   - 不做 JSON Schema 引擎：`registerExtensionPoint` 只登记 id，字段校验由声明方在
//     解释原始 JSON 时自行完成（本仓无 schema 校验器，为此引一个引擎不划算）。
//   - 契约头只依赖 Qt Core，不引 IExtensionDescription：收集以 (owner, QJsonObject) 表达，
//     机制层不认识扩展描述类型，避免 extensions.hpp ↔ 机制头互相 include。
//   - 内置项注册后不撤、外置扩展按 owner 整批撤（`uncollect`）：两档只差撤不撤，
//     不维护两套注册路径。

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

namespace nextpilot::plotscope::workbench {

// 一条已收集的扩展点声明：原始 JSON，未解释语义。
struct ExtensionPointContribution
{
    QString owner;     // 声明者（扩展 id / 内置贡献点名）；卸载按 owner 整批撤
    QJsonObject value; // contributes.<extensionPoint>[] 的一个元素
};

class ExtensionsRegistry
{
public:
    static ExtensionsRegistry &instance();

    // === 声明方：登记扩展点（幂等）；首次登记返回 true ===
    bool registerExtensionPoint(const QString &extensionPoint);
    bool isExtensionPoint(const QString &extensionPoint) const;
    QStringList extensionPoints() const;

    // === 收集：manifest 声明与运行期投影都走这里 ===
    void collect(const QString &extensionPoint, const QString &owner, const QJsonObject &value);
    void uncollect(const QString &owner); // 某扩展卸载：撤它的全部声明
    void clear();                         // 仅测试

    QList<ExtensionPointContribution> contributions(const QString &extensionPoint) const;
    QStringList owners(const QString &extensionPoint) const;

    // 变更通知：返回 token，用于 offDidChange。参数为发生变化的扩展点 id。
    int onDidChange(const std::function<void(const QString &extensionPoint)> &listener);
    void offDidChange(int token);

private:
    ExtensionsRegistry() = default;
    void fire(const QString &extensionPoint);

    QHash<QString, QList<ExtensionPointContribution>> m_byPoint;
    QStringList m_order; // 扩展点声明顺序（对位基准的声明序：影响覆盖与诊断顺序）
    QHash<int, std::function<void(const QString &)>> m_listeners;
    int m_nextToken = 1;
};

} // namespace nextpilot::plotscope::workbench
