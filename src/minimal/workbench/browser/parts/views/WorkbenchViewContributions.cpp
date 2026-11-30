#include "WorkbenchViewContributions.h"

#include "DiagnosticsPanel.h"
#include "OutputPanel.h"

#include "IViewsService.h"
#include "workbench/common/views/ViewRegistry.h"
#include "InstantiationService.h"

// 注册半（复审必修 2）：工厂实现留 gui/views、经头文件导出，本 TU 在 gui 层
// 经 IViewsService 装配口登记（A2d 第⑤步：工作台不再直查 ViewRegistry）；
// 骨架自有：输出 panel（workbench.panel.output）+ 工作台诊断（diagnostics）。
// workbench.panel.markers / workbench.panel.repl 的声明与 provider 归内置呈现模块（script gui），
// 对位 VSCode 内置 contrib（markers / debug），工作台不代声明也不代注册。

namespace nextpilot::plotscope::workbench {

namespace {
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::workbench::ViewRegistry>
    kViewRegistryId{"views.registry"};
} // namespace

bool registerWorkbenchViews(instantiation::InstantiationService *services)
{
    if (!services)
        return false;
    // 装配口直接落注册表（views.registry）：provider 安装早于工作台构建，工作台内 ViewsService
    // 尚未注册（它由 MainWindow 装配时登记）。读回/打开仍经 IViewsService。
    auto *views = services->accessor().get(kViewRegistryId);
    if (!views)
        return false;

    const QString owner = QStringLiteral("core.workbench");
    bool ok = true;
    ok &= views->registerViewProvider(QStringLiteral("workbench.panel.output"), &createOutputPanel, owner);
    ok &= views->registerViewProvider(QStringLiteral("diagnostics"), &createDiagnosticsPanel, owner);
    return ok;
}

} // namespace nextpilot::plotscope::workbench
