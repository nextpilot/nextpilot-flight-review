#include "platform/environment/node/argv.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QHash>
#include <QRegularExpression>
#include <QStringList>
#include <QVariant>

#include <algorithm>

#ifdef Q_OS_UNIX
#include <unistd.h>
#endif

namespace nextpilot::plotscope::environment::argv {
namespace {

Option booleanOpt(std::optional<char> cat = std::nullopt, std::optional<QString> alias = std::nullopt,
                  std::vector<QString> deprecates = {}, std::optional<QString> description = std::nullopt,
                  bool global = false, std::vector<QString> args = {})
{
    Option o;
    o.type = QStringLiteral("boolean");
    o.cat = cat;
    o.alias = std::move(alias);
    o.deprecates = std::move(deprecates);
    o.args = std::move(args);
    o.description = std::move(description);
    o.global = global;
    return o;
}

Option stringOpt(std::optional<char> cat = std::nullopt, std::optional<QString> alias = std::nullopt,
                 std::vector<QString> args = {}, std::optional<QString> description = std::nullopt,
                 bool allowEmptyValue = false, bool global = false)
{
    Option o;
    o.type = QStringLiteral("string");
    o.cat = cat;
    o.alias = std::move(alias);
    o.args = std::move(args);
    o.description = std::move(description);
    o.allowEmptyValue = allowEmptyValue;
    o.global = global;
    return o;
}

Option stringArrayOpt(std::optional<char> cat = std::nullopt, std::optional<QString> alias = std::nullopt,
                      std::vector<QString> args = {}, std::optional<QString> description = std::nullopt,
                      bool allowEmptyValue = false, bool global = false)
{
    Option o = stringOpt(cat, std::move(alias), std::move(args), std::move(description), allowEmptyValue, global);
    o.type = QStringLiteral("string[]");
    return o;
}

// 判别字段访问：基准以 `entry.type === 'subcommand'` 区分联合成员，C++ 侧判别由 variant 下标
// 承载，以下三个读法逐处对位该判别字段。
bool isSubcommandEntry(const std::variant<Option, Subcommand> &entry)
{
    return std::holds_alternative<Subcommand>(entry);
}

const Option *asOption(const std::variant<Option, Subcommand> &entry) { return std::get_if<Option>(&entry); }

const Subcommand *asSubcommand(const std::variant<Option, Subcommand> &entry)
{
    return std::get_if<Subcommand>(&entry);
}

std::variant<Option, Subcommand> opt(Option o) { return o; }

std::variant<Option, Subcommand> sub(Subcommand s) { return s; }

} // namespace

// 对位 argv.ts:50-260 OPTIONS（全表，按基准出现顺序，逐字登记元数据）
const OptionDescriptions &options()
{
    static const OptionDescriptions table = {
        // subcommands (argv.ts:51-103)
        {"chat",
         sub(Subcommand{
             QStringLiteral("Pass in a prompt to run in a chat session in the current working directory."),
             std::nullopt,
             {
                 {"_", stringArrayOpt(std::nullopt, std::nullopt, {}, QStringLiteral("The prompt to use as chat."))},
                 {"mode", stringOpt('o', QStringLiteral("m"), {QStringLiteral("mode")},
                                    QStringLiteral("The mode to use for the chat session."))},
                 {"add-file", stringArrayOpt('o', QStringLiteral("a"), {QStringLiteral("path")},
                                             QStringLiteral("Add files as context to the chat session."))},
                 {"maximize", booleanOpt('o', std::nullopt, {}, QStringLiteral("Maximize the chat session view."))},
                 {"reuse-window",
                  booleanOpt('o', QStringLiteral("r"), {},
                             QStringLiteral("Force to use the last active window for the chat session."))},
                 {"new-window", booleanOpt('o', QStringLiteral("n"), {},
                                           QStringLiteral("Force to open an empty window for the chat session."))},
                 {"profile",
                  stringOpt('o', std::nullopt, {QStringLiteral("profileName")},
                            QStringLiteral("Opens the provided folder or workspace with the given profile and "
                                           "associates the profile with the workspace. If the profile does not "
                                           "exist, a new empty one is created."))},
                 {"help", booleanOpt(std::nullopt, QStringLiteral("h"), {}, QStringLiteral("Print usage."))},
             }})},
        {"serve-web", sub(Subcommand{QStringLiteral("Run a server that displays the editor UI in browsers."),
                                     std::nullopt,
                                     {
                                         {"cli-data-dir",
                                          stringOpt(std::nullopt, std::nullopt, {QStringLiteral("dir")},
                                                    QStringLiteral("Directory where CLI metadata should be stored."))},
                                         {"disable-telemetry", booleanOpt()},
                                         {"telemetry-level", stringOpt()},
                                     }})},
        {"agent", sub(Subcommand{
                      QStringLiteral("Start and interact with AI agent hosts."),
                      std::nullopt,
                      {
                          {"cli-data-dir", stringOpt(std::nullopt, std::nullopt, {QStringLiteral("dir")},
                                                     QStringLiteral("Directory where CLI metadata should be stored."))},
                          {"disable-telemetry", booleanOpt()},
                          {"telemetry-level", stringOpt()},
                      }})},
        {"tunnel",
         sub(Subcommand{
             QStringLiteral(
                 "Make the current machine accessible from vscode.dev or other machines through a secure tunnel."),
             std::nullopt,
             {
                 {"cli-data-dir", stringOpt(std::nullopt, std::nullopt, {QStringLiteral("dir")},
                                            QStringLiteral("Directory where CLI metadata should be stored."))},
                 {"disable-telemetry", booleanOpt()},
                 {"telemetry-level", stringOpt()},
             }})},

        // options (argv.ts:104-259)，按基准顺序
        // 以下五个 boolean 键在基准里带 args（help 显示 <arg> 占位符）；booleanOpt 第 6 位承载 args。
        {"diff", opt(booleanOpt('o', QStringLiteral("d"), {}, QStringLiteral("Compare two files with each other."),
                                false, {QStringLiteral("file"), QStringLiteral("file")}))},
        {"merge",
         opt(booleanOpt(
             'o', QStringLiteral("m"), {},
             QStringLiteral("Perform a three-way merge by providing paths for two modified versions of a "
                            "file, the common origin of both modified versions and the output file to "
                            "save merge results."),
             false,
             {QStringLiteral("path1"), QStringLiteral("path2"), QStringLiteral("base"), QStringLiteral("result")}))},
        {"add", opt(booleanOpt('o', QStringLiteral("a"), {}, QStringLiteral("Add folder(s) to the last active window."),
                               false, {QStringLiteral("folder")}))},
        {"remove",
         opt(booleanOpt('o', std::nullopt, {}, QStringLiteral("Remove folder(s) from the last active window."), false,
                        {QStringLiteral("folder")}))},
        {"goto", opt(booleanOpt('o', QStringLiteral("g"), {},
                                QStringLiteral("Open a file at the path on the specified line and character position."),
                                false, {QStringLiteral("file:line[:character]")}))},
        {"new-window", opt(booleanOpt('o', QStringLiteral("n"), {}, QStringLiteral("Force to open a new window.")))},
        {"reuse-window",
         opt(booleanOpt('o', QStringLiteral("r"), {},
                        QStringLiteral("Force to open a file or folder in an already opened window.")))},
        {"agents",
         opt(booleanOpt('o', std::nullopt, {QStringLiteral("sessions")},
                        QStringLiteral("Opens the agents window. If a folder is provided, opens a new session with "
                                       "that folder selected.")))},
        {"session-title-base64", opt(stringOpt())},
        {"wait", opt(booleanOpt('o', QStringLiteral("w"), {},
                                QStringLiteral("Wait for the files to be closed before returning.")))},
        {"waitMarkerFilePath", opt(stringOpt())},
        {"locale", opt(stringOpt('o', std::nullopt, {QStringLiteral("locale")},
                                 QStringLiteral("The locale to use (e.g. en-US or zh-TW).")))},
        {"user-data-dir", opt(stringOpt('o', std::nullopt, {QStringLiteral("dir")},
                                        QStringLiteral("Specifies the directory that user data is kept in. Can be "
                                                       "used to open multiple distinct instances of Code.")))},
        {"profile", opt(stringOpt('o', std::nullopt, {QStringLiteral("profileName")},
                                  QStringLiteral("Opens the provided folder or workspace with the given profile and "
                                                 "associates the profile with the workspace. If the profile does not "
                                                 "exist, a new empty one is created.")))},
        {"help", opt(booleanOpt('o', QStringLiteral("h"), {}, QStringLiteral("Print usage.")))},

        {"extensions-dir", opt(stringOpt('e', std::nullopt, {QStringLiteral("dir")},
                                         QStringLiteral("Set the root path for extensions.")))},
        {"extensions-download-dir", opt(stringOpt())},
        {"builtin-extensions-dir", opt(stringOpt())},
        {"shared-data-dir", opt(stringOpt())},
        {"list-extensions", opt(booleanOpt('e', std::nullopt, {}, QStringLiteral("List the installed extensions.")))},
        {"agent-plugins-dir", opt(stringOpt())},
        {"agents-user-data-dir", opt(stringOpt())},
        {"agents-extensions-dir", opt(stringOpt())},
        {"show-versions",
         opt(booleanOpt('e', std::nullopt, {},
                        QStringLiteral("Show versions of installed extensions, when using --list-extensions.")))},
        {"category",
         opt(stringOpt(
             'e', std::nullopt, {QStringLiteral("category")},
             QStringLiteral("Filters installed extensions by provided category, when using --list-extensions."),
             true))},
        {"install-extension",
         opt(stringArrayOpt('e', std::nullopt, {QStringLiteral("ext-id | path")},
                            QStringLiteral("Installs or updates an extension. The argument is either an extension id "
                                           "or a path to a VSIX. The identifier of an extension is "
                                           "'${publisher}.${name}'. Use '--force' argument to update to latest "
                                           "version. To install a specific version provide '@${version}'. For "
                                           "example: 'vscode.csharp@1.2.3'.")))},
        {"pre-release", opt(booleanOpt('e', std::nullopt, {},
                                       QStringLiteral("Installs the pre-release version of the extension, when using "
                                                      "--install-extension")))},
        {"uninstall-extension", opt(stringArrayOpt('e', std::nullopt, {QStringLiteral("ext-id")},
                                                   QStringLiteral("Uninstalls an extension.")))},
        {"update-extensions",
         opt(booleanOpt('e', std::nullopt, {}, QStringLiteral("Update the installed extensions.")))},
        {"enable-proposed-api",
         opt(stringArrayOpt('e', std::nullopt, {QStringLiteral("ext-id")},
                            QStringLiteral("Enables proposed API features for extensions. Can receive one or more "
                                           "extension IDs to enable individually."),
                            true))},

        {"add-mcp",
         opt(stringArrayOpt(
             'm', std::nullopt, {QStringLiteral("json")},
             QStringLiteral("Adds a Model Context Protocol server definition to the user profile. "
                            "Accepts JSON input in the form '{\"name\":\"server-name\",\"command\":...}'")))},

        {"version", opt(booleanOpt('t', QStringLiteral("v"), {}, QStringLiteral("Print version.")))},
        {"verbose",
         opt(booleanOpt('t', std::nullopt, {}, QStringLiteral("Print verbose output (implies --wait)."), true))},
        {"log",
         opt(stringArrayOpt('t', std::nullopt, {QStringLiteral("level")},
                            QStringLiteral("Log level to use. Default is 'info'. Allowed values are 'critical', "
                                           "'error', 'warn', 'info', 'debug', 'trace', 'off'. You can also configure "
                                           "the log level of an extension by passing extension id and log level in "
                                           "the following format: '${publisher}.${name}:${logLevel}'. For example: "
                                           "'vscode.csharp:trace'. Can receive one or more such entries."),
                            false, true))},
        {"status", opt(booleanOpt('t', QStringLiteral("s"), {},
                                  QStringLiteral("Print process usage and diagnostics information.")))},
        {"prof-startup", opt(booleanOpt('t', std::nullopt, {}, QStringLiteral("Run CPU profiler during startup.")))},
        {"prof-append-timers", opt(stringOpt())},
        {"prof-duration-markers", opt(stringArrayOpt())},
        {"prof-duration-markers-file", opt(stringOpt())},
        {"no-cached-data", opt(booleanOpt())},
        {"prof-startup-prefix", opt(stringOpt())},
        {"prof-v8-extensions", opt(booleanOpt())},
        {"disable-extensions", opt(booleanOpt('t', std::nullopt, {QStringLiteral("disableExtensions")},
                                              QStringLiteral("Disable all installed extensions. This option is not "
                                                             "persisted and is effective only when the command opens "
                                                             "a new window.")))},
        {"disable-extension", opt(stringArrayOpt('t', std::nullopt, {QStringLiteral("ext-id")},
                                                 QStringLiteral("Disable the provided extension. This option is not "
                                                                "persisted and is effective only when the command "
                                                                "opens a new window.")))},
        {"sync",
         opt(stringOpt('t', std::nullopt, {QStringLiteral("on | off")}, QStringLiteral("Turn sync on or off.")))},

        {"inspect-extensions",
         opt(stringOpt('t', std::nullopt, {QStringLiteral("port")},
                       QStringLiteral("Allow debugging and profiling of extensions. Check the developer tools for "
                                      "the connection URI."),
                       true))},
        {"inspect-brk-extensions",
         opt(stringOpt('t', std::nullopt, {QStringLiteral("port")},
                       QStringLiteral("Allow debugging and profiling of extensions with the extension host being "
                                      "paused after start. Check the developer tools for the connection URI."),
                       true))},
        {"disable-lcd-text", opt(booleanOpt('t', std::nullopt, {}, QStringLiteral("Disable LCD font rendering.")))},
        {"disable-gpu", opt(booleanOpt('t', std::nullopt, {}, QStringLiteral("Disable GPU hardware acceleration.")))},
        {"disable-chromium-sandbox",
         opt(booleanOpt('t', std::nullopt, {},
                        QStringLiteral("Use this option only when there is requirement to launch the application as "
                                       "sudo user on Linux or when running as an elevated user in an applocker "
                                       "environment on Windows.")))},
        {"sandbox", opt(booleanOpt())},
        {"locate-shell-integration-path",
         opt(stringOpt('t', std::nullopt, {QStringLiteral("shell")},
                       QStringLiteral("Print the path to a terminal shell integration script. Allowed values are "
                                      "'bash', 'pwsh', 'zsh' or 'fish'.")))},
        {"telemetry",
         opt(booleanOpt('t', std::nullopt, {}, QStringLiteral("Shows all telemetry events which VS code collects.")))},

        {"remote", opt(stringOpt(std::nullopt, std::nullopt, {}, std::nullopt, true))},
        {"folder-uri", opt(stringArrayOpt('o', std::nullopt, {QStringLiteral("uri")}, std::nullopt))},
        {"file-uri", opt(stringArrayOpt('o', std::nullopt, {QStringLiteral("uri")}, std::nullopt))},

        {"locate-extension", opt(stringArrayOpt())},
        {"extensionDevelopmentPath", opt(stringArrayOpt())},
        {"extensionDevelopmentKind", opt(stringArrayOpt())},
        {"extensionTestsPath", opt(stringOpt())},
        {"hidden-window", opt(booleanOpt())},
        {"extensionEnvironment", opt(stringOpt())},
        {"debugId", opt(stringOpt())},
        {"debugRenderer", opt(booleanOpt())},
        {"inspect-ptyhost", opt(stringOpt(std::nullopt, std::nullopt, {}, std::nullopt, true))},
        {"inspect-brk-ptyhost", opt(stringOpt(std::nullopt, std::nullopt, {}, std::nullopt, true))},
        {"inspect-agenthost", opt(stringOpt(std::nullopt, std::nullopt, {}, std::nullopt, true))},
        {"inspect-brk-agenthost", opt(stringOpt(std::nullopt, std::nullopt, {}, std::nullopt, true))},
        {"inspect-sharedprocess", opt(stringOpt(std::nullopt, std::nullopt, {}, std::nullopt, true))},
        {"inspect-brk-sharedprocess", opt(stringOpt(std::nullopt, std::nullopt, {}, std::nullopt, true))},
        {"export-default-configuration", opt(stringOpt())},
        {"export-policy-data", opt(stringOpt(std::nullopt, std::nullopt, {}, std::nullopt, true))},
        {"export-default-keybindings", opt(stringOpt(std::nullopt, std::nullopt, {}, std::nullopt, true))},
        {"install-source", opt(stringOpt())},
        {"enable-smoke-test-driver", opt(booleanOpt())},
        {"skip-sessions-welcome", opt(booleanOpt())},
        {"logExtensionHostCommunication", opt(booleanOpt())},
        {"skip-release-notes", opt(booleanOpt())},
        {"skip-welcome", opt(booleanOpt())},
        {"disable-telemetry", opt(booleanOpt())},
        {"telemetry-level", opt(stringOpt())},
        {"disable-updates", opt(booleanOpt())},
        {"share-secrets-with-agents-app", opt(booleanOpt())},
        {"transient",
         opt(booleanOpt('t', std::nullopt, {},
                        QStringLiteral("Run with temporary data and extension directories, as if launched for the "
                                       "first time.")))},
        {"use-inmemory-secretstorage", opt(booleanOpt(std::nullopt, std::nullopt, {QStringLiteral("disable-keytar")}))},
        {"password-store", opt(stringOpt())},
        {"disable-workspace-trust", opt(booleanOpt())},
        {"disable-crash-reporter", opt(booleanOpt())},
        {"crash-reporter-directory", opt(stringOpt())},
        {"crash-reporter-id", opt(stringOpt())},
        {"skip-add-to-recently-opened", opt(booleanOpt())},
        {"open-url", opt(booleanOpt())},
        {"file-write", opt(booleanOpt())},
        {"file-chmod", opt(booleanOpt())},
        {"install-builtin-extension", opt(stringArrayOpt())},
        {"force", opt(booleanOpt())},
        {"do-not-sync", opt(booleanOpt())},
        {"do-not-include-pack-dependencies", opt(booleanOpt())},
        {"trace", opt(booleanOpt())},
        {"trace-memory-infra", opt(booleanOpt())},
        {"trace-category-filter", opt(stringOpt())},
        {"trace-options", opt(stringOpt())},
        {"preserve-env", opt(booleanOpt())},
        {"force-user-env", opt(booleanOpt())},
        {"force-disable-user-env", opt(booleanOpt())},
        {"open-devtools", opt(booleanOpt())},
        {"disable-gpu-sandbox", opt(booleanOpt())},
        {"logsPath", opt(stringOpt())},
        {"__enable-file-policy", opt(booleanOpt())},
        {"editSessionId", opt(stringOpt())},
        {"continueOn", opt(stringOpt())},
        {"enable-coi", opt(booleanOpt())},
        {"unresponsive-sample-interval", opt(stringOpt())},
        {"unresponsive-sample-period", opt(stringOpt())},
        {"enable-rdp-display-tracking", opt(booleanOpt())},
        {"disable-layout-restore", opt(booleanOpt())},
        {"disable-experiments", opt(booleanOpt())},

        // chromium flags (argv.ts:228-257)
        {"no-proxy-server", opt(booleanOpt())},
        {"no-sandbox", opt(booleanOpt(std::nullopt, QStringLiteral("sandbox")))},
        {"proxy-server", opt(stringOpt())},
        {"proxy-bypass-list", opt(stringOpt())},
        {"proxy-pac-url", opt(stringOpt())},
        {"js-flags", opt(stringOpt())},
        {"inspect", opt(stringOpt(std::nullopt, std::nullopt, {}, std::nullopt, true))},
        {"inspect-brk", opt(stringOpt(std::nullopt, std::nullopt, {}, std::nullopt, true))},
        {"nolazy", opt(booleanOpt())},
        {"force-device-scale-factor", opt(stringOpt())},
        {"force-renderer-accessibility", opt(booleanOpt())},
        {"ignore-certificate-errors", opt(booleanOpt())},
        {"allow-insecure-localhost", opt(booleanOpt())},
        {"log-net-log", opt(stringOpt())},
        {"vmodule", opt(stringOpt())},
        {"_urls", opt(stringArrayOpt())},
        {"disable-dev-shm-usage", opt(booleanOpt())},
        {"profile-temp", opt(booleanOpt())},
        {"ozone-platform", opt(stringOpt())},
        {"enable-tracing", opt(stringOpt())},
        {"trace-startup-format", opt(stringOpt())},
        {"trace-startup-file", opt(stringOpt())},
        {"trace-startup-duration", opt(stringOpt())},
        {"xdg-portal-required-version", opt(stringOpt())},

        // main arguments (argv.ts:259)
        {"_", opt(stringArrayOpt())},
    };
    return table;
}

ErrorReporter &ignoringReporter()
{
    static ErrorReporter reporter;
    return reporter;
}

// ---------------------------------------------------------------------------
// parseArgs 六阶段（argv.ts:278-422）——解析内核委托 QCommandLineParser（Qt 承载），
// 基准特有的 deprecates / ErrorReporter / 子命令语义由下面的适配层补齐。
// ---------------------------------------------------------------------------

namespace {

// 解析中间结果：flag 名（基准拼写）→ 值。string[] 用 QStringList，boolean 用 bool，string 用 QString。
struct ParsedValues
{
    QHash<QString, QVariant> values;
    QStringList positionals;
};

// 判断 flag 是否声明为 boolean（对位 argv.ts 的 booleanOptions 集合）
bool isBooleanOption(const OptionDescriptions &desc, const QString &name)
{
    for (const auto &[key, entry] : desc)
    {
        const Option *o = asOption(entry);
        if (o && key == name)
            return o->type == QStringLiteral("boolean");
    }
    return false;
}

// 查 Option（含 alias 归一后的规范名）
const Option *findOption(const OptionDescriptions &desc, const QString &name)
{
    for (const auto &[key, entry] : desc)
    {
        const Option *o = asOption(entry);
        if (!o)
            continue;
        if (key == name)
            return o;
        if (o->alias && *o->alias == name)
            return o;
    }
    return nullptr;
}

// 把某个 flag 的规范名找出（alias → 主键）
std::optional<QString> canonicalName(const OptionDescriptions &desc, const QString &name)
{
    for (const auto &[key, entry] : desc)
    {
        const Option *o = asOption(entry);
        if (!o)
            continue;
        if (key == name)
            return key;
        if (o->alias && *o->alias == name)
            return key;
    }
    return std::nullopt;
}

// 阶段2：构建 deprecates 映射（旧名 → 新名），对位 argv.ts:300-307
QHash<QString, QString> buildDeprecates(const OptionDescriptions &desc)
{
    QHash<QString, QString> m;
    for (const auto &[key, entry] : desc)
    {
        const Option *o = asOption(entry);
        if (!o)
            continue;
        for (const QString &old : o->deprecates)
            m.insert(old, key);
    }
    return m;
}

// 阶段1：探测首个 subcommand（对位 argv.ts:279-280, 314-327）
std::optional<QString> detectSubcommand(const QStringList &args, const OptionDescriptions &desc)
{
    for (int i = 0; i < args.size(); ++i)
    {
        const QString &a = args.at(i);
        if (a.isEmpty() || a.startsWith(QLatin1Char('-')))
            continue;
        // 前一个 token 若是带值 string 选项，则 a 是它的值，不是命令
        if (i > 0)
        {
            const QString &prev = args.at(i - 1);
            if (prev.startsWith(QLatin1Char('-')) && !prev.contains(QLatin1Char('=')))
            {
                const QString prevName = prev.startsWith(QStringLiteral("--")) ? prev.mid(2) : prev.mid(1);
                const Option *po = findOption(desc, prevName);
                if (po && po->type != QStringLiteral("boolean"))
                    continue;
            }
        }
        for (const auto &[key, entry] : desc)
        {
            if (isSubcommandEntry(entry) && key == a)
                return key;
        }
    }
    return std::nullopt;
}

// 用 QCommandLineParser 解析一次（Qt 承载），产出ParsedValues。
// 对位 argv.ts:330-415 的 minimist 解析 + 归一 + 校验。
ParsedValues parseWithQt(const QStringList &args, const OptionDescriptions &desc, ErrorReporter &reporter)
{
    ParsedValues result;
    const auto deprecates = buildDeprecates(desc);

    // 阶段3：摘出 --no-KEY（对位 argv.ts:330-345）。Qt 无此语义，手工复原。
    QStringList filtered;
    QStringList noKeys;
    for (const QString &a : args)
    {
        if (a.startsWith(QStringLiteral("--no-")))
        {
            const QString noKey = a.mid(2); // "no-KEY"
            if (isBooleanOption(desc, noKey))
            {
                noKeys.append(noKey);
                continue;
            }
        }
        filtered.append(a);
    }

    // QCommandLineParser：注册 boolean / string / string[]（Qt 承载）
    QCommandLineParser parser;
    parser.setSingleDashWordOptionMode(QCommandLineParser::ParseAsLongOptions);
    QHash<QString, QString> aliasToCanonical;
    for (const auto &[key, entry] : desc)
    {
        const Option *o = asOption(entry);
        if (!o)
            continue;
        QStringList names{key};
        // 基准 argv.ts:235 的 no-sandbox alias 是 sandbox，与独立 sandbox 选项重名；
        // Qt 不接受重复选项名。本仓 no-sandbox 的 --no- 语义由适配层处理，
        // 故这里跳过该 alias 注册（如实登记：alias 元数据仍在 OPTIONS 表里逐字保留）。
        const bool skipAlias = (key == QStringLiteral("no-sandbox"));
        if (o->alias && !skipAlias)
            names.append(*o->alias);
        for (const QString &d : o->deprecates)
        {
            names.append(d);
            aliasToCanonical.insert(d, key);
        }
        if (o->alias && !skipAlias)
            aliasToCanonical.insert(*o->alias, key);

        QCommandLineOption qopt(names);
        if (o->type != QStringLiteral("boolean"))
            qopt.setValueName(o->args.empty() ? key : o->args.front());
        parser.addOption(qopt);
    }

    const bool parsed = parser.parse(filtered);
    if (!parsed)
    {
        // 未知选项：Qt 的 errorText 只给一个；逐字对齐基准是逐个上报，故从原始 args 重新扫
        // 登记在 desc 之外的 --flag，逐个 onUnknownOption。
        for (const QString &a : filtered)
        {
            if (!a.startsWith(QLatin1Char('-')))
                continue;
            QString name = a.split(QLatin1Char('=')).first();
            if (name.startsWith(QStringLiteral("--")))
                name = name.mid(2);
            else if (name.startsWith(QLatin1Char('-')))
                name = name.mid(1);
            if (!canonicalName(desc, name) && !deprecates.contains(name))
                reporter.onUnknownOption(name);
        }
    }

    // 回填已声明选项（阶段5：归一/校验）
    for (const auto &[key, entry] : desc)
    {
        const Option *o = asOption(entry);
        if (!o)
            continue;
        const bool isSet = parser.isSet(key);
        if (!isSet)
        {
            // 检查别名/废弃名是否被设置（QCommandLineParser isSet 对别名任一都返回 true，
            // 但值要用 value(key)；这里统一走 key 即可，废弃名迁移交 reporter 上报）
            for (const QString &d : o->deprecates)
            {
                if (parser.isSet(d))
                    reporter.onDeprecatedOption(
                        d, o->deprecationMessage.value_or(QStringLiteral("Use %1 instead.").arg(key)));
            }
            continue;
        }
        if (o->type == QStringLiteral("boolean"))
        {
            result.values.insert(key, QVariant(true));
        }
        else if (o->type == QStringLiteral("string"))
        {
            const QString v = parser.value(key);
            if (v.isEmpty() && !o->allowEmptyValue)
                reporter.onEmptyValue(key);
            else
                result.values.insert(key, QVariant(v));
        }
        else // string[]
        {
            QStringList vals = parser.values(key);
            if (!o->allowEmptyValue)
            {
                QStringList sanitized;
                for (const QString &v : vals)
                    if (!v.isEmpty())
                        sanitized.append(v);
                if (sanitized.size() != vals.size())
                    reporter.onEmptyValue(key);
                vals = sanitized;
            }
            if (!vals.isEmpty())
                result.values.insert(key, QVariant(vals));
        }
    }

    // 阶段3 复原：--no-KEY → true（对位 argv.ts:350-353）
    for (const QString &noKey : noKeys)
        result.values.insert(noKey, QVariant(true));

    // 位置参数（对位 argv.ts:359）
    result.positionals = parser.positionalArguments();
    return result;
}

// 把中间结果回填到 NativeParsedArgs（字段名映射见 argv.h 的注释）
void fillNativeParsedArgs(const ParsedValues &pv, NativeParsedArgs &out)
{
    auto has = [&](const char *flag) { return pv.values.contains(QString::fromLatin1(flag)); };
    auto b = [&](const char *flag) -> std::optional<bool> {
        return has(flag) ? std::optional<bool>(pv.values.value(QString::fromLatin1(flag)).toBool()) : std::nullopt;
    };
    auto s = [&](const char *flag) -> std::optional<QString> {
        return has(flag) ? std::optional<QString>(pv.values.value(QString::fromLatin1(flag)).toString()) : std::nullopt;
    };
    auto sa = [&](const char *flag) -> QStringList {
        return has(flag) ? pv.values.value(QString::fromLatin1(flag)).toStringList() : QStringList{};
    };

    // arguments (argv.ts:39-184)；子命令字段的 flag 用点分前缀（如 chat.mode）。
    out._ = pv.positionals;
    out.folder_uri = sa("folder-uri");
    out.file_uri = sa("file-uri");
    out._urls = sa("_urls");
    out.help = b("help");
    out.version = b("version");
    out.telemetry = b("telemetry");
    out.status = b("status");
    out.wait = b("wait");
    out.waitMarkerFilePath = s("waitMarkerFilePath");
    out.diff = b("diff");
    out.merge = b("merge");
    out.add = b("add");
    out.remove = b("remove");
    out.goto_ = b("goto");
    out.new_window = b("new-window");
    out.reuse_window = b("reuse-window");
    out.agents = b("agents");
    out.session_title_base64 = s("session-title-base64");
    out.locale = s("locale");
    out.user_data_dir = s("user-data-dir");
    out.profile = s("profile");
    out.prof_startup = b("prof-startup");
    out.prof_startup_prefix = s("prof-startup-prefix");
    out.prof_append_timers = s("prof-append-timers");
    out.prof_duration_markers = sa("prof-duration-markers");
    out.prof_duration_markers_file = s("prof-duration-markers-file");
    out.prof_v8_extensions = b("prof-v8-extensions");
    out.no_cached_data = b("no-cached-data");
    out.verbose = b("verbose");
    out.trace = b("trace");
    out.trace_memory_infra = b("trace-memory-infra");
    out.trace_category_filter = s("trace-category-filter");
    out.trace_options = s("trace-options");
    out.open_devtools = b("open-devtools");
    out.log = sa("log");
    out.logExtensionHostCommunication = b("logExtensionHostCommunication");
    out.extensions_dir = s("extensions-dir");
    out.extensions_download_dir = s("extensions-download-dir");
    out.builtin_extensions_dir = s("builtin-extensions-dir");
    out.shared_data_dir = s("shared-data-dir");
    out.agent_plugins_dir = s("agent-plugins-dir");
    out.agents_user_data_dir = s("agents-user-data-dir");
    out.agents_extensions_dir = s("agents-extensions-dir");
    out.extensionDevelopmentPath = sa("extensionDevelopmentPath");
    out.extensionTestsPath = s("extensionTestsPath");
    out.hidden_window = b("hidden-window");
    out.extensionDevelopmentKind = sa("extensionDevelopmentKind");
    out.extensionEnvironment = s("extensionEnvironment");
    out.inspect_extensions = s("inspect-extensions");
    out.inspect_brk_extensions = s("inspect-brk-extensions");
    out.debugId = s("debugId");
    out.debugRenderer = b("debugRenderer");
    out.inspect_ptyhost = s("inspect-ptyhost");
    out.inspect_brk_ptyhost = s("inspect-brk-ptyhost");
    out.inspect_agenthost = s("inspect-agenthost");
    out.inspect_brk_agenthost = s("inspect-brk-agenthost");
    out.inspect_sharedprocess = s("inspect-sharedprocess");
    out.inspect_brk_sharedprocess = s("inspect-brk-sharedprocess");
    out.disable_extensions = b("disable-extensions");
    out.disable_extension = sa("disable-extension");
    out.list_extensions = b("list-extensions");
    out.show_versions = b("show-versions");
    out.category = s("category");
    out.install_extension = sa("install-extension");
    out.pre_release = b("pre-release");
    out.install_builtin_extension = sa("install-builtin-extension");
    out.uninstall_extension = sa("uninstall-extension");
    out.update_extensions = b("update-extensions");
    out.do_not_include_pack_dependencies = b("do-not-include-pack-dependencies");
    out.locate_extension = sa("locate-extension");
    out.enable_proposed_api = sa("enable-proposed-api");
    out.open_url = b("open-url");
    out.skip_release_notes = b("skip-release-notes");
    out.skip_welcome = b("skip-welcome");
    out.disable_telemetry = b("disable-telemetry");
    out.telemetry_level = s("telemetry-level");
    out.export_default_configuration = s("export-default-configuration");
    out.export_policy_data = s("export-policy-data");
    out.export_default_keybindings = s("export-default-keybindings");
    out.install_source = s("install-source");
    out.add_mcp = sa("add-mcp");
    out.disable_updates = b("disable-updates");
    out.share_secrets_with_agents_app = b("share-secrets-with-agents-app");
    out.transient = b("transient");
    out.use_inmemory_secretstorage = b("use-inmemory-secretstorage");
    out.password_store = s("password-store");
    out.disable_workspace_trust = b("disable-workspace-trust");
    out.disable_crash_reporter = b("disable-crash-reporter");
    out.crash_reporter_directory = s("crash-reporter-directory");
    out.crash_reporter_id = s("crash-reporter-id");
    out.skip_add_to_recently_opened = b("skip-add-to-recently-opened");
    out.file_write = b("file-write");
    out.file_chmod = b("file-chmod");
    out.enable_smoke_test_driver = b("enable-smoke-test-driver");
    out.skip_sessions_welcome = b("skip-sessions-welcome");
    out.remote = s("remote");
    out.force = b("force");
    out.do_not_sync = b("do-not-sync");
    out.preserve_env = b("preserve-env");
    out.force_user_env = b("force-user-env");
    out.force_disable_user_env = b("force-disable-user-env");
    if (const QString sv = s("sync").value_or(QString()); sv == QStringLiteral("on"))
        out.sync = SyncMode::On;
    else if (sv == QStringLiteral("off"))
        out.sync = SyncMode::Off;
    out.logsPath = s("logsPath");
    out.__enable_file_policy = b("__enable-file-policy");
    out.editSessionId = s("editSessionId");
    out.continueOn = s("continueOn");
    out.locate_shell_integration_path = s("locate-shell-integration-path");
    out.profile_temp = b("profile-temp");
    out.disable_chromium_sandbox = b("disable-chromium-sandbox");
    out.sandbox = b("sandbox");
    out.enable_coi = b("enable-coi");
    out.unresponsive_sample_interval = s("unresponsive-sample-interval");
    out.unresponsive_sample_period = s("unresponsive-sample-period");
    out.enable_rdp_display_tracking = b("enable-rdp-display-tracking");
    out.disable_layout_restore = b("disable-layout-restore");
    out.disable_experiments = b("disable-experiments");

    // chromium args (argv.ts:158-183) —— 字段逐字回填，执行层在 cli 分发里如实标注无载体
    out.no_proxy_server = b("no-proxy-server");
    out.no_sandbox = b("no-sandbox");
    out.proxy_server = s("proxy-server");
    out.proxy_bypass_list = s("proxy-bypass-list");
    out.proxy_pac_url = s("proxy-pac-url");
    out.inspect = s("inspect");
    out.inspect_brk = s("inspect-brk");
    out.js_flags = s("js-flags");
    out.disable_lcd_text = b("disable-lcd-text");
    out.disable_gpu = b("disable-gpu");
    out.disable_gpu_sandbox = b("disable-gpu-sandbox");
    out.nolazy = b("nolazy");
    out.force_device_scale_factor = s("force-device-scale-factor");
    out.force_renderer_accessibility = b("force-renderer-accessibility");
    out.ignore_certificate_errors = b("ignore-certificate-errors");
    out.allow_insecure_localhost = b("allow-insecure-localhost");
    out.log_net_log = s("log-net-log");
    out.vmodule = s("vmodule");
    out.disable_dev_shm_usage = b("disable-dev-shm-usage");
    out.ozone_platform = s("ozone-platform");
    out.enable_tracing = s("enable-tracing");
    out.trace_startup_format = s("trace-startup-format");
    out.trace_startup_file = s("trace-startup-file");
    out.trace_startup_duration = s("trace-startup-duration");
    out.xdg_portal_required_version = s("xdg-portal-required-version");
}

} // namespace

// 对位 argv.ts:313-326 的子命令递归：把全局选项 + 命中子命令的专属选项合成一张表，
// 从参数里去掉子命令 token 后递归解析，结果挂到 NativeParsedArgs 的对应子命令字段。
static void fillSubCliOptions(const ParsedValues &pv, INativeCliOptions &out)
{
    auto has = [&](const char *flag) { return pv.values.contains(QString::fromLatin1(flag)); };
    if (has("cli-data-dir"))
        out.cli_data_dir = pv.values.value(QStringLiteral("cli-data-dir")).toString();
    if (has("disable-telemetry"))
        out.disable_telemetry = pv.values.value(QStringLiteral("disable-telemetry")).toBool();
    if (has("telemetry-level"))
        out.telemetry_level = pv.values.value(QStringLiteral("telemetry-level")).toString();
}

static void fillChatArgs(const ParsedValues &pv, NativeParsedArgs::ChatArgs &out)
{
    auto has = [&](const char *flag) { return pv.values.contains(QString::fromLatin1(flag)); };
    out._ = pv.positionals;
    if (has("add-file"))
        out.add_file = pv.values.value(QStringLiteral("add-file")).toStringList();
    if (has("mode"))
        out.mode = pv.values.value(QStringLiteral("mode")).toString();
    if (has("maximize"))
        out.maximize = pv.values.value(QStringLiteral("maximize")).toBool();
    if (has("reuse-window"))
        out.reuse_window = pv.values.value(QStringLiteral("reuse-window")).toBool();
    if (has("new-window"))
        out.new_window = pv.values.value(QStringLiteral("new-window")).toBool();
    if (has("profile"))
        out.profile = pv.values.value(QStringLiteral("profile")).toString();
    if (has("help"))
        out.help = pv.values.value(QStringLiteral("help")).toBool();
}

NativeParsedArgs parseArgs(const QStringList &args, const OptionDescriptions &descriptions,
                           ErrorReporter &errorReporter)
{
    // 对位基准 argv.ts:279-280 / 313-327：探测首个非选项子命令，命中则递归解析其专属选项。
    const std::optional<QString> sub = detectSubcommand(args, descriptions);
    if (sub.has_value())
    {
        // 构造合并选项表 = global 选项 + 命中子命令的 options（argv.ts:314-320）。
        OptionDescriptions merged;
        const Subcommand *cmd = nullptr;
        for (const auto &[key, entry] : descriptions)
        {
            if (key != *sub)
                continue;
            cmd = asSubcommand(entry);
            break;
        }
        if (cmd)
        {
            for (const auto &[key, entry] : descriptions)
                if (const Option *o = asOption(entry))
                    if (o->global)
                        merged.emplace_back(key, *o);
            for (const auto &[key, option] : cmd->options)
                merged.emplace_back(key, option);

            // 过滤子命令 token（argv.ts:321），取子 reporter（argv.ts:322）。
            QStringList newArgs;
            for (const QString &a : args)
                if (a != *sub)
                    newArgs.append(a);
            ErrorReporter fallback = ignoringReporter();
            ErrorReporter &subReporter =
                errorReporter.getSubcommandReporter ? *errorReporter.getSubcommandReporter(*sub) : fallback;

            // 递归解析（argv.ts:323）：用合并表而非原表，故不会再命中子命令。
            const ParsedValues childPv = parseWithQt(newArgs, merged, subReporter);
            NativeParsedArgs result;
            if (*sub == QStringLiteral("chat"))
            {
                NativeParsedArgs::ChatArgs chat;
                fillChatArgs(childPv, chat);
                result.chat = chat;
            }
            else
            {
                INativeCliOptions cli;
                fillSubCliOptions(childPv, cli);
                if (*sub == QStringLiteral("serve-web"))
                    result.serve_web = cli;
                else if (*sub == QStringLiteral("agent"))
                    result.agent = cli;
                else if (*sub == QStringLiteral("tunnel"))
                    result.tunnel = cli;
            }
            // 基准返回 { [subcommand]: subOptions, _: [] }：顶层 _ 恒空。
            result._.clear();
            return result;
        }
    }

    // 无子命令：原有铺平解析路径。
    const ParsedValues pv = parseWithQt(args, descriptions, errorReporter);
    NativeParsedArgs result;
    fillNativeParsedArgs(pv, result);
    return result;
}

NativeParsedArgs parseCLIProcessArgv(const QStringList &args) { return parseArgs(args, options()); }

// 对位 argv.ts:424-437 formatUsage
QString formatUsage(const QString &optionId, const Option &option)
{
    QString args;
    if (!option.args.empty())
    {
        QStringList placeholders;
        for (const QString &a : option.args)
            placeholders.append(QStringLiteral("<%1>").arg(a));
        args = QStringLiteral(" %1").arg(placeholders.join(QLatin1Char(' ')));
    }
    if (option.alias)
        return QStringLiteral("-%1 --%2%3").arg(*option.alias, optionId, args);
    return QStringLiteral("--%1%2").arg(optionId, args);
}

// 对位 argv.ts:440-448 formatOptions
QStringList formatOptions(const std::vector<std::pair<QString, Option>> &opts, int columns)
{
    std::vector<std::pair<QString, QString>> usageTexts;
    for (const auto &[optionId, o] : opts)
        usageTexts.emplace_back(formatUsage(optionId, o), o.description.value_or(QString()));
    return formatUsageTexts(usageTexts, columns);
}

// 对位 argv.ts:471-473 indent
QString indent(int count) { return QString(count, QLatin1Char(' ')); }

// 对位 argv.ts:475-487 wrapText
QStringList wrapText(const QString &text, int columns)
{
    QStringList lines;
    QString rest = text;
    while (!rest.isEmpty())
    {
        int index = 0;
        if (rest.length() < columns)
            index = static_cast<int>(rest.length());
        else
            index = static_cast<int>(rest.lastIndexOf(QLatin1Char(' '), columns));
        if (index == 0)
            index = columns;
        lines.append(rest.left(index).trimmed());
        rest = rest.mid(index).trimmed();
    }
    return lines;
}

// 对位 argv.ts:450-469 formatUsageTexts
QStringList formatUsageTexts(const std::vector<std::pair<QString, QString>> &usageTexts, int columns)
{
    int maxLength = 12;
    for (const auto &ut : usageTexts)
        maxLength = std::max(maxLength, static_cast<int>(ut.first.length()));
    const int argLength = maxLength + 2 + 1; // left padding + right padding
    if (columns - argLength < 25)
    {
        QStringList result;
        for (const auto &ut : usageTexts)
        {
            result.append(QStringLiteral("  %1").arg(ut.first));
            result.append(QStringLiteral("      %1").arg(ut.second));
        }
        return result;
    }
    const int descriptionColumns = columns - argLength - 1;
    QStringList result;
    for (const auto &ut : usageTexts)
    {
        const QStringList wrapped = wrapText(ut.second, descriptionColumns);
        const QString keyPadding = indent(argLength - static_cast<int>(ut.first.length()) - 2);
        result.append(QStringLiteral("  %1%2%3").arg(ut.first, keyPadding, wrapped.value(0)));
        for (int i = 1; i < wrapped.size(); ++i)
            result.append(indent(argLength) + wrapped.at(i));
    }
    return result;
}

// 对位 argv.ts:540-557 buildStdinMessage
QString buildStdinMessage(const QString &executableName, bool isChat)
{
    // 基准按 Windows/非 Windows 给不同示例；本仓产物跨平台，取非 Windows 形态，
    // 并在 help 中以 --help 文案标注（如实登记的平台差异）。
    const QString example = isChat ? QStringLiteral("ps aux | grep code | %1 chat <prompt> -").arg(executableName)
                                   : QStringLiteral("ps aux | grep code | %1 -").arg(executableName);
    return QStringLiteral("To read from stdin, append '-' (e.g. '%1')").arg(example);
}

// 对位 argv.ts:559-561 buildVersionMessage
QString buildVersionMessage(const std::optional<QString> &version, const std::optional<QString> &commit,
                            const QString &arch)
{
    return QStringLiteral("%1\n%2\n%3")
        .arg(version.value_or(QStringLiteral("Unknown version")), commit.value_or(QStringLiteral("Unknown commit")),
             arch);
}

// 对位 argv.ts:489-538 buildHelpMessage
QString buildHelpMessage(const QString &productName, const QString &executableName, const QString &version,
                         const OptionDescriptions &descriptions, const std::optional<HelpCapabilities> &capabilities)
{
    // 列宽：基准取 process.stdout.columns || 80；Qt 侧非 TTY 回退 80。
    int columns = 80;
#ifdef Q_OS_UNIX
    if (isatty(1))
    {
        // 终端宽度探测失败保持 80；不引入 ncurses 依赖。
        const QByteArray cols = qgetenv("COLUMNS");
        if (!cols.isEmpty())
        {
            bool ok = false;
            const int c = cols.toInt(&ok);
            if (ok && c > 0)
                columns = c;
        }
    }
#endif
    const bool noPipe = capabilities && capabilities->noPipe;
    const bool noInputFiles = capabilities && capabilities->noInputFiles;
    const bool isChat = capabilities && capabilities->isChat;

    QStringList help;
    help.append(QStringLiteral("%1 %2").arg(productName, version));
    help.append(QString());
    const QString inputFiles = noInputFiles ? QString()
                               : isChat     ? QStringLiteral(" [prompt]")
                                            : QStringLiteral(" [paths]...");
    const QString subcommand = isChat ? QStringLiteral(" chat") : QString();
    help.append(QStringLiteral("Usage: %1%2 [options]%3").arg(executableName, subcommand, inputFiles));
    help.append(QString());
    if (!noPipe)
    {
        help.append(buildStdinMessage(executableName, isChat));
        help.append(QString());
    }

    // 按四类分组（argv.ts:502-518）
    struct Category
    {
        char key;
        const char *title;
        std::vector<std::pair<QString, Option>> entries;
    };
    std::vector<Category> categories = {
        {'o', helpCategories.o, {}},
        {'e', helpCategories.e, {}},
        {'t', helpCategories.t, {}},
        {'m', helpCategories.m, {}},
    };
    std::vector<std::pair<QString, QString>> subcommands;
    for (const auto &[key, entry] : descriptions)
    {
        if (const Subcommand *subcommand = asSubcommand(entry))
        {
            if (subcommand->description)
                subcommands.emplace_back(key, *subcommand->description);
            continue;
        }
        const Option *option = asOption(entry);
        if (!option || !option->description || !option->cat.has_value())
            continue;
        const char catKey = *option->cat;
        for (auto &cat : categories)
        {
            if (cat.key == catKey)
            {
                cat.entries.emplace_back(key, *option);
                break;
            }
        }
    }
    for (const auto &cat : categories)
    {
        if (cat.entries.empty())
            continue;
        help.append(QString::fromLatin1(cat.title));
        help.append(formatOptions(cat.entries, columns));
        help.append(QString());
    }
    if (!subcommands.empty())
    {
        help.append(QStringLiteral("Subcommands"));
        help.append(formatUsageTexts(subcommands, columns));
        help.append(QString());
    }
    return help.join(QLatin1Char('\n'));
}

} // namespace nextpilot::plotscope::environment::argv
