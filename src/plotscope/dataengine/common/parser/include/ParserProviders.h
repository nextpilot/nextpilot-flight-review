#pragma once

// 解析器 provider 注册点：每个模块/扩展贡献自己的 parser（对位 VSCode
// `languages.registerXxxProvider` 的自由函数形态）。
//
// 退役说明（架构退约，非改名）：
//   - 旧 parserProviders 是个 static class（静态全局表 + 全 static 方法），既不是
//     DI service、无 provider 注册、也没有 accessor.get —— "Service" 名不副实。
//   - 现在降为 namespace 自由函数注册点：模块用 PS_REGISTER_PARSER 宏自贡献
//     provider 条目；宿主按 id / 后缀 / 首行取用。发现层另有 DatatypesRegistry
//     （contributes.datatypes），本注册点只负责执行层 vtable 与元数据。
//
// 注册只发生在进程启动期（静态自注册；插件 dlopen 路径走 addPlugin），
// 此后只读。进程一份的 provider 表是插件机制的必需形态（VSCode 亦如此）。
//
// 贡献契约（三条硬约束，新增 parser 不得违反）：
//   1. 加新 parser 只新增自己的 TU + 末尾一行 PS_REGISTER_PARSER，不改任何现有代码；
//   2. 任何模块/工具箱都能贡献 parser，无需向中心装配点登记；
//   3. 宿主/装配层禁止 include 任何具体 parser 的头，只经本公共契约头按 id/后缀/首行取用。
// 因此本注册点刻意保持"公共头 + 模块自注册宏"形态：改回 Service/Registry 契约类、
// 或改成集中装配函数逐个 include 具体 parser，都会同时破坏上述三条。

#include "ps_parser_spi.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include <memory>

namespace nextpilot::plotscope::parser {

// 已登记的解析器 provider。
struct ParserEntry
{
    PsParserInfo info{}; // 元数据副本（id/display_name/extensions 等）
    const PsParserVtable *vtable = nullptr;
    QString provider;      // 来源标识："builtin:<模块路径>" 或 "plugin:<文件名>"
    bool isPlugin = false; // 是否来自外部插件（卸载时需释放句柄）
};

namespace parserProviders {

// === 注册（模块自贡献）===
bool registerParser(const PsParserInfo &info, const PsParserVtable *vtable, const QString &provider);
bool addPlugin(const PsParserInfo &info, const PsParserVtable *vtable, std::shared_ptr<void> pluginHandle,
               const QString &provider);
bool unregister(const QString &id);

// === 查询 ===
const ParserEntry *entry(const QString &id);
const PsParserVtable *vtable(const QString &id);
QStringList ids();
int count();

// 按文件后缀找（带点，小写，如 ".ulg"）。
const ParserEntry *findByExtension(const QString &suffix);
// 按内容嗅探：给一段头字节，逐个问 can_sniff 的解析器。
const ParserEntry *findBySniff(const QByteArray &head);
// 已登记但未能匹配任何已知规则的（诊断用）。
QStringList unresolvedExtensions();

// 清空（仅测试用）。
void reset();

} // namespace parserProviders

// 内部扩展的静态自注册宏：每个解析器 TU 贡献自己的 provider。
//
// 用法（解析器 TU 末尾一行）：PS_REGISTER_PARSER(UlogParserSpi)
#define PS_REGISTER_PARSER(Cls)                                                                                        \
    namespace {                                                                                                        \
    const bool g_ps_parser_reg_ = ::nextpilot::plotscope::parser::parserProviders::registerParser(                     \
        Cls::parserInfo(), Cls::parserVtable(), QStringLiteral("builtin"));                                            \
    }

} // namespace nextpilot::plotscope::parser
