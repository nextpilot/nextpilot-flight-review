#pragma once

// 视图服务（VSCode 对位 workbench 侧 `ViewsService`）：声明读回 + 打开并摆放。
//
// 创建走 ViewRegistry 的工厂，摆放走 `Layout`，复用的 widget 簿记在本类内部。
// 模块只见接口，不见 registry:: 类型。

#include "IViewsService.h"

#include <QHash>
#include <QPointer>

class QMainWindow;
class QWidget;

namespace nextpilot::plotscope::context {
class AppContext;
}
namespace nextpilot::plotscope::intent {
class IIntentExecutor;
}
namespace nextpilot::plotscope::registry {
class ViewRegistry;
}

namespace nextpilot::plotscope::gui {

class ActivitybarPart;
class EditorPart;
class Layout;
class SidebarPart;

class ViewsService final : public nextpilot::plotscope::workbench::IViewsService
{
public:
    ViewsService(nextpilot::plotscope::registry::ViewRegistry &views, nextpilot::plotscope::context::AppContext &appCtx,
                 nextpilot::plotscope::intent::IIntentExecutor *executor, Layout *layout, EditorPart *editor,
                 SidebarPart *sidebar, ActivitybarPart *activitybar, QMainWindow *window);

    QList<nextpilot::plotscope::registry::ContributedViewContainer> containersIn(const QString &area) const override;
    QList<nextpilot::plotscope::registry::ContributedView> viewsInContainer(const QString &containerId) const override;
    nextpilot::plotscope::registry::ContributedViewContainer containerForId(const QString &containerId) const override;
    nextpilot::plotscope::registry::ContributedView viewForId(const QString &viewId) const override;
    bool registerViewProvider(const QString &viewId, nextpilot::plotscope::registry::ViewRegistry::ViewFactory factory,
                              const QString &owner) override;
    QWidget *openView(const QString &viewId) override;

private:
    nextpilot::plotscope::registry::ViewRegistry &m_views;
    nextpilot::plotscope::context::AppContext &m_appCtx;
    nextpilot::plotscope::intent::IIntentExecutor *m_executor = nullptr; // 借用
    Layout *m_layout = nullptr;                                          // 借用
    EditorPart *m_editor = nullptr;                                      // 借用
    SidebarPart *m_sidebar = nullptr;                                    // 借用
    ActivitybarPart *m_activitybar = nullptr;                            // 借用
    QMainWindow *m_window = nullptr;                                     // 借用，无 dock 宿主时兜底

    // 已开簿记：viewId → 已 dock 的活实例（页签关掉后 QPointer 自动失效）。
    QHash<QString, QPointer<QWidget>> m_open;
};

} // namespace nextpilot::plotscope::gui
