// 绘图 contrib 的 CLI 命令贡献点（本产品本地扩展）。
// 静态初始化注册 --plot-types：plotscope / plotscope-cli 链上 ps_contrib_plot 后，
// 该命令自动进进程级 CLI 表；minimal 两产物不链本库，看不到也不在 help 里显示。

#include "workbench/common/cliCommands.h"

#include <QStringList>
#include <QTextStream>

namespace {
const bool registerPlotCliCommands = []() {
    using namespace nextpilot::plotscope::code::cli;
    static const QStringList kTypes{
        QStringLiteral("timeseries"), QStringLiteral("xy"),      QStringLiteral("scatter"),   QStringLiteral("traj3d"),
        QStringLiteral("map"),        QStringLiteral("bar"),     QStringLiteral("histogram"), QStringLiteral("fft"),
        QStringLiteral("surface3d"),  QStringLiteral("horizon"), QStringLiteral("compass"),   QStringLiteral("gauge")};
    cliCommandsRegistry().registerCommand(CliCommand{QStringLiteral("--plot-types"),
                                                     QStringLiteral("列出绘图 contrib 支持的图型"),
                                                     [](const QStringList &, QTextStream &out) -> int {
                                                         for (const QString &type : kTypes)
                                                             out << type << '\n';
                                                         return 0;
                                                     }});
    return true;
}();
} // namespace
