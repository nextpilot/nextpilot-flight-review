#include "parts/sidebar/sidebarPart.h"

// ADS（vendored）：用相对路径引入，避开与工作台目录同名文件的歧义。
#include "../../../3rdparty/ads/src/DockAreaWidget.h"
#include "../../../3rdparty/ads/src/DockSplitter.h"
#include "../../../3rdparty/ads/src/DockWidget.h"

#include "workbench/browser/layout.h"

#include "workbench/common/views.h"

#include <QWidget>

namespace nextpilot::plotscope::workbench {

namespace {
namespace reg = nextpilot::plotscope::workbench;
}

SidebarPart::SidebarPart() : Part(QStringLiteral("workbench.sidebar")) {}

void SidebarPart::attach(Layout *layout, DockLookup dockByKey, ActivityLookup activityFor)
{
    if (layout)
        m_layout = layout;
    m_dockByKey = std::move(dockByKey);
    m_activityFor = std::move(activityFor);
}

void SidebarPart::registerPage(const QString &pageKey) { m_model.addView(pageKey); }
void SidebarPart::unregisterPage(const QString &pageKey) { m_model.removeView(pageKey); }

QList<ads::CDockWidget *> SidebarPart::docks() const
{
    QList<ads::CDockWidget *> out;
    for (const QString &id : m_model.views())
        if (ads::CDockWidget *dock = m_dockByKey ? m_dockByKey(id) : nullptr)
            out.append(dock);
    return out;
}

void SidebarPart::setVisible(bool visible)
{
    if (m_visible == visible)
        return;
    if (!visible)
    {
        // 收起前记下真实宽度：复原时按这个值铺开，而不是退回首次启动默认值。
        const int current = width();
        if (current >= 170)
            m_lastWidth = current;
    }
    m_visible = visible;
    // 整栏显隐：逐 section 切显隐，section 不单独浮动。
    for (ads::CDockWidget *dock : docks())
        dock->toggleView(visible);
    // 只切 dock 显隐时，分隔器仍给该段留着最小宽度的空条（活动栏看上去没贴边，
    // 左侧残留一条空白与分隔线，issue [W4]）。收起/展开都要动分隔器几何。
    if (visible)
        expandSplitter();
    else
        collapseSplitter();
}

void SidebarPart::collapseSplitter()
{
    for (ads::CDockWidget *dock : docks())
    {
        ads::CDockAreaWidget *area = dock->dockAreaWidget();
        ads::CDockSplitter *splitter = area ? area->parentSplitter() : nullptr;
        if (!splitter)
            continue;
        const QList<int> sizes = splitter->sizes();
        if (sizes.size() < 2)
            return;
        const int index = splitter->indexOf(area);
        if (index < 0)
            return;

        int total = 0;
        for (int size : sizes)
            total += size;
        // 不先放开最小宽度，会被 170 的下限顶住，收起后仍留空条。
        area->setMinimumWidth(0);
        QList<int> wanted = sizes;
        const int restOld = total - sizes.at(index);
        wanted[index] = 0;
        for (int i = 0; i < wanted.size(); ++i)
            if (i != index)
                wanted[i] = restOld > 0 ? int(qRound(double(sizes.at(i)) * total / restOld)) : total;
        splitter->setSizes(wanted);
        return;
    }
}

void SidebarPart::expandSplitter()
{
    for (ads::CDockWidget *dock : docks())
    {
        ads::CDockAreaWidget *area = dock->dockAreaWidget();
        if (!area || !area->parentSplitter())
            continue;
        area->setMinimumWidth(170);
        area->setMaximumWidth(360);
        break;
    }
    setWidth(m_lastWidth);
}

bool SidebarPart::toggle()
{
    setVisible(!m_visible);
    return m_visible;
}

int SidebarPart::width() const
{
    for (ads::CDockWidget *dock : docks())
        if (dock->dockAreaWidget())
            return dock->dockAreaWidget()->width();
    return m_layout ? m_layout->regionSize(reg::ViewContainerLocation::Sidebar).width : 240;
}

void SidebarPart::setWidth(int width)
{
    // 侧栏宽度属于 dock 区域，不属于资源管理器内容：先把 dock 分栏拉到位，
    // 视图内容再自然充满整个 dock，不能靠给内容设 maxWidth 留出一条灰边。
    // 240 是首次启动默认值，不是上限：用户可在 170–360 内拖拽。
    const int target = qBound(170, width, 360);
    if (m_layout)
        m_layout->setRegionSize(reg::ViewContainerLocation::Sidebar, IDimension{target, 0});

    for (ads::CDockWidget *dock : docks())
    {
        ads::CDockAreaWidget *area = dock->dockAreaWidget();
        ads::CDockSplitter *splitter = area ? area->parentSplitter() : nullptr;
        if (!splitter)
            continue;
        // 拖拽时也守住 170–360：只靠 setWidth 的启动恢复挡不住 splitter 拖动。
        area->setMinimumWidth(170);
        area->setMaximumWidth(360);
        QList<int> sizes = splitter->sizes();
        if (sizes.size() < 2)
            continue;
        const int index = splitter->indexOf(area);
        if (index < 0)
            continue;

        int total = 0;
        for (int size : sizes)
            total += size;
        const int widthLimit = qMax(170, total - 480);
        const int sideWidth = qMin(target, widthLimit);
        QList<int> wanted = sizes;
        wanted[index] = sideWidth;
        const int restOld = total - sizes.at(index);
        const int restNew = total - sideWidth;
        for (int i = 0; i < wanted.size(); ++i)
            if (i != index)
                wanted[i] = restOld > 0 ? int(qRound(double(sizes.at(i)) * restNew / restOld)) : restNew;
        splitter->setSizes(wanted);
        return;
    }
}

QWidget *SidebarPart::sectionWidget(const QString &id) const
{
    ads::CDockWidget *dock = m_dockByKey ? m_dockByKey(id) : nullptr;
    return dock ? dock->widget() : nullptr;
}

QString SidebarPart::sectionActivity(const QString &id) const
{
    return isLeftPage(id) && m_activityFor ? m_activityFor(id) : QString();
}

void SidebarPart::setCollapsed(const QString &id, bool collapsed) { m_model.setCollapsed(id, collapsed); }

bool SidebarPart::setSectionExpanded(const QString &id, bool expanded)
{
    ads::CDockWidget *dock = m_dockByKey ? m_dockByKey(id) : nullptr;
    if (!dock || !isLeftPage(id))
        return false;
    setCollapsed(id, !expanded);
    dock->toggleView(expanded);
    return true;
}

bool SidebarPart::isSectionExpanded(const QString &id) const
{
    return bool(m_dockByKey) && m_dockByKey(id) != nullptr && !m_model.isCollapsed(id);
}

QWidget *SidebarPart::createContent(QWidget *parent)
{
    Q_UNUSED(parent);
    return nullptr;
}

} // namespace nextpilot::plotscope::workbench
