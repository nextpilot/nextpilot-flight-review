#pragma once

// 对位 VSCode `src/vs/platform/environment/node/argv.ts`：CLI 选项声明表 + 解析 + help/version。
// 结构体 / 函数 / 常量名逐字对齐基准；类型承载差异（TS 泛型/union → C++ 模板/variant）如实登记。
// 解析内核委托 Qt QCommandLineParser（Qt 承载，语义对位基准 minimist），基准特有语义写薄适配层。

#include "platform/environment/common/argv.h"

#include <QString>
#include <QTextStream>

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::environment::argv {

// 对位 argv.ts:14-19 `const helpCategories = { o, e, t, m }`：基准是非显式导出的 const 对象字面量，
// 没有类型名。C++ 用同形的无名类 + 具名常量承载，键名沿用基准小写。
inline constexpr struct
{
    const char *o = "Options";
    const char *e = "Extensions Management";
    const char *t = "Troubleshooting";
    const char *m = "Model Context Protocol";
} helpCategories;

// 对位 argv.ts:21-31 `Option<OptionType>`：type 在基准是 `'boolean' | 'string' | 'string[]'`
// 字面量联合（argv.ts:42-45），没有独立类型名；C++ 用 QString 直接承载字面量本身，
// 取值沿用基准拼写。
struct Option
{
    QString type = QStringLiteral("boolean");
    std::optional<QString> alias;
    std::vector<QString> deprecates;
    std::vector<QString> args; // 帮助文案的 <arg> 占位（args: string | string[]）
    std::optional<QString> description;
    std::optional<QString> deprecationMessage;
    bool allowEmptyValue = false;
    std::optional<char> cat; // 'o' | 'e' | 't' | 'm'
    bool global = false;
};

// 对位 argv.ts:33-38 Subcommand<T>
struct Subcommand
{
    std::optional<QString> description;
    std::optional<QString> deprecationMessage;
    // options 以 (flag -> Option) 扁平表承载；嵌套子命令（tunnel.user.login）用 "user.login" 点分键。
    std::vector<std::pair<QString, Option>> options;
};

// 对位 argv.ts:40-46 OptionDescriptions<T>：映射值是 `Option<...> | Subcommand<...>` 联合，
// 基准靠判别字段 `type`（`'boolean' | 'string' | 'string[]' | 'subcommand'`）区分；
// C++ 用 std::variant 承载，判别即变体下标，与基准判别字段等价。
using OptionDescriptions = std::vector<std::pair<QString, std::variant<Option, Subcommand>>>;

// 对位 argv.ts:48 NATIVE_CLI_COMMANDS（'tunnel' | 'serve-web' | 'agent'）
inline constexpr const char *NATIVE_CLI_COMMANDS[] = {"tunnel", "serve-web", "agent"};

// 对位 argv.ts:50-260 OPTIONS（全表，逐字登记；在 argv.cpp 定义）
const OptionDescriptions &options();

// 对位 argv.ts:262-269 ErrorReporter（四类回调 + getSubcommandReporter）
struct ErrorReporter
{
    std::function<void(const QString &id)> onUnknownOption = [](const QString &) {};
    std::function<void(const QString &id, const QString &usedValue)> onMultipleValues = [](const QString &,
                                                                                           const QString &) {};
    std::function<void(const QString &id)> onEmptyValue = [](const QString &) {};
    std::function<void(const QString &deprecatedId, const QString &message)> onDeprecatedOption =
        [](const QString &, const QString &) {};
    std::function<std::shared_ptr<ErrorReporter>(const QString &command)> getSubcommandReporter;
};

// 对位 argv.ts:271-276 ignoringReporter
ErrorReporter &ignoringReporter();

// 对位 argv.ts:278-422 parseArgs<T>
// 返回 NativeParsedArgs；解析语义逐字对位基准六阶段。
NativeParsedArgs parseArgs(const QStringList &args, const OptionDescriptions &options,
                           ErrorReporter &errorReporter = ignoringReporter());

// 便捷重载：用基准 OPTIONS 表解析
NativeParsedArgs parseCLIProcessArgv(const QStringList &args);

// 对位 argv.ts:424-437 formatUsage
QString formatUsage(const QString &optionId, const Option &option);

// 对位 argv.ts:440-448 formatOptions
QStringList formatOptions(const std::vector<std::pair<QString, Option>> &options, int columns);

// 对位 argv.ts:450-469 formatUsageTexts（内部用，导出便于单测）
QStringList formatUsageTexts(const std::vector<std::pair<QString, QString>> &usageTexts, int columns);

// 对位 argv.ts:471-473 indent
QString indent(int count);

// 对位 argv.ts:475-487 wrapText
QStringList wrapText(const QString &text, int columns);

// 对位 argv.ts:489-538 buildHelpMessage
struct HelpCapabilities
{
    bool noPipe = false;
    bool noInputFiles = false;
    bool isChat = false;
};
QString buildHelpMessage(const QString &productName, const QString &executableName, const QString &version,
                         const OptionDescriptions &options,
                         const std::optional<HelpCapabilities> &capabilities = std::nullopt);

// 对位 argv.ts:540-557 buildStdinMessage
QString buildStdinMessage(const QString &executableName, bool isChat = false);

// 对位 argv.ts:559-561 buildVersionMessage
QString buildVersionMessage(const std::optional<QString> &version, const std::optional<QString> &commit,
                            const QString &arch);

} // namespace nextpilot::plotscope::environment::argv
