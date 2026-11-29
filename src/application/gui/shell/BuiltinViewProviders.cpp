#include "BuiltinViewProviders.h"

#include "DiagnosticsPanel.h"
#include "DebugConsolePanel.h"
#include "OutputPanel.h"
#include "ProblemsPanel.h"

#include "IViewsService.h"
#include "ViewRegistry.h"
#include "InstantiationService.h"

// 注册半（复审必修 2）：工厂实现留 gui/views、经头文件导出，本 TU 在 gui 层
// 经 IViewsService 装配口登记（A2d 第⑤步：壳不再直查 ViewRegistry）；
// property-panel 归 plot 模块（笔 4），不在此列。

namespace nextpilot::plotscope::gui {

bool installBuiltinWorkbenchViewProviders(instantiation::InstantiationService *services)
{
    if (!services)
        return false;
    // 装配口直接落注册表（views.registry）：provider 安装早于壳构建，壳内 ViewsService
    // 尚未注册（它由 MainWindow 装配时登记）。读回/打开仍经 IViewsService。
    auto *views = services->getService<nextpilot::plotscope::registry::ViewRegistry>(QStringLiteral("views.registry"));
    if (!views)
        return false;

    const QString owner = QStringLiteral("core.workbench");
    bool ok = true;
    ok &= views->registerViewProvider(QStringLiteral("workbench.panel.output"), &createOutputPanel, owner);
    ok &= views->registerViewProvider(QStringLiteral("workbench.panel.markers"), &createProblemsPanel, owner);
    ok &= views->registerViewProvider(QStringLiteral("workbench.panel.repl"), &createDebugConsolePanel, owner);
    ok &= views->registerViewProvider(QStringLiteral("diagnostics"), &createDiagnosticsPanel, owner);
    return ok;
}

} // namespace nextpilot::plotscope::gui
