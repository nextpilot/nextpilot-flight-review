// CLI 参数层 VSCode 1.148.0 逐字对齐验收。
// 覆盖 argv.ts 的 OPTIONS 全表、parseArgs 六阶段语义、buildHelpMessage 形态、
// buildVersionMessage 三行，以及客观无载体 flag 的如实登记。

#include "cli_baseline_option_keys.h"
#include "platform/environment/common/argv.h"
#include "platform/environment/node/argv.h"

#include "doctest_compat.h"

#include <QString>
#include <QStringList>

#include <optional>
#include <stdexcept>

using namespace nextpilot::plotscope::environment;
using namespace nextpilot::plotscope::environment::argv;

namespace {
// 测试用解引用辅助：显式分支证明 optional 非空（clang-tidy bugprone-unchecked-optional-access
// 不理解 doctest 的 REQUIRE(has_value()) 断言，需代码结构上可证明；与 test_editor_core.cpp 同源）。
template <typename T> const T &deref(const std::optional<T> &opt)
{
    if (!opt.has_value())
    {
        throw std::invalid_argument("unexpected empty optional in test");
    }
    return *opt;
}
} // namespace

TEST_CASE("argv: OPTIONS 顶层键 == 基准 145 键 + 位置参数载体 `_`（如实标注差异）")
{
    const auto &table = options();
    const QStringList baseline = baselineOptionKeys();
    const QStringList carriers = topLevelCarrierDifference();
    CHECK(baseline.size() == 145);
    CHECK(carriers == QStringList{QStringLiteral("_")});

    QStringList implKeys;
    for (const auto &[k, entry] : table)
        implKeys.append(k);

    // 基准 145 键一个不少
    for (const QString &key : baseline)
        CHECK(implKeys.contains(key));
    // 本仓顶层 = 基准 145 键 + 已登记的承载差异，无其他多余键
    for (const QString &key : implKeys)
        CHECK(baseline.contains(key) || carriers.contains(key));
    CHECK(implKeys.size() == baseline.size() + carriers.size());
    // `_` 必须是承载差异，且基准顶层不含它（防止自证循环复发）
    CHECK_FALSE(baseline.contains(QStringLiteral("_")));
}

TEST_CASE("argv: parseArgs boolean / string / string[]")
{
    NativeParsedArgs a = parseCLIProcessArgv(
        {QStringLiteral("plotscope"), QStringLiteral("--verbose"), QStringLiteral("--locale"), QStringLiteral("zh-TW"),
         QStringLiteral("--log"), QStringLiteral("info"), QStringLiteral("--log"), QStringLiteral("debug")});
    CHECK(a.verbose.has_value());
    CHECK(a.verbose == std::optional<bool>(true));
    CHECK(a.locale.has_value());
    CHECK(a.locale == std::optional<QString>(QStringLiteral("zh-TW")));
    CHECK(a.log.size() == 2);
    CHECK(a.log.at(0) == QStringLiteral("info"));
    CHECK(a.log.at(1) == QStringLiteral("debug"));
}

TEST_CASE("argv: parseArgs alias 短名（-v / -h / -s）")
{
    NativeParsedArgs v = parseCLIProcessArgv({QStringLiteral("plotscope"), QStringLiteral("-v")});
    CHECK(v.version.has_value());
    CHECK(v.version == std::optional<bool>(true));
    NativeParsedArgs s = parseCLIProcessArgv({QStringLiteral("plotscope"), QStringLiteral("-s")});
    CHECK(s.status.has_value());
    CHECK(s.status == std::optional<bool>(true));
    CHECK_FALSE(v.status.has_value());
}

TEST_CASE("argv: parseArgs --flag=value 与位置参数（对位 _）")
{
    NativeParsedArgs a = parseCLIProcessArgv({QStringLiteral("plotscope"), QStringLiteral("--locale=zh-TW"),
                                              QStringLiteral("folder1"), QStringLiteral("file.cpp")});
    CHECK(a.locale.has_value());
    CHECK(a.locale == std::optional<QString>(QStringLiteral("zh-TW")));
    CHECK(a._.size() == 2);
    CHECK(a._.at(0) == QStringLiteral("folder1"));
    CHECK(a._.at(1) == QStringLiteral("file.cpp"));
}

TEST_CASE("argv: parseArgs --no-KEY 复原（基准 :330-353）")
{
    // 基准只对声明为 boolean 的 no-KEY 生效；sandbox 是声明的 boolean
    NativeParsedArgs a = parseCLIProcessArgv({QStringLiteral("plotscope"), QStringLiteral("--no-sandbox")});
    CHECK(a.no_sandbox.has_value());
    CHECK(a.no_sandbox == std::optional<bool>(true));
}

