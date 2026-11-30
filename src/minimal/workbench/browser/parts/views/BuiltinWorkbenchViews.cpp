#include "WorkbenchViewContributions.h"

#include "workbench/common/contributions/ContributionParser.h"
#include "workbench/common/views/ViewRegistry.h"
#include "InstantiationService.h"

namespace nextpilot::plotscope::workbench {

namespace {
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<ViewRegistry> kViewRegistryId{"views.registry"};
} // namespace

bool declareBuiltinWorkbenchViews(instantiation::InstantiationService *services)
{
    if (!services)
        return false;
    ViewRegistry *views = services->accessor().get(kViewRegistryId);
    if (!views)
        return false;

    ContributesDoc doc;
    doc.owner = QStringLiteral("core.workbench");

    ContributedViewContainer sidebar;
    sidebar.id = QStringLiteral("workbench.sidebar");
    sidebar.title = QStringLiteral("侧栏");
    sidebar.area = QStringLiteral("sidebar");
    sidebar.order = 0;
    doc.viewContainers.append(sidebar);

    ContributedViewContainer panel;
    panel.id = QStringLiteral("workbench.panel");
    panel.title = QStringLiteral("面板");
    panel.area = QStringLiteral("panel");
    panel.order = 0;
    doc.viewContainers.append(panel);

    ContributedView view;
    view.container = QStringLiteral("workbench.panel");
    view.id = QStringLiteral("workbench.panel.output");
    view.name = QStringLiteral("输出");
    view.icon = QStringLiteral("output");
    view.order = 0;
    doc.views.append(view);

    view.id = QStringLiteral("diagnostics");
    view.name = QStringLiteral("诊断");
    view.icon = QStringLiteral("diagnostics");
    view.order = 3;
    doc.views.append(view);

    views->declare(doc);
    return true;
}

} // namespace nextpilot::plotscope::workbench
