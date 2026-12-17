#pragma once

// Activity Bar 部件（VSCode `src/vs/workbench/browser/parts/activitybar/activitybarPart.ts`）。
//
// 基准该目录只有 activitybarPart.ts + menuActivityBar.ts，没有 activityBar.ts：
// 主 activity bar 的编排（ActivitybarPart，基准 activitybarPart.ts:46）与竖条控件本体
// （ActivityBarCompositeBar，基准 activitybarPart.ts:423）在基准同处 activitybarPart.ts。
// 本仓两类同置本文件，逐字符对位基准类名与词干。
// menuActivityBar 服务 secondary side bar（需 menuId 驱动），本仓无此区域，不自造。
//
// ActivitybarPart 持 Activity Bar 控件、工作台框架、可见/顺序/徽标读数，以及
// 视图归属与激活态；dock 同步仍由 Layout 完成——本部件不认识 dock 体系。

#include "workbench/browser/part.h"
#include "workbench/common/contributions.h"
#include "workbench/browser/parts/compositeBar.h"

#include "platform/extensions/common/extensions.h"

#include <QColor>
#include <QHash>
#include <QPointer>
#include <QStringList>
#include <QWidget>

#include <functional>

class QVBoxLayout;
class QToolButton;

namespace ads {
class CDockWidget;
}

namespace nextpilot::plotscope::workbench {
struct IViewContainer;
class IViewsService;
class Layout;
class BrowserTitlebarPart;
class SidebarPart;
} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::base::CompositeBar;

// VS Code 式 Activity Bar 控件本体（基准 activitybarPart.ts 内的竖条与条目容器）。
//
// 条目容器归 CompositeBar（VSCode `compositebar.ts`）：本类只负责竖条外形、
// 设置入口与"把 dock 页签拖到图标上"的落点判定；切换侧栏/ribbon 由 ActivitybarPart 编排。
class ActivityBarCompositeBar final : public QWidget
{
    Q_OBJECT
public:
    explicit ActivityBarCompositeBar(QWidget *parent = nullptr);

    void setActivities(const QList<nextpilot::plotscope::workbench::IViewContainer> &activities);
    // 竖条底色：本部件自己持有并绘制（VSCode `activityBar.background`），
    // 不吃 palette(Window)——那会把活动栏染成编辑器色。
    void setBackgroundColor(const QColor &color);
    void setActiveActivity(const QString &id);
    QString activeActivity() const { return m_activeId; }
    QStringList activityIds() const;

    void setBadge(const QString &id, int count);
    int badge(const QString &id) const;
    QString activityAt(const QPoint &globalPos) const;

signals:
    void activityActivated(const QString &id);
    void settingsRequested();
    // 用户把视图页签拖到 Activity Bar：activityId 为空表示落在空白处，
    // 由外壳新建一个 Activity Bar 图标。
    void dockDropped(ads::CDockWidget *dock, const QString &activityId);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    QVBoxLayout *m_layout = nullptr;
    CompositeBar *m_bar = nullptr; // 条目容器（本类拥有）
    QToolButton *m_settings = nullptr;
    QString m_activeId;
    QPointer<ads::CDockWidget> m_dragDock;
    QPoint m_pressPos;
    bool m_dragging = false;
    QColor m_background; // activityBar.background；无效时退回 palette(Window)
};

// Activitybar 编排部件（VSCode `activitybarPart.ts` 的 `ActivitybarPart extends Part`）。
class ActivitybarPart : public Part
{
public:
    using ActivityActivatedHandler = std::function<void(const nextpilot::plotscope::workbench::IViewContainer &)>;

    ActivitybarPart();

    // 接管宿主的 ActivityBarCompositeBar（借用，由工作台层创建与销毁）。
    void attach(ActivityBarCompositeBar *bar);
    ActivityBarCompositeBar *bar() const { return m_bar; }

    // 工作台框架：ActivityBarCompositeBar | DockManager 的横向容器（借用，归属 QMainWindow）。
    void setShellFrame(QWidget *frame) { m_shellFrame = frame; }
    QWidget *shellFrame() const { return m_shellFrame; }

