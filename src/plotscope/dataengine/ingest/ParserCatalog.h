#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::context {

// 解析器目录的宿主门面（模块不直连解析器注册点）。
//
// 单一真相：格式身份只有一份——数据引擎的 `DataFormatRegistry`
// （对位基准 `LanguagesRegistry`：manifest 的 `contributes.datatypes` 与内置格式声明在
// 同一张表里合并）。本门面是它的取用口，不再自带 fallback 表、也不再接受"安装一个索引"。
//
// 执行面能力位（`canSniff`）取自解析器注册点：那是"某个解析器能不能自己嗅探"的实现能力，
// 不属于格式身份声明。
namespace ParserCatalog {

// 后缀 → 格式 id；未登记返回空串。前导点可省（"csv" 与 ".csv" 等价），大小写不敏感。
QString formatForSuffix(const QString &suffix);

// 路径的后缀 → 格式 id；无后缀或未登记返回空串。
QString formatForPath(const QString &path);

// 已登记后缀，去重、带点小写（如 ".csv" ".ulg"）。
QStringList suffixes();

// 已登记后缀对应的收集 pattern（如 "*.csv" "*.ulg"）。
QStringList patterns();

// 已登记格式 id（UI 选择器/来源画廊用）。
QStringList ids();

// 格式的展示名；无登记或展示名为空时回退 id。
QString displayNameOf(const QString &id);

// 格式声明的后缀（带点）；无登记返回空。
QStringList extensionsOf(const QString &id);

// 该格式的解析器是否声明了内容嗅探（执行面能力位，不属身份声明）。
bool canSniff(const QString &id);

} // namespace ParserCatalog

} // namespace nextpilot::plotscope::context
