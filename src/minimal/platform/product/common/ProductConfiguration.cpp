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
        // 工作台启动自动打开的面板：骨架自有的输出/诊断，以及业务默认入口。
        // 业务视图的声明与 provider 归 owner 模块；这里只声明产品默认布局要停在
        // 哪个 viewId，raiseAfter 让工作台在装配完成后置前，不靠“谁先 addDock 谁露脸”。
        // 工作台模式下这些声明不存在，登记在这里只会让工作台启动时对着未声明的 view 打 warn。
        {QStringLiteral("workbench.panel.output"), QString(), false},
        {QStringLiteral("diagnostics"), QString(), false},
        // 完整产品默认停在数据集树：与 A2c 前按标题选中“数据源”的行为一致。
        {QStringLiteral("data.datasetTree"), QString(), true},
    };
    // mod.report 的旧自注册入口已删除，新注册通道尚未接回；先不声明，
    // 避免产品配置指向一个实际不会被装载的模块。
    spec.moduleIds = {
        QStringLiteral("mod.data"),     QStringLiteral("mod.plot"),     QStringLiteral("mod.script"),
        QStringLiteral("mod.protocol"), QStringLiteral("mod.analysis"), QStringLiteral("mod.workspace"),
    };
    return spec;
}

} // namespace nextpilot::plotscope::product
