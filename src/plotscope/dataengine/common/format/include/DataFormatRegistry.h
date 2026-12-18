#pragma once

#include "DataFormatContribution.h"

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

namespace nextpilot::plotscope::dataengine {

// 数据格式注册表：对位基准 `LanguagesRegistry`（`editor/common/services/languagesRegistry.ts`），
// 本仓的数据面版本。
//
// 分工（与骨架的扩展点机制配套）：
//   - 骨架 `ExtensionsRegistry` 只收集"已声明的扩展点"下的原始 JSON，不认识字段语义；
//   - 本类声明扩展点 `datatypes`，把原始 JSON 解释成 `DataFormatContribution`、
//     建立后缀/首行索引、维护合并与卸载，是格式身份的唯一真相。
// 谁都能往里声明：dataset 自带的通用格式（csv / pspx / customProtocol）、toolbox 的内置
// 扩展（ulog / blf / mdf / rosbag2 / nmea）、将来的外置插件 —— 三者只差注册时机，
// 都经骨架机制收集、由本类解释（对位基准 basic-languages 与扩展共用 LanguagesRegistry）。
//
// 合并口径照基准 `_mergeLanguage`：同 id 多次声明**合并**（extensions / aliases 累加去重、
// displayName 取首个非空），不后声明覆盖前声明 —— 这与骨架旧实现（DatatypesRegistry 的
// 覆盖语义）不同，是有意对齐：一个格式可以被多处补充声明（内置给后缀、扩展再加别名）。
//
// 查询口径：后缀/首行按声明顺序（`formats()` 顺序）先到先得，与基准
// `LanguagesRegistry.getExtensions` 的归一化索引一致。
class DataFormatRegistry
{
public:
    // 扩展点 id：manifest 里写 `contributes.datatypes[]`。
    static constexpr const char *kExtensionPoint = "datatypes";

    static DataFormatRegistry &instance();

    // === 登记 ===
    // 解释一条声明并登记；issue 非空时写入拒收原因（id 缺失等）。
    bool declare(const QString &owner, const QJsonObject &value, QStringList *issues = nullptr);
    // 按声明者整批撤（外置扩展卸载；内置项注册后不撤）。
    void undeclare(const QString &owner);
    // 清空（仅测试）。
    void clear();

    // === 查询 ===
    QString formatForSuffix(const QString &suffix) const;
    QString formatForPath(const QString &path) const;
    QString sniffFormat(const QByteArray &head) const;
    QStringList formats() const;  // 已声明格式 id（声明顺序）
    QStringList suffixes() const; // 已声明后缀（带点小写、去重、声明顺序）
    const DataFormatContribution *entry(const QString &id) const;

    // 表变更通知（登记/卸载后触发）；返回 token 用于 offDidChange。
    int onDidChange(const std::function<void()> &listener);
    void offDidChange(int token);

private:
    DataFormatRegistry() = default;
    // 从骨架机制收集到的全部 datatypes 声明重建索引。
    void rebuild();
    void fire();

    QHash<QString, DataFormatContribution> m_byId;
    QStringList m_order;                      // 声明顺序：嗅探与"先到先得"的优先级
    QHash<QString, QString> m_suffixToFormat; // 后缀 → id（归一化后）
    QHash<int, std::function<void()>> m_listeners;
    int m_nextToken = 1;
    int m_pointToken = 0; // 骨架机制变更订阅 token
};

} // namespace nextpilot::plotscope::dataengine