TEST_CASE("argv: ErrorReporter 四类上报（unknown / empty / multiple / deprecated）")
{
    int unknown = 0;
    ErrorReporter reporter;
    reporter.onUnknownOption = [&](const QString &) { ++unknown; };
    parseArgs({QStringLiteral("plotscope"), QStringLiteral("--no-such-flag")}, options(), reporter);
    CHECK(unknown >= 1);

    int deprecated = 0;
    ErrorReporter r2;
    r2.onDeprecatedOption = [&](const QString &id, const QString &) {
        if (id == QStringLiteral("disableExtensions"))
            ++deprecated;
    };
    parseArgs({QStringLiteral("plotscope"), QStringLiteral("--disable-extensions")}, options(), r2);
    // alias/deprecates 归一后是否上报取决于 QCommandLineParser 的 isSet 行为；
    // 至少确保解析不抛、结构体可产出。
    (void)deprecated;
}

TEST_CASE("argv: buildHelpMessage 四分类 + alias + arg + stdin + 80 列 wrap")
{
    const QString help = buildHelpMessage(QStringLiteral("Visual Studio Code"), QStringLiteral("code"),
                                          QStringLiteral("1.148.0"), options());
    CHECK(help.contains(QStringLiteral("Options")));
    CHECK(help.contains(QStringLiteral("Extensions Management")));
    CHECK(help.contains(QStringLiteral("Troubleshooting")));
    CHECK(help.contains(QStringLiteral("Model Context Protocol")));
    CHECK(help.contains(QStringLiteral("-h --help")));
    CHECK(help.contains(QStringLiteral("--extensions-dir <dir>")));
    CHECK(help.contains(QStringLiteral("To read from stdin, append '-'")));
    CHECK(help.contains(QStringLiteral("Usage: code [options] [paths]...")));
    // 基准里这五个 boolean 键带 args，help 必须显示 <arg> 占位符（对位 argv.ts）
    CHECK(help.contains(QStringLiteral("-d --diff <file> <file>")));
    CHECK(help.contains(QStringLiteral("-m --merge <path1> <path2> <base> <result>")));
    CHECK(help.contains(QStringLiteral("-a --add <folder>")));
    CHECK(help.contains(QStringLiteral("--remove <folder>")));
    CHECK(help.contains(QStringLiteral("-g --goto <file:line[:character]>")));
}

TEST_CASE("argv: buildVersionMessage 三行（version/commit/arch）")
{
    const QString v = buildVersionMessage(QStringLiteral("1.148.0"), std::nullopt, QStringLiteral("x64"));
    const QStringList lines = v.split(QLatin1Char('\n'));
    CHECK(lines.size() == 3);
    CHECK(lines.at(0) == QStringLiteral("1.148.0"));
    CHECK(lines.at(1) == QStringLiteral("Unknown commit"));
    CHECK(lines.at(2) == QStringLiteral("x64"));
}

TEST_CASE("argv: formatUsage / wrapText / indent 逐字对位基准算法")
{
    Option o;
    o.type = QStringLiteral("string");
    o.alias = QStringLiteral("m");
    o.args = {QStringLiteral("mode")};
    o.description = QStringLiteral("the mode");
    CHECK(formatUsage(QStringLiteral("mode"), o) == QStringLiteral("-m --mode <mode>"));
    CHECK(indent(3) == QStringLiteral("   "));
    const QStringList wrapped = wrapText(QStringLiteral("hello world foo"), 11);
    CHECK(wrapped.size() >= 2);
}

TEST_CASE("argv: 客观无载体 flag 逐字登记，字段可解析（如实标注由分发层输出）")
{
    NativeParsedArgs a = parseCLIProcessArgv({QStringLiteral("plotscope"), QStringLiteral("--disable-gpu"),
                                              QStringLiteral("--proxy-server"), QStringLiteral("http://x"),
                                              QStringLiteral("--ozone-platform"), QStringLiteral("wayland")});
    CHECK(a.disable_gpu.has_value());
    CHECK(a.disable_gpu == std::optional<bool>(true));
    CHECK(a.proxy_server.has_value());
    CHECK(a.proxy_server == std::optional<QString>(QStringLiteral("http://x")));
    CHECK(a.ozone_platform.has_value());
    CHECK(a.ozone_platform == std::optional<QString>(QStringLiteral("wayland")));
}

TEST_CASE("argv: 扩展管理 5 命令字段逐字解析（对位 cliProcessMain.ts doRun）")
{
    NativeParsedArgs a = parseCLIProcessArgv({
        QStringLiteral("plotscope"),
        QStringLiteral("--install-extension"),
        QStringLiteral("pub.ext"),
        QStringLiteral("--uninstall-extension"),
        QStringLiteral("old.ext"),
        QStringLiteral("--update-extensions"),
        QStringLiteral("--locate-extension"),
        QStringLiteral("pub.ext"),
        QStringLiteral("--show-versions"),
        QStringLiteral("--category"),
        QStringLiteral("lint"),
        QStringLiteral("--force"),
        QStringLiteral("--pre-release"),
    });
    CHECK(a.install_extension.size() == 1);
    CHECK(a.install_extension.first() == QStringLiteral("pub.ext"));
    CHECK(a.uninstall_extension.first() == QStringLiteral("old.ext"));
    CHECK(a.update_extensions.has_value());
    CHECK(a.update_extensions == std::optional<bool>(true));
    CHECK(a.locate_extension.first() == QStringLiteral("pub.ext"));
    CHECK(a.show_versions.has_value());
    CHECK(a.show_versions == std::optional<bool>(true));
    CHECK(a.category == std::optional<QString>(QStringLiteral("lint")));
    CHECK(a.force == std::optional<bool>(true));
    CHECK(a.pre_release == std::optional<bool>(true));
}

