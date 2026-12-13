#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::context {

// 解析器目录的宿主门面（M4 前置修：modules 不许直接 include parserProviders）。
//
// 只有 libs/context 能碰 libs/parser；模块/CLI 想知道"某个文件该用哪个格式、
// 注册表里有哪些后缀"，一律走这里，不自己写扩展名表。
//
// 单一真相：格式声明只有一份索引——宿主 `DatatypesRegistry`
// （manifest `contributes.datatypes` + dataload 投影的内置解析器元数据）。
// 本门面不再自己扫 `parserProviders` 建后缀表，改为经下面的 `IFormatIndex` 窄口读宿主索引：
//   - `ps_context` 是 L1，不能 include minimal 的 `DatatypesRegistry`（壳层），故以窄接口隔离；
//   - 适配器由 dataload 启动期安装（`FormatIndexAdapter`），壳与业务互不反向依赖。
// 未安装（无工作台宿主：纯 headless/单测）时各发现查询返回空；执行链仍走 `parserProviders`。
//
// 线程与生命周期契约：索引安装只发生在工作台启动期，此后按只读使用。
namespace ParserCatalog {

// 宿主格式索引的 L1 侧视图（不是新契约，只为隔离壳层类型）。
class IFormatIndex
{
public:
    virtual ~IFormatIndex() = default;

    // 后缀 → 格式 id；带点/不带点等价、大小写不敏感；未登记返回空串。
    virtual QString idForSuffix(const QString &suffix) const = 0;
    // 路径后缀 → 格式 id。
    virtual QString idForPath(const QString &path) const = 0;
    // 首行字节嗅探 → 格式 id（空 = 未命中）。
    virtual QString idForFirstLine(const QByteArray &head) const = 0;
    // 全部已声明格式 id。
    virtual QStringList ids() const = 0;
    // 已声明后缀（带点小写、去重）。
    virtual QStringList suffixes() const = 0;
    // 格式展示名（无声明或未给别名时回退 id）。
    virtual QString displayName(const QString &id) const = 0;
    // 某格式声明的后缀（带点原始值）。
    virtual QStringList extensions(const QString &id) const = 0;
};

// 安装宿主索引（宿主启动期调一次；nullptr 撤销）。返回上一次安装的指针，便于嵌套还原。
const IFormatIndex *setFormatIndex(const IFormatIndex *index);
// 当前安装的索引（未安装返回 nullptr）。
const IFormatIndex *formatIndex();

// 后缀 → 解析器 id；未登记返回空串。前导点可省（"csv" 与 ".csv" 等价），大小写不敏感。
QString formatForSuffix(const QString &suffix);

// 路径的后缀 → 解析器 id；无后缀或未登记返回空串。
QString formatForPath(const QString &path);

// 已登记后缀，去重、带点小写（如 ".csv" ".ulg"）。
QStringList suffixes();

// 已登记后缀对应的收集 pattern（如 "*.csv" "*.ulg"）。
QStringList patterns();

// 已登记解析器 id（UI 选择器/来源画廊用）。
QStringList ids();

// 解析器的展示名；无登记或展示名为空时回退 id。
QString displayNameOf(const QString &id);

// 解析器声明的后缀（不带点的原始值）；无登记返回空。
QStringList extensionsOf(const QString &id);

// 解析器是否声明了内容嗅探（执行面能力位，不属声明索引）。
bool canSniff(const QString &id);

} // namespace ParserCatalog

} // namespace nextpilot::plotscope::context
