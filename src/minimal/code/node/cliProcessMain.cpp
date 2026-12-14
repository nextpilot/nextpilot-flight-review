#include "cliProcessMain.h"

#include "workbench/common/cliCommands.h"
#include "workbench/common/contributions.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSysInfo>
#include <QStringList>
#include <QTextStream>
#include <QThread>
#include <QtGlobal>

#include <cstdio>

namespace nextpilot::plotscope::code::cli {
namespace {

// 对位 VSCode diagnosticsService.ts 的 getMachineInfo / formatEnvironment：
// 取进程诊断里真实可得的字段，单进程应用不造假 GPU / 进程树 / workspace 统计。
struct ProcessDiagnostics
{
    QString osVersion;
    QString cpus;
    QString memory;
    QString rssMb;
    qlonglong threadCount = 0;
};

ProcessDiagnostics collectProcessDiagnostics()
{
    ProcessDiagnostics d;
    // 对位 os.type() / arch() / release() 的顺序：kernelType 首字母大写（Linux/Darwin）。
    QString kernelType = QSysInfo::kernelType();
    if (!kernelType.isEmpty())
        kernelType[0] = kernelType[0].toUpper();
    d.osVersion =
        QStringLiteral("%1 %2 %3").arg(kernelType, QSysInfo::currentCpuArchitecture(), QSysInfo::kernelVersion());
    d.threadCount = QThread::idealThreadCount();

    // Linux 从 /proc/meminfo 取系统内存；其它平台退化为 <unknown>，不造假。
#ifdef Q_OS_LINUX
    // CPU 型号与主频：对位 VSCode os.cpus()[0].model / speed，取首核即可。
    QFile cpuinfo(QStringLiteral("/proc/cpuinfo"));
    if (cpuinfo.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QString model;
        QString mhz;
        while (true)
        {
            const QByteArray raw = cpuinfo.readLine();
            if (raw.isEmpty())
                break;
            const QString line = QString::fromLatin1(raw);
            if (model.isEmpty() && line.startsWith(QStringLiteral("model name")))
                model = line.section(QLatin1Char(':'), 1).trimmed();
            else if (mhz.isEmpty() && line.startsWith(QStringLiteral("cpu MHz")))
                mhz = line.section(QLatin1Char(':'), 1).trimmed();
            if (!model.isEmpty() && !mhz.isEmpty())
                break;
        }
        if (!model.isEmpty())
        {
            // VSCode os.cpus()[0].speed 是整数 MHz，取整对齐。
            const int speedMhz = qRound(mhz.toDouble());
            d.cpus = QStringLiteral("%1 (%2 x %3)").arg(model).arg(d.threadCount).arg(speedMhz);
        }
    }

    QFile mem(QStringLiteral("/proc/meminfo"));
    if (mem.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        qulonglong totalKb = 0;
        qulonglong freeKb = 0;
        // /proc 是 size=0 的虚拟文件，QFile::atEnd() 恒为 true，必须读到空行才停。
        while (true)
        {
            const QByteArray raw = mem.readLine();
            if (raw.isEmpty())
                break;
            const QString line = QString::fromLatin1(raw);
            if (line.startsWith(QStringLiteral("MemTotal:")))
                totalKb = line.mid(9).trimmed().section(QLatin1Char(' '), 0, 0).toULongLong();
            else if (line.startsWith(QStringLiteral("MemAvailable:")))
                freeKb = line.mid(13).trimmed().section(QLatin1Char(' '), 0, 0).toULongLong();
        }
        if (totalKb > 0)
            d.memory = QStringLiteral("%1GB (%2GB free)")
                           .arg(totalKb / 1024.0 / 1024.0, 0, 'f', 2)
                           .arg(freeKb / 1024.0 / 1024.0, 0, 'f', 2);
    }
    // 当前进程 RSS（VmRSS）。
    QFile status(QStringLiteral("/proc/self/status"));
    if (status.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        while (true)
        {
            const QByteArray raw = status.readLine();
            if (raw.isEmpty())
                break;
            const QString line = QString::fromLatin1(raw);
            if (line.startsWith(QStringLiteral("VmRSS:")))
            {
                const qulonglong rssKb = line.mid(6).trimmed().section(QLatin1Char(' '), 0, 0).toULongLong();
                d.rssMb = QString::number(rssKb / 1024.0, 'f', 1);
                break;
            }
        }
    }
#endif
    return d;
}

QString loadAverage()
{
#ifdef Q_OS_LINUX
    QFile load(QStringLiteral("/proc/loadavg"));
    if (load.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        // 对位 VSCode os.loadavg().map(Math.round).join(', ')：整数、逗号分隔。
        const QStringList values = QString::fromLatin1(load.readLine()).simplified().split(QLatin1Char(' '));
        QStringList rounded;
        for (int i = 0; i < 3 && i < values.size(); ++i)
            rounded << QString::number(qRound(values.at(i).toDouble()));
        return rounded.join(QStringLiteral(", "));
    }
#endif
    return QString();
}

} // namespace

int printContributionDiagnostic(QTextStream &out)
{
    const auto dump = workbench::buildContributionDiagnostic();
    for (const QString &line : dump.lines)
        out << line << '\n';
    out << "contributions: " << dump.lines.size() << " businessOwners: " << dump.businessOwners << '\n';
    // 诊断命令退出码只表示"跑成功没有"，不拿业务 owner 数量当判据。
    return 0;
}

int CliMain::run(const CliArgs &args)
{
    if (args.verbose)
    {
        QTextStream err(stderr);
        err << "verbose: on\n";
    }

    // 对位 VSCode cli.ts:148-220 --file-write：headless 原子写文件（不建窗口）。
    if (args.fileWrite)
        return fileWrite(args);

    if (args.listExtensions)
        return listExtensions(args);
    if (args.status)
        return printStatus(args);
    if (args.contributions)
    {
        QTextStream out(stdout);
        return printContributionDiagnostic(out);
    }
    // 扩展管理命令在 GUI 入口（workbench.cpp）承载：ExtensionManagementCLI 编在
    // ps_workbench_browser，headless 裸壳不链该库（守住 CLI 纯 Core）。这里如实提示，
    // 不静默掉进 help。对位基准 cliProcessMain.ts 的扩展管理分支，载体不同、行为如实标注。
    if (!args.installExtension.isEmpty() || !args.uninstallExtension.isEmpty() || args.updateExtensions ||
        !args.locateExtension.isEmpty() || args.addMcp)
    {
        QTextStream err(stderr);
        err << QStringLiteral("扩展管理命令请在 GUI 入口执行（plotscope / plotscope-minimal）；"
                              "headless 裸壳不含扩展宿主。\n");
        return 2;
    }
    if (!args.contributedFlag.isEmpty())
    {
        // 贡献命令（本地扩展）：handler 自己产出并控制退出码。
        if (const auto *cmd = cliCommandsRegistry().find(args.contributedFlag))
        {
            QTextStream out(stdout);
            return cmd->handler(args.contributedArgs, out);
        }
    }

    // smoke 只在 GUI 入口有窗口语义；headless CLI 命中时按 help 处理，不报错。
    QTextStream out(stdout);
    printCliHelp(out);
    return 0;
}

int CliMain::fileWrite(const CliArgs &args) const
{
    // 对位 VSCode cli.ts:148-220。args._[0] 是含 {source,target} 的 JSON 参数文件路径；
    // 本仓 folders 取自基准 '_'，故 folders[0] 即 argsFile。
    QTextStream err(stderr);
    if (args.folders.isEmpty())
    {
        err << QStringLiteral("Error using --file-write: missing arguments file\n");
        return 1;
    }
    const QString argsFile = args.folders.first();
    QFile in(argsFile);
    if (!in.open(QIODevice::ReadOnly))
    {
        err << QStringLiteral("Error using --file-write: invalid arguments\n");
        return 1;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(in.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject())
    {
        err << QStringLiteral("Error using --file-write: invalid arguments\n");
        return 1;
    }
    const QJsonObject obj = doc.object();
    const QString source = obj.value(QStringLiteral("source")).toString();
    const QString target = obj.value(QStringLiteral("target")).toString();
    if (source.isEmpty() || target.isEmpty() || source == target)
    {
        err << QStringLiteral("Error using --file-write: invalid arguments\n");
        return 1;
    }
    QFile src(source);
    QFile dst(target);
    if (!src.open(QIODevice::ReadOnly) || !dst.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        err << QStringLiteral("Error using --file-write: invalid arguments\n");
        return 1;
    }
    // 基准 Windows 用 r+ 截断、Unix 直接写；Qt 侧 WriteOnly|Truncate 对位 Unix 路径。
    const QByteArray data = src.readAll();
    if (dst.write(data) != data.size())
    {
        err << QStringLiteral("Error using --file-write: write failed\n");
        return 1;
    }
    (void)args.fileChmod; // --file-chmod 的只读位恢复：基准按 POSIX mode 处理，Qt 无跨平台等价，
                          // 如实登记为未实现（见设计文档 §6.3），不影响主写入流程。
    return 0;
}

int CliMain::listExtensions(const CliArgs &args) const
{
    // minimal 当前没有扩展宿主，列表为空是真实结果；stdout 保持空，方便脚本消费。
    if (args.verbose)
    {
        QTextStream err(stderr);
        err << "list-extensions: none\n";
    }
    return 0;
}

int CliMain::printStatus(const CliArgs &args) const
{
    Q_UNUSED(args);
    // 对位 VSCode `diagnosticsService.ts: formatEnvironment + getDiagnostics`：
    // 字段名/对齐/顺序按基准；GPU Status / Process List 树 / Workspace Stats 依赖
    // Electron 多进程与已运行实例 IPC，单进程应用无对应物，故不输出、不造假。
    const ProcessDiagnostics d = collectProcessDiagnostics();
    const auto dump = workbench::buildContributionDiagnostic();

    QTextStream out(stdout);
    out << "Version:          " << QCoreApplication::applicationName() << ' ' << QCoreApplication::applicationVersion()
        << " (Commit unknown, Date unknown)\n";
    out << "OS Version:       " << d.osVersion << '\n';
    if (!d.cpus.isEmpty())
        out << "CPUs:             " << d.cpus << '\n';
    out << "Memory (System):  " << (d.memory.isEmpty() ? QStringLiteral("<unknown>") : d.memory) << '\n';
    const QString load = loadAverage();
    if (!load.isEmpty())
        out << "Load (avg):       " << load << '\n';
    out << "Process Argv:     " << QCoreApplication::arguments().join(QLatin1Char(' ')) << '\n';
    out << "Process:          pid=" << QCoreApplication::applicationPid();
    if (d.threadCount > 0)
        out << " threads=" << d.threadCount;
    if (!d.rssMb.isEmpty())
        out << " rss=" << d.rssMb << "MB";
    out << '\n';
    // 以下是本产品本地扩展字段（VSCode 无），与 --contributions 同口径的诊断摘要。
    out << "Contributions:    " << dump.lines.size() << '\n';
    out << "Extensions:       " << 0 << '\n';
    return 0;
}

} // namespace nextpilot::plotscope::code::cli