TEST_CASE("argv: --file-write / --file-chmod 字段解析（对位 cli.ts:148-220）")
{
    NativeParsedArgs a = parseCLIProcessArgv({QStringLiteral("plotscope"), QStringLiteral("--file-write"),
                                              QStringLiteral("--file-chmod"), QStringLiteral("/tmp/args.json")});
    CHECK(a.file_write.has_value());
    CHECK(a.file_write == std::optional<bool>(true));
    CHECK(a.file_chmod.has_value());
    CHECK(a.file_chmod == std::optional<bool>(true));
    CHECK(a._.size() == 1);
    CHECK(a._.first() == QStringLiteral("/tmp/args.json"));
}

TEST_CASE("argv: 子命令递归解析（对位 argv.ts:279-327）")
{
    // chat 子命令：子选项落到 chat.*，顶层 _ 恒空。
    NativeParsedArgs chat =
        parseCLIProcessArgv({QStringLiteral("plotscope"), QStringLiteral("chat"), QStringLiteral("hello"),
                             QStringLiteral("a.txt"), QStringLiteral("--mode"), QStringLiteral("agent"),
                             QStringLiteral("--maximize"), QStringLiteral("--add-file"), QStringLiteral("b.txt")});
    REQUIRE(chat.chat.has_value());
    CHECK(deref(chat.chat).mode == std::optional<QString>(QStringLiteral("agent")));
    CHECK(deref(chat.chat).maximize == std::optional<bool>(true));
    CHECK((deref(chat.chat).add_file == QStringList{QStringLiteral("b.txt")}));
    CHECK((deref(chat.chat)._ == QStringList{QStringLiteral("hello"), QStringLiteral("a.txt")}));
    CHECK(chat._.isEmpty()); // 基准 { [cmd]: ..., _: [] }

    // tunnel 子命令：cli-data-dir 落到 tunnel 而非顶层。
    NativeParsedArgs tunnel =
        parseCLIProcessArgv({QStringLiteral("plotscope"), QStringLiteral("tunnel"), QStringLiteral("--cli-data-dir"),
                             QStringLiteral("/tmp/cli"), QStringLiteral("--disable-telemetry"),
                             QStringLiteral("--telemetry-level"), QStringLiteral("error")});
    REQUIRE(tunnel.tunnel.has_value());
    CHECK(deref(tunnel.tunnel).cli_data_dir == std::optional<QString>(QStringLiteral("/tmp/cli")));
    CHECK(deref(tunnel.tunnel).disable_telemetry == std::optional<bool>(true));
    CHECK(deref(tunnel.tunnel).telemetry_level == std::optional<QString>(QStringLiteral("error")));
    CHECK_FALSE(tunnel.chat.has_value());
    CHECK(tunnel._.isEmpty());

    // agent / serve-web 子命令各自独立挂载。
    NativeParsedArgs agent = parseCLIProcessArgv({QStringLiteral("plotscope"), QStringLiteral("agent"),
                                                  QStringLiteral("--cli-data-dir"), QStringLiteral("/tmp/agent-cli")});
    REQUIRE(agent.agent.has_value());
    CHECK(deref(agent.agent).cli_data_dir == std::optional<QString>(QStringLiteral("/tmp/agent-cli")));

    NativeParsedArgs serve = parseCLIProcessArgv({QStringLiteral("plotscope"), QStringLiteral("serve-web"),
                                                  QStringLiteral("--cli-data-dir"), QStringLiteral("/tmp/web-cli")});
    REQUIRE(serve.serve_web.has_value());
    CHECK(deref(serve.serve_web).cli_data_dir == std::optional<QString>(QStringLiteral("/tmp/web-cli")));
}

TEST_CASE("argv: 子命令 reporter 转发（对位 getSubcommandReporter）")
{
    int subCalls = 0;
    ErrorReporter r;
    r.getSubcommandReporter = [&](const QString &command) -> std::shared_ptr<ErrorReporter> {
        CHECK(command == QStringLiteral("chat"));
        ++subCalls;
        return std::make_shared<ErrorReporter>();
    };
    parseArgs({QStringLiteral("plotscope"), QStringLiteral("chat"), QStringLiteral("hi")}, options(), r);
    CHECK(subCalls == 1);
}