    // 视图读回服务（借用；空工作台为 nullptr）。Activity 声明从 containersIn("activitybar") 读。
    void setViewsService(nextpilot::plotscope::workbench::IViewsService *service) { m_views = service; }
    nextpilot::plotscope::workbench::IViewsService *viewsService() const { return m_views; }

    void setBadge(const QString &activityId, int count);
    int badge(const QString &activityId) const;
    QStringList activityIds() const;

    // 用户设置的 Activity 顺序（空 = 按声明顺序）。
    void setOrder(const QStringList &order) { m_order = order; }
    const QStringList &order() const { return m_order; }

    void setBarVisible(bool visible);
    bool barVisible() const { return m_visible; }

    // 视图归属：pageKey -> 用户拖到 Activity Bar 后的 activityId。
    void setViewActivity(const QString &pageKey, const QString &activityId)
    {
        m_viewActivity.insert(pageKey, activityId);
    }
    bool hasViewActivity(const QString &pageKey) const { return m_viewActivity.contains(pageKey); }
    QString viewActivity(const QString &pageKey) const { return m_viewActivity.value(pageKey); }

    const QString &activeActivity() const { return m_activeActivity; }
    void setActiveActivityId(const QString &activityId) { m_activeActivity = activityId; }

    // 部件协作：停靠体系（Layout）、左栏成员（SidebarPart）、顶部页签（BrowserTitlebarPart）。
    void attachWorkbench(Layout *layout, SidebarPart *sidebar, BrowserTitlebarPart *ribbon);

    // 声明读回：containersIn("activitybar") -> 入口最小面（IViewContainer）。
    QList<nextpilot::plotscope::workbench::IViewContainer> activities() const;
    nextpilot::plotscope::workbench::IViewContainer activitySpec(const QString &id) const;

    // 容器归属绑定（VSCode IViewContainerDescriptor 的附加面）：Ribbon 页、面板栈、
    // 中央编辑器引用不在 IViewContainer 里，由本部件按容器 id 向注册表读回（不缓存）。
    nextpilot::plotscope::workbench::IViewContainer activityBinding(const QString &id) const;

    // 重建 Activity Bar（声明/顺序变化后调用）：只同步视图显隐，不触发中央面板请求。
    void rebuild();
    // 激活是否同步切到该 Activity 声明的 ribbon 页。
    enum class RibbonSync
    {
        Yes,
        No
    };
    // 激活某个 Activity：切选中态、同步视图显隐、按 sync 决定是否切 ribbon 页、回传声明。
    bool activate(const QString &activityId, RibbonSync sync = RibbonSync::Yes);
    // 视图页归属的 Activity（用户 pin 优先，其次声明 panelTypes，兜底当前选中）。
    QString activityForPanel(const QString &pageKey) const;
    // 把该 Activity 的视图在当前所在位置聚焦/显隐。
    void syncViews(const QString &activityId);
    // Activity Bar 里把某个 dock 页签归入某 Activity（activityId 空则新建）。
    bool pinView(ads::CDockWidget *dock, const QString &activityId);
    // dock 配置：可关闭/可移动/可浮动。
    static void applyDockFeatures(ads::CDockWidget *dock);

    void setActivatedHandler(ActivityActivatedHandler handler) { m_activatedHandler = std::move(handler); }
    // Activity 点击后的声明回传（绑定器不认识具体面板类型，只把声明交回外壳）。
    void notifyActivated(const nextpilot::plotscope::workbench::IViewContainer &spec) const;

protected:
    QWidget *createContent(QWidget *parent) override;

private:
    QString pageKeyOf(ads::CDockWidget *dock) const;

    ActivityBarCompositeBar *m_bar = nullptr;
    Layout *m_layout = nullptr;              // 借用
    SidebarPart *m_sidebar = nullptr;        // 借用
    BrowserTitlebarPart *m_ribbon = nullptr; // 借用
    QWidget *m_shellFrame = nullptr;
    nextpilot::plotscope::workbench::IViewsService *m_views = nullptr; // 借用
    QStringList m_order;
    QHash<QString, QString> m_viewActivity;
    QString m_activeActivity;
    ActivityActivatedHandler m_activatedHandler;
    bool m_visible = true;
};

} // namespace nextpilot::plotscope::workbench
