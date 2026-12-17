#pragma once

// 视图服务（VSCode 对位 workbench 侧 `ViewsService`）：声明读回 + 打开并摆放。
//
// 声明读回走 ViewsRegistry，创建走 ViewProviderService 的工厂，摆放走 `Layout`，
// 复用的 widget 簿记在本类内部。对位基准 views 注册表与 webview/tree provider 两面分离。
// 模块只见接口，不见 workbench:: 类型。

#include "workbench/services/views/common/viewsService.h"
#include "workbench/common/views.h"
#include "platform/commands/common/commands.h"

#include <QHash>
#include <QPointer>

#include <functional>

class QMainWindow;
class QWidget;

namespace nextpilot::plotscope::workbench {
class Workbench;
}

namespace nextpilot::plotscope::workbench {

class ActivitybarPart;
class EditorPart;
class Layout;
class SidebarPart;

class ViewsService final : public nextpilot::plotscope::workbench::IViewsService,
                           public nextpilot::plotscope::workbench::IViewDescriptorService
{
public:
    ViewsService(nextpilot::plotscope::workbench::ViewsRegistry &declarations,
                 nextpilot::plotscope::workbench::ViewProviderService &providers,
                 nextpilot::plotscope::workbench::Workbench &workbench, commands::ICommandService *executor,
                 Layout *layout, EditorPart *editor, SidebarPart *sidebar, ActivitybarPart *activitybar,
                 QMainWindow *window);

    QList<nextpilot::plotscope::workbench::IViewContainer> containersIn(const QString &area) const override;
    QList<nextpilot::plotscope::workbench::IView> viewsInContainer(const QString &containerId) const override;
    nextpilot::plotscope::workbench::IViewContainer containerForId(const QString &containerId) const override;
    nextpilot::plotscope::workbench::IView viewForId(const QString &viewId) const override;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable>
    registerViewProvider(const QString &viewId, nextpilot::plotscope::workbench::ViewFactory factory,
                         const QString &owner) override;
    QWidget *openView(const QString &viewId, bool focus = false) override;
    void closeView(const QString &viewId) override;
    bool isViewVisible(const QString &viewId) const override;
    QWidget *getActiveViewWithId(const QString &viewId) const override;
    int closeViewsOfOwner(const QString &owner) override;

    // IViewDescriptorService（对位 VSCode 视图描述查询面，委托 m_declarations）。
    QList<nextpilot::plotscope::workbench::IViewContainer> viewContainers() const override;
    nextpilot::plotscope::workbench::IViewContainer getViewContainerById(const QString &id) const override;
    QList<nextpilot::plotscope::workbench::IViewContainer>
    getViewContainersByLocation(nextpilot::plotscope::workbench::ViewContainerLocation location) const override;
    nextpilot::plotscope::workbench::ViewContainerLocation
    getDefaultViewContainerLocation(const nextpilot::plotscope::workbench::IViewContainer &container) const override;
    nextpilot::plotscope::workbench::IView getViewDescriptorById(const QString &id) const override;
    nextpilot::plotscope::workbench::IViewContainer getViewContainerByViewId(const QString &viewId) const override;
    nextpilot::plotscope::workbench::ViewContainerLocation getViewLocationById(const QString &viewId) const override;

    // `contributes.views[].when` 求值器由工作台注入；未注入时按“空 when 恒真”处理。
    using WhenEvaluator = std::function<bool(const QString &)>;
    void setWhenEvaluator(WhenEvaluator evaluator) { m_whenEvaluator = std::move(evaluator); }

private:
    bool viewVisible(const nextpilot::plotscope::workbench::IView &view) const;
    nextpilot::plotscope::workbench::ViewsRegistry &m_declarations;
    nextpilot::plotscope::workbench::ViewProviderService &m_providers;
    nextpilot::plotscope::workbench::Workbench &m_workbench;
    commands::ICommandService *m_executor = nullptr; // 借用
    Layout *m_layout = nullptr;                      // 借用
    EditorPart *m_editor = nullptr;                  // 借用
    SidebarPart *m_sidebar = nullptr;                // 借用
    ActivitybarPart *m_activitybar = nullptr;        // 借用
    QMainWindow *m_window = nullptr;                 // 借用，无 dock 宿主时兜底
    WhenEvaluator m_whenEvaluator;                   // 工作台注入的上下文求值器

    // 已开簿记：viewId → 已 dock 的活实例（页签关掉后 QPointer 自动失效）。
    QHash<QString, QPointer<QWidget>> m_open;
};

} // namespace nextpilot::plotscope::workbench
