#include "ProductConfiguration.h"

namespace nextpilot::plotscope::product {

ProductConfiguration plotScopeProductConfiguration()
{
    ProductConfiguration spec;
    spec.id = QStringLiteral("plotscope");
    spec.displayName = QStringLiteral("PlotScope");
    spec.version = QStringLiteral("0.1.0");
    spec.reportTitle = QStringLiteral("PlotScope 报告");
    spec.aboutText = QStringLiteral("数据 / 绘图 / 分析软件");
    spec.aboutText += QStringLiteral("\n架构底座：Workbench / Commands / Contributions / Extensions");
    spec.aboutText += QStringLiteral("\n绘图库：fastplot（Figure / Axes / Line / Artist）");
    spec.defaultPanels = {
        // 工作台启动只自动打开**骨架自有**的面板：输出（workbench.panel.output）与工作台诊断（diagnostics）。
        // 面板（workbench.panel.markers / workbench.panel.repl）的声明与 provider 归内置呈现模块
        // （script 模块的 gui 侧）——VSCode 对位：它们属内置 contrib（markers / debug），不是空工作台部件。
        // 业务面板（plot.properties、script.console 等）同理：打开权归 owner 模块自己 openView。
        // 工作台模式下这些声明不存在，登记在这里只会让工作台启动时对着未声明的 view 打 warn。
        {QStringLiteral("workbench.panel.output"), QString(), false},
        {QStringLiteral("diagnostics"), QString(), false},
    };
    spec.moduleIds = {
        QStringLiteral("mod.data"),     QStringLiteral("mod.plot"),      QStringLiteral("mod.script"),
        QStringLiteral("mod.protocol"), QStringLiteral("mod.analysis"),  QStringLiteral("mod.settings"),
        QStringLiteral("mod.report"),   QStringLiteral("mod.workspace"),
    };
    return spec;
}

} // namespace nextpilot::plotscope::product
