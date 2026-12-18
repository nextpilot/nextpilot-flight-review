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
// 分工（照基准的双层结构）：
//   - 本类只维护「格式身份表」：声明 → 后缀/首行索引、合并与卸载，是格式身份的唯一真相；
//     **不认识扩展点机制**（对位 editor 侧不认识 workbench 的 `languagesExtPoint`）。
//   - 扩展点 `datatypes` 的声明与消费在工作台层（`languagesExtPoint` 在
//     workbench/services/language/common/languageService.ts:40）；工作台把机制收到的声明
//     逐条喂给本类的 declare()，扩展卸载时按 owner 调 undeclare()。
// 谁都能往里声明：dataset 自带的通用格式（csv / pspx / customProtocol）、toolbox 的内置
// 扩展（ulog / blf / mdf / rosbag2 / nmea）、将来的外置插件 —— 三者只差注册时机，
// 都进同一张表（对位基准 basic-languages 与扩展共用 LanguagesRegistry）。
//
// 合并口径照基准 `_mergeLanguage`：同 id 多次声明**合并**（extensions / aliases 累加去重、
// displayName 取首个非空），不后声明覆盖前声明 —— 这是基准语义：一个格式可以被多处补充声明
// （内置给后缀、扩展再加别名）。
//
// 查询口径：后缀/首行按声明顺序（`formats()` 顺序）先到先得，与基准
// `LanguagesRegistry.getExtensions` 的归一化索引一致。
class DataFormatRegistry
{
public:
    // 扩展点 id：manifest 里写 `contributes.datatypes[]`。由工作台层注册该扩展点。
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
    // 一条登记声明（原始 JSON + 声明者）：表的唯一真源，索引一律由它重建。
    struct Declaration
    {
        QString owner;
        QJsonObject value;
    };
    void rebuild();
    void fire();

    QList<Declaration> m_declarations; // 声明序：重建索引与"先到先得"的依据
    QHash<QString, DataFormatContribution> m_byId;
    QStringList m_order;                      // 声明顺序：嗅探与"先到先得"的优先级
    QHash<QString, QString> m_suffixToFormat; // 后缀 → id（归一化后）
    QHash<int, std::function<void()>> m_listeners;
    int m_nextToken = 1;
};

} // namespace nextpilot::plotscope::dataengine
