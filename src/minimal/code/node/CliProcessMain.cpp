#include "CliProcessMain.h"

#include <QCoreApplication>
#include <QStandardPaths>
#include <QTextStream>

namespace nextpilot::plotscope::code::cli {

int CliProcessMain::run(const CliArgs &args)
{
    if (args.verbose)
    {
        QTextStream err(stderr);
        err << "verbose: on\n";
    }

    if (args.listExtensions)
        return listExtensions(args);
    if (args.status)
        return printStatus(args);

    QTextStream out(stdout);
    printCliHelp(out);
    return 0;
}

int CliProcessMain::listExtensions(const CliArgs &args) const
{
    // minimal 当前没有扩展宿主，列表为空是真实结果；stdout 保持空，方便脚本消费。
    if (args.verbose)
    {
        QTextStream err(stderr);
        err << "list-extensions: none\n";
    }
    return 0;
}

int CliProcessMain::printStatus(const CliArgs &args) const
{
    QTextStream out(stdout);
    out << "product: " << QCoreApplication::applicationName() << ' ' << QCoreApplication::applicationVersion() << '\n';

    QString extensionsDir = args.extensionsDir;
    if (extensionsDir.isEmpty())
        extensionsDir =
            QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/extensions");
    out << "extensions-dir: " << (extensionsDir.isEmpty() ? QStringLiteral("<none>") : extensionsDir) << '\n';
    out << "extensions: none\n";
    return 0;
}

} // namespace nextpilot::plotscope::code::cli
