#include "viewsViewlet.h"

#include "outputView.h"
#include "workbench/contrib/markers/browser/markersView.h"
#include "workbench/contrib/debug/browser/repl.h"

#include "workbench/services/views/common/viewsService.h"
#include "workbench/common/views.h"
#include "platform/instantiation/common/instantiationService.h"

// 注册半：工厂实现留在各自 contrib（output / markers / debug），经头文件导出，
// 本 TU 在 gui 层经 IViewsService 装配口登记（工作台不再直查聚合 facade）。
// 骨架自有三个底部面板：输出（workbench.panel.output）、问题（workbench.panel.markers）、
// 调试控制台（workbench.panel.repl）——对位 VSCode 内置 contrib（output / markers / debug）。
// 数据源同为 Workbench 的 LogService，零业务依赖。自造 DiagnosticsPanel 已删。

namespace nextpilot::plotscope::workbench {

bool registerWorkbenchViews(instantiation::InstantiationService *services)
{
    if (!services)
        return false;
    // 装配口直接落 ViewProviderService：provider 安装早于工作台构建，工作台内 ViewsService
    // 尚未注册（它由 MainWindow 装配时登记）。对位基准 webviewView/treeView provider 注册面。
    auto *providers = services->accessor().get(Extensions::ViewProviderService);
    if (!providers)
        return false;

    const QString owner = QStringLiteral("core.workbench");
    // 对位基准 IWebviewViewService.register(): IDisposable；core 内置 provider 随进程存活，
    // 返回的 disposable 由框架持有（工作台多次启动幂等），此处只需判注册成功。
    bool ok = true;
    ok &= providers->registerProvider(QStringLiteral("workbench.panel.output"), &createOutputPanel, owner) != nullptr;
    ok &= providers->registerProvider(QStringLiteral("workbench.panel.markers"), &createMarkersView, owner) != nullptr;
    ok &= providers->registerProvider(QStringLiteral("workbench.panel.repl"), &createReplView, owner) != nullptr;
    return ok;
}

// 声明半：panel 容器与 output 视图。对位 VSCode `output.contribution.ts` 的
// registerViewContainer + registerViews（各 contrib 自包含声明与装配）；本仓把
// 声明集中在此 TU，作为 core.workbench 内置扩展登记。原独立文件
// BuiltinWorkbenchViews.cpp 因基准无此概念而并入本 TU（落位表  归并去向）。
IExtensionContributions builtinWorkbenchViewContributes()
{
    IExtensionContributions doc;
    doc.owner = QStringLiteral("core.workbench");

    IViewContainer panel;
    panel.id = QStringLiteral("workbench.panel");
    panel.title = QStringLiteral("面板");
    panel.area = QStringLiteral("panel");
    panel.order = 0;
    doc.viewContainers.append(panel);

    IView view;
    view.container = QStringLiteral("workbench.panel");
    view.id = QStringLiteral("workbench.panel.output");
    view.name = QStringLiteral("输出");
    view.icon = QStringLiteral("output");
    view.order = 0;
    doc.views.append(view);

    // 问题面板（对位 VSCode markersView.ts）：只收 warn/error 的消息清单。
    view.id = QStringLiteral("workbench.panel.markers");
    view.name = QStringLiteral("问题");
    view.icon = QStringLiteral("problems");
    view.order = 1;
    doc.views.append(view);

    // 调试控制台（对位 VSCode debug console）：只收 debug 级别事件。
    view.id = QStringLiteral("workbench.panel.repl");
    view.name = QStringLiteral("调试控制台");
    view.icon = QStringLiteral("debug_console");
    view.order = 2;
    doc.views.append(view);

    return doc;
}

} // namespace nextpilot::plotscope::workbench
