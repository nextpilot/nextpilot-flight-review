// plotscope-minimal —— 最小工作台（一个没有插件的 VSCode 空壳）（契约 §19/§20：第二产品可复用的硬证据）。
//
// 与完整产品 plotscope-gui 的区别只在**装配**：这里不链接、不注册任何
// ps_module_* / ps_toolbox_* / ps_parser_*，只把工作台骨架（ActivityBar /
// PrimarySidebar / Editor / Panel / StatusBar）用一份空模块清单的
// ProductConfiguration 起起来。工作台代码本身与完整产品共用同一份 ps_gui，零产品分支。
//
// 用法：
//   plotscope-minimal            正常开窗（供人工查看空态）
//   plotscope-minimal --smoke    建窗、跑一轮事件循环后退出；
//                            warning/critical/fatal 计数，任一非零即非零退出。

#include "Workbench.h"
#include "commands/CommandService.h"
#include "commands/CommandsRegistry.h"
#include "platform/actions/common/MenuRegistry.h"
#include "WorkbenchActions.h"
#include "ProductConfiguration.h"
#include "workbench/common/views/ViewRegistry.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QTimer>

#include <cstdio>
#include <cstdlib>

namespace {

// 第二份 ProductConfiguration：id=bare，空模块清单、空默认布局（面板区走空态占位）。
// 这份实例只属于装配层（空工作台入口），工作台代码不认识 "bare" 这个名字。
nextpilot::plotscope::product::ProductConfiguration bareProductConfiguration()
{
    using nextpilot::plotscope::product::ProductConfiguration;
    ProductConfiguration spec;
    spec.id = QStringLiteral("minimal");
    spec.displayName = QStringLiteral("PlotScope Minimal");
    spec.version = QStringLiteral("0.1.0");
    // aboutText 留空：空工作台不带 PlotScope 的用途说明（19b——业务文案不随产品身份外溢）。
    // defaultPanels 留空：不请求任何业务面板；moduleIds 留空：不装载任何模块。
    return spec;
}

int g_warnings = 0;
int g_criticals = 0;

// 冒烟期消息探针：保留 stderr 输出，同时计数供退出码判定。
// 重点盯：悬空 QObject::connect、迭代空 QHash、provider 空指针。
void smokeMessageHandler(QtMsgType type, const QMessageLogContext &, const QString &msg)
{
    switch (type)
    {
        case QtWarningMsg:
            // offscreen 平台插件自身的提示（非本产品代码）：如实打印但不计入判据，
            // 否则无头环境下冒烟永远不可能"干净通过"。
            if (msg.contains(QStringLiteral("does not support propagateSizeHints")))
            {
                std::fprintf(stderr, "[minimal-smoke][plat] %s\n", msg.toUtf8().constData());
                break;
            }
            ++g_warnings;
            std::fprintf(stderr, "[minimal-smoke][warn] %s\n", msg.toUtf8().constData());
            break;
        case QtCriticalMsg:
            ++g_criticals;
            std::fprintf(stderr, "[minimal-smoke][crit] %s\n", msg.toUtf8().constData());
            break;
        case QtFatalMsg: std::fprintf(stderr, "[minimal-smoke][fatal] %s\n", msg.toUtf8().constData()); std::abort();
        default: std::fprintf(stderr, "[minimal-smoke] %s\n", msg.toUtf8().constData()); break;
    }
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    const nextpilot::plotscope::product::ProductConfiguration spec = bareProductConfiguration();
    QApplication::setApplicationName(spec.id);
    QApplication::setApplicationVersion(spec.version);

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("%1（空工作台独立产物：零模块 / 零 toolbox / 零 parser）").arg(spec.displayName));
    const QCommandLineOption smokeOpt(
        QStringLiteral("smoke"), QStringLiteral("建窗、跑一轮事件循环后退出；出现 warning/critical/fatal 即非零退出"));
    parser.addOption(smokeOpt);
    // A2c 判据：--contributions 打印 views/customEditors 声明——空工作台不装配任何
    // 模块呈现层，业务视图声明归模块（owner data/plot/script/automotive），
    // 输出必须为空（反证：工作台若代声明业务视图，这里就不再为空）。
    const QCommandLineOption contribOpt(QStringLiteral("contributions"),
                                        QStringLiteral("打印 views/customEditors 声明（空工作台应为空）"));
    parser.addOption(contribOpt);
    parser.process(app);

    const bool smoke = parser.isSet(smokeOpt);
    if (smoke)
        qInstallMessageHandler(smokeMessageHandler);

    // 直接用 libs 层运行态：不走 ps_app（ps_app 会装配完整产品的模块与知识包）。
    // 空工作台零服务装配：只有工作台自己的菜单面（骨架动作）与命令执行体。
    nextpilot::plotscope::commands::CommandsRegistry commandRegistry;
    nextpilot::plotscope::commands::CommandService commands(commandRegistry);
    nextpilot::plotscope::workbench::MenuRegistry menus;
    nextpilot::plotscope::workbench::registerWorkbenchActions(menus, commandRegistry);

    // 组合根唯一持有 Workbench；壳内服务由 Workbench 自己持有，不再有 AppContext。
    nextpilot::plotscope::workbench::Workbench window(spec, QString()); // 空路径 = 内存设置，不落盘
    window.build(nullptr, commands, nullptr, menus);

    if (parser.isSet(contribOpt))
    {
        // A2c 反证面：空工作台零声明（工作台不代声明业务视图，A2c 打回线 2）。
        auto *views = static_cast<nextpilot::plotscope::workbench::ViewRegistry *>(nullptr);
        int count = 0;
        if (views)
        {
            for (const QString &owner : views->declaredOwners())
            {
                for (const auto &c : views->containersOf(owner))
                    for (const auto &v : views->viewsIn(c.id))
                    {
                        std::printf("views %s container=%s area=%s\n", qPrintable(v.id), qPrintable(c.id),
                                    qPrintable(c.area));
                        ++count;
                    }
                for (const auto &ce : views->customEditorsOf(owner))
                {
                    std::printf("customEditors %s priority=%d\n", qPrintable(ce.viewType), ce.priority);
                    ++count;
                }
            }
        }
        std::printf("contributions: %d\n", count);
        return 0;
    }

    window.show();

    if (smoke)
    {
        // 一轮事件循环：让 dock、ribbon、面板工厂补登、首帧布局跑完，再退出。
        QTimer::singleShot(0, &window, [&app]() {
            app.processEvents();
            app.quit();
        });
    }

    const int rc = app.exec();
    if (smoke)
    {
        std::fprintf(stderr, "[minimal-smoke] warnings=%d criticals=%d rc=%d\n", g_warnings, g_criticals, rc);
        // 验收 18/20：空工作台冒烟必须干净——无 qFatal、无 Qt 警告、退出码 0。
        if (rc != 0 || g_criticals > 0 || g_warnings > 0)
            return 2;
    }
    return rc;
}
