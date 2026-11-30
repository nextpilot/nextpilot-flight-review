#include "BuiltinWorkbenchViews.h"

#include "workbench/common/contributions/ContributionParser.h"
#include "InstantiationService.h"
#include "workbench/common/views/ViewRegistry.h"

// 声明半：纯数据，无任何 gui/views 依赖（复审必修 2：装配层次不得倒挂）。
// 不写 using namespace（笔 5 判据：0），类型全限定。

namespace nextpilot::plotscope::assembly {

namespace {
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::workbench::ViewRegistry>
    kViewRegistryId{"views.registry"};
} // namespace

bool declareBuiltinWorkbenchViews(instantiation::InstantiationService *services)
{
    if (!services)
        return false;
    nextpilot::plotscope::workbench::ViewRegistry *views = nullptr;
    views = services->accessor().get(kViewRegistryId);
    if (!views)
        return false;

    nextpilot::plotscope::workbench::ContributesDoc doc;
    doc.owner = QStringLiteral("core.workbench");

    nextpilot::plotscope::workbench::ContributedViewContainer sidebar;
    sidebar.id = QStringLiteral("workbench.sidebar");
    sidebar.title = QStringLiteral("侧栏");
    sidebar.area = QStringLiteral("sidebar"); // 工作台落区映射：sidebar → PrimarySidebar
    sidebar.order = 0;
    doc.viewContainers.append(sidebar);

    nextpilot::plotscope::workbench::ContributedViewContainer panel;
    panel.id = QStringLiteral("workbench.panel");
    panel.title = QStringLiteral("面板");
    panel.area = QStringLiteral("panel"); // 视图容器位置：Panel（底部面板组）
    panel.order = 0;
    doc.viewContainers.append(panel);

    nextpilot::plotscope::workbench::ContributedView view;
    view.container = QStringLiteral("workbench.panel");
    // owner 由 doc.owner 统一注入，此处无需预设（declare 覆盖所有子项）。

    view.id = QStringLiteral("workbench.panel.output");
    view.name = QStringLiteral("输出");
    view.icon = QStringLiteral("output");
    view.order = 0;
    doc.views.append(view);

    view.id = QStringLiteral("diagnostics"); // ⚠️ 无 VSCode 对位
    view.name = QStringLiteral("诊断");
    view.icon = QStringLiteral("diagnostics");
    view.order = 3;
    doc.views.append(view);

    views->declare(doc);
    return true;
}

} // namespace nextpilot::plotscope::assembly
