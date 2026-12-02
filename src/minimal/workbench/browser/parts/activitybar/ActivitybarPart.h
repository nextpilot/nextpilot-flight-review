#pragma once

#include "Part.h"
#include "workbench/common/contributions/ContributionParser.h"

#include <QHash>
#include <QStringList>

#include <functional>

class QWidget;

namespace ads {
class CDockWidget;
}

namespace nextpilot::plotscope::workbench {
struct ActivityItem;
}

namespace nextpilot::plotscope::workbench {
class IViewsService;
}

namespace nextpilot::plotscope::workbench {

class ActivityBar;
class Layout;
class TitlebarPart;
class SidebarPart;

// Activitybar 部件（VSCode `src/vs/workbench/browser/parts/activitybar/activitybarPart.ts`）。
//
// 持 Activity Bar 控件、工作台框架、可见/顺序/徽标读数，以及视图归属与激活态；
// dock 同步仍由 Layout 完成——本部件不认识 dock 体系。
class ActivitybarPart : public Part
{
public:
    using ActivityActivatedHandler = std::function<void(const nextpilot::plotscope::workbench::ActivityItem &)>;

    ActivitybarPart();

    // 接管宿主的 ActivityBar（借用，由工作台层创建与销毁）。
    void attach(ActivityBar *bar);
    ActivityBar *bar() const { return m_bar; }

    // 工作台框架：ActivityBar | DockManager 的横向容器（借用，归属 QMainWindow）。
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

    // 部件协作：停靠体系（Layout）、左栏成员（SidebarPart）、顶部页签（TitlebarPart）。
    void attachWorkbench(Layout *layout, SidebarPart *sidebar, TitlebarPart *ribbon);

    // 声明读回：containersIn("activitybar") -> 入口最小面（ActivityItem）。
    QList<nextpilot::plotscope::workbench::ActivityItem> activities() const;
    nextpilot::plotscope::workbench::ActivityItem activitySpec(const QString &id) const;

    // 容器归属绑定（VSCode IViewContainerDescriptor 的附加面）：Ribbon 页、面板栈、
    // 中央编辑器引用不在 ActivityItem 里，由本部件按容器 id 向注册表读回（不缓存）。
    nextpilot::plotscope::workbench::ContributedViewContainer activityBinding(const QString &id) const;

    // 重建 Activity Bar（声明/顺序变化后调用）：只同步视图显隐，不触发中央面板请求。
    void rebuild();
    // 激活某个 Activity：切选中态、同步视图显隐、切 ribbon 页、回传声明。
    bool activate(const QString &activityId);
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
    void notifyActivated(const nextpilot::plotscope::workbench::ActivityItem &spec) const;

protected:
    QWidget *createContent(QWidget *parent) override;

private:
    QString pageKeyOf(ads::CDockWidget *dock) const;

    ActivityBar *m_bar = nullptr;
    Layout *m_layout = nullptr;       // 借用
    SidebarPart *m_sidebar = nullptr; // 借用
    TitlebarPart *m_ribbon = nullptr; // 借用
    QWidget *m_shellFrame = nullptr;
    nextpilot::plotscope::workbench::IViewsService *m_views = nullptr; // 借用
    QStringList m_order;
    QHash<QString, QString> m_viewActivity;
    QString m_activeActivity;
    ActivityActivatedHandler m_activatedHandler;
    bool m_visible = true;
};

} // namespace nextpilot::plotscope::workbench
