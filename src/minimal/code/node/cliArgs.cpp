#include "cliArgs.h"
#include "workbench/common/cliCommands.h"

#include "platform/environment/node/argv.h"

#include <QCoreApplication>
#include <QSysInfo>

namespace nextpilot::plotscope::code::cli {
namespace {

using environment::NativeParsedArgs;

// 把基准 NativeParsedArgs 回填到产品适配层的 CliArgs。
// 基准字段逐字来自 argv::parseCLIProcessArgv；本地扩展字段在下方单独解析。
void fillFromNative(const NativeParsedArgs &native, CliArgs &args)
{
    if (native.help)
        args.help = *native.help;
    if (native.version)
        args.version = *native.version;
    if (native.verbose)
        args.verbose = *native.verbose;
    if (native.list_extensions)
        args.listExtensions = *native.list_extensions;
    if (native.status)
        args.status = *native.status;
    if (native.extensions_dir)
        args.extensionsDir = *native.extensions_dir;

    // 扩展管理命令（对位 cliProcessMain.ts doRun 的判据字段）
    args.installExtension = native.install_extension;
    args.installExtension.append(native.install_builtin_extension);
    args.uninstallExtension = native.uninstall_extension;
    args.locateExtension = native.locate_extension;
    if (native.update_extensions)
        args.updateExtensions = *native.update_extensions;
    if (native.show_versions)
        args.showVersions = *native.show_versions;
    if (native.category)
        args.category = *native.category;
    if (native.force)
        args.force = *native.force;
    if (native.pre_release)
        args.preRelease = *native.pre_release;
    if (!native.add_mcp.isEmpty())
        args.addMcp = true;
    if (native.file_write)
        args.fileWrite = *native.file_write;
    if (native.file_chmod)
        args.fileChmod = *native.file_chmod;
    // 对位基准 argv.ts:184 'enable-smoke-test-driver'：由 argv 库归一回填，
    // 值来自 OPTIONS 表登记（argv.cpp 的 booleanOpt），不再由本地手写解析二次设置。
    if (native.enable_smoke_test_driver)
        args.enableSmokeTestDriver = *native.enable_smoke_test_driver;
    // shouldSpawnCliProcess 判据字段（对位 cli.ts:34,41）
    if (native.install_source)
        args.installSource = *native.install_source;
    if (native.telemetry)
        args.telemetry = *native.telemetry;

    // 位置参数：基准 '_' 既可能是文件夹也可能是文件；产品当前仍按 folder 消费，
    // 文件名由 --goto 分支承载（如实登记：位置参数接收文件是本地扩展，见设计文档 §5.3）。
    for (const QString &pos : native._)
        args.folders.append(pos);
}

// 本地扩展 flag（VSCode 基准无对应物）：--contributions / --smoke / --mcp。
// 这些不进基准 argv 表，避免污染 OPTIONS 键集合比对。
void parseLocalExtensions(const QStringList &arguments, CliArgs &args)
{
    // 索引循环：--shot / --driver-* 的参数是紧跟其后的位置值，需要 i 读出并跳过。
    for (int i = 1; i < arguments.size(); ++i)
    {
        const QString &arg = arguments.at(i);
        if (arg == QStringLiteral("--contributions"))
            args.contributions = true;
        else if (arg == QStringLiteral("--smoke"))
            args.smoke = true;
        else if (arg == QStringLiteral("--shot"))
        {
            // 截图模式的落盘路径必填：无值时提前报错，避免静默不产出图。
            if (i + 1 >= arguments.size() || arguments.at(i + 1).startsWith(QLatin1Char('-')))
            {
                args.error = QStringLiteral("--shot 缺少落盘路径参数");
                return;
            }
            args.shot = arguments.at(++i);
        }
        else if (arg == QStringLiteral("--shot-command"))
        {
            if (i + 1 >= arguments.size() || arguments.at(i + 1).startsWith(QLatin1Char('-')))
            {
                args.error = QStringLiteral("--shot-command 缺少命令 id 参数");
                return;
            }
            args.shotCommand = arguments.at(++i);
        }
        else if (arg == QStringLiteral("--driver-script"))
        {
            if (i + 1 >= arguments.size() || arguments.at(i + 1).startsWith(QLatin1Char('-')))
            {
                args.error = QStringLiteral("--driver-script 缺少脚本路径参数");
                return;
            }
            args.driverScript = arguments.at(++i);
        }
        else if (arg == QStringLiteral("--driver-out-dir"))
        {
            if (i + 1 >= arguments.size() || arguments.at(i + 1).startsWith(QLatin1Char('-')))
            {
                args.error = QStringLiteral("--driver-out-dir 缺少目录参数");
                return;
            }
            args.driverOutDir = arguments.at(++i);
        }
        else if (arg == QStringLiteral("--mcp"))
            args.mcp = true;
    }
}

} // namespace

bool shouldSpawnCliProcess(const NativeParsedArgs &args)
{
    // 逐字对位 VSCode cli.ts:33-42 shouldSpawnCliProcess 的判据字段集合。
    // 基准用 !!value 判真：string 非空、string[] 非空、bool 为真。
    return (args.install_source.has_value() && !args.install_source->isEmpty()) ||
           args.list_extensions.value_or(false) || !args.install_extension.isEmpty() ||
           !args.uninstall_extension.isEmpty() || args.update_extensions.value_or(false) ||
           !args.locate_extension.isEmpty() || !args.add_mcp.isEmpty() || args.telemetry.value_or(false);
}

CliArgs parseCliArgs(const QStringList &arguments)
{
    CliArgs args;

    // 基准解析：委托 argv 库（OPTIONS 全表 + parseArgs 六阶段 + 四类错误上报）。
    environment::argv::ErrorReporter reporter;
    QString errorMessage;
    reporter.onUnknownOption = [&](const QString &id) {
        // 本地扩展 flag 与贡献命令不是基准选项，从未知选项里排除。
        // --shot / --driver-* 为 E2 files 提交引入的产品本地命令，未登记进 OPTIONS 表，
        // 必须在此排除，否则会被 parseArgs 的未知选项上报误判（对位 issue IL2SDB 迁移约束）。
        // --enable-smoke-test-driver 已登记进 OPTIONS 表，本不会触发，列入仅为防御性冗余。
        static const QStringList localFlags = {QStringLiteral("contributions"),
                                               QStringLiteral("smoke"),
                                               QStringLiteral("mcp"),
                                               QStringLiteral("extensions"),
                                               QStringLiteral("shot"),
                                               QStringLiteral("shot-command"),
                                               QStringLiteral("enable-smoke-test-driver"),
                                               QStringLiteral("driver-script"),
                                               QStringLiteral("driver-out-dir")};
        if (localFlags.contains(id) || cliCommandsRegistry().find(QStringLiteral("--") + id))
            return;
        if (errorMessage.isEmpty())
            errorMessage = QStringLiteral("未知选项: %1").arg(id);
    };
    const NativeParsedArgs native = environment::argv::parseArgs(arguments, environment::argv::options(), reporter);
    fillFromNative(native, args);
    // 对位 cli.ts:89 的 shouldSpawnCliProcess 判据，用基准 NativeParsedArgs 求值，
    // 结果供 CLI/GUI 入口统一识别扩展管理/遥测命令（不做空壳函数）。
    args.spawnCliProcess = shouldSpawnCliProcess(native);
    parseLocalExtensions(arguments, args);

    // --extensions 是 --list-extensions 的本地别名（基准无），补识别。
    if (arguments.contains(QStringLiteral("--extensions")))
        args.listExtensions = true;

    // 贡献命令（本产品本地扩展）：--flag 后收位置参数直到下一个选项。
    for (int i = 1; i < arguments.size(); ++i)
    {
        const QString &arg = arguments.at(i);
        if (cliCommandsRegistry().find(arg))
        {
            args.contributedFlag = arg;
            while (i + 1 < arguments.size() && !arguments.at(i + 1).startsWith(QLatin1Char('-')))
                args.contributedArgs.append(arguments.at(++i));
            break;
        }
    }

    if (!errorMessage.isEmpty())
        args.error = errorMessage;
    return args;
}

void printCliHelp(QTextStream &out)
{
    // 对位基准 buildHelpMessage：四分类 + alias + <arg> + stdin 用法 + 列宽 wrap。
    const QString executable = QCoreApplication::applicationName().isEmpty() ? QStringLiteral("plotscope")
                                                                             : QCoreApplication::applicationName();
    out << environment::argv::buildHelpMessage(executable, executable, QCoreApplication::applicationVersion(),
                                               environment::argv::options());

    // 本产品本地扩展命令（VSCode 基准无对应物，追加在基准 help 之后，不污染对位部分）。
    // rebase 到 E2 files 提交后，并入该提交新增的 --shot / --driver-* 截图与驱动命令，
    // 保证 headless help 不漏本地命令。
    out << "\n\n本地扩展命令（本产品，VSCode 基准无对应物）:\n"
        << "  --list-extensions          列出扩展（本地别名 --extensions）\n"
        << "  -s, --status               进程与环境诊断（Version/OS/Memory/Process，对位 VSCode --status）\n"
        << "  --contributions            输出进程级工作台贡献清单（id + phase）\n"
        << "  --verbose                  输出详细日志\n"
        << "  --smoke                    建窗跑一轮事件循环后退出（warning/critical 即非零）\n"
        << "  --shot <path>              起窗后全屏截图落盘并退出（工作台截图验证）\n"
        << "  --shot-command <id>        --shot 截图前先执行的命令 id（缺省截初始态）\n"
        << "  --enable-smoke-test-driver 起窗后挂工作台驱动执行脚本（对位基准 smoketest driver）\n"
        << "  --driver-script <json>     驱动步骤脚本（与 --enable-smoke-test-driver 配套）\n"
        << "  --driver-out-dir <dir>     capturePage 落盘目录（缺省 ./driver-out）\n"
        << "  --mcp                      MCP server（stdio JSON-RPC，startup 后进入循环、不起窗）\n\n";

    const QStringList contributed = cliCommandsRegistry().flags();
    if (!contributed.isEmpty())
    {
        out << "贡献命令（来自已链接的 contrib）:\n";
        for (const QString &flag : contributed)
        {
            const auto *cmd = cliCommandsRegistry().find(flag);
            out << "  " << flag;
            if (cmd && !cmd->description.isEmpty())
                out << "  " << cmd->description;
            out << '\n';
        }
    }
}

void printCliVersion(QTextStream &out)
{
    // 对位基准 buildVersionMessage：三行（version / commit / arch），commit 不可得写 unknown。
    const QString arch = QSysInfo::currentCpuArchitecture();
    out << environment::argv::buildVersionMessage(QCoreApplication::applicationVersion(), std::nullopt, arch);
}

} // namespace nextpilot::plotscope::code::cli
