#include "parts/panel/panelPart.h"

// ADS（vendored）：用相对路径引入，避开与工作台目录同名文件的歧义。
#include "../../../3rdparty/ads/src/DockAreaWidget.h"
#include "../../../3rdparty/ads/src/DockSplitter.h"
#include "../../../3rdparty/ads/src/DockWidget.h"

#include "workbench/common/views.h"

#include <QWidget>

namespace nextpilot::plotscope::workbench {

namespace {
namespace reg = nextpilot::plotscope::workbench;

// 面板上下限：120 是内容最小可见高度（Layout 给内容设的同值），200 是首次展开的默认高度。
constexpr int kPanelMinHeight = 120;
constexpr int kPanelDefaultHeight = 200;

// 把 splitter 的第 index 段设为 value，余量按原比例分摊给其它段。
void distributeSizes(QList<int> &sizes, int index, int value)
{
    int total = 0;
    for (int s : sizes)
        total += s;
    const int restOld = total - sizes.at(index);
    const int restNew = qMax(0, total - value);
    sizes[index] = value;
    for (int i = 0; i < sizes.size(); ++i)
        if (i != index)
            sizes[i] = restOld > 0 ? int(qRound(double(sizes.at(i)) * restNew / restOld)) : restNew;
}

bool areaVisible(ads::CDockWidget *dock)
{
    if (!dock)
        return false;
    if (ads::CDockAreaWidget *area = dock->dockAreaWidget())
        return area->isVisible();
    return dock->isVisible();
}
} // namespace

PanelPart::PanelPart() : Part(QStringLiteral("workbench.panel")) {}

void PanelPart::attach(DockLookup dockOf, DocksLookup docksOf)
{
    m_dockOf = std::move(dockOf);
    m_docksOf = std::move(docksOf);
}

bool PanelPart::bottomPanelVisible() const
{
    return areaVisible(m_dockOf ? m_dockOf(reg::ViewContainerLocation::Panel) : nullptr);
}

bool PanelPart::toggleBottomPanel() { return setBottomPanelVisible(!bottomPanelVisible()); }

bool PanelPart::setBottomPanelVisible(bool visible)
{
    ads::CDockWidget *dock = m_dockOf ? m_dockOf(reg::ViewContainerLocation::Panel) : nullptr;
    ads::CDockAreaWidget *area = dock ? dock->dockAreaWidget() : nullptr;
    if (!area)
        return false;
    if (!visible)
    {
        // 收起前记下真实高度（复原与持久化都以它为源）。
        if (area->height() >= kPanelMinHeight)
            m_lastHeight = area->height();
        area->setVisible(false);
        return true;
    }
    // 显示：先放开最小高度，再按记录/默认高度铺开。只翻可见性标志时，ADS 会把
    // 区域停在上一次被压扁的高度上，只剩页签条、内容区为 0。
    // 先设区域最小高度、再改 splitter 段尺寸：只改 splitter 时后续布局会按旧
    // 最小尺寸再压回去（实测还是只剩一条页签栏）。
    const int target = m_lastHeight >= kPanelMinHeight ? m_lastHeight : kPanelDefaultHeight;
    area->setMinimumHeight(target);
    area->setVisible(true);
    setPanelHeight(target);
    return true;
}

int PanelPart::panelHeight() const
{
    ads::CDockWidget *dock = m_dockOf ? m_dockOf(reg::ViewContainerLocation::Panel) : nullptr;
    ads::CDockAreaWidget *area = dock ? dock->dockAreaWidget() : nullptr;
    if (area && area->isVisible() && area->height() >= kPanelMinHeight)
        return area->height();
    return m_lastHeight;
}

void PanelPart::setPanelHeight(int height)
{
    ads::CDockWidget *dock = m_dockOf ? m_dockOf(reg::ViewContainerLocation::Panel) : nullptr;
    ads::CDockAreaWidget *area = dock ? dock->dockAreaWidget() : nullptr;
    ads::CDockSplitter *splitter = area ? area->parentSplitter() : nullptr;
    if (!splitter)
        return;
    const QList<int> sizes = splitter->sizes();
    if (sizes.size() < 2)
        return;
    const int index = splitter->indexOf(area);
    if (index < 0)
        return;
    int total = 0;
    for (int size : sizes)
        total += size;
    if (total < 400) // 窗口还没真正完成布局，别硬塞
        return;

    int wanted = height > 0 ? height : kPanelDefaultHeight;
    wanted = qBound(kPanelMinHeight, wanted, qMax(kPanelMinHeight, total - 300));
    QList<int> next = sizes;
    distributeSizes(next, index, wanted);
    splitter->setSizes(next);
    m_lastHeight = wanted;
}

QWidget *PanelPart::panelWidget(reg::ViewContainerLocation location) const
{
    ads::CDockWidget *dock = m_dockOf ? m_dockOf(location) : nullptr;
    return dock ? dock->widget() : nullptr;
}

QList<QWidget *> PanelPart::panelWidgets(reg::ViewContainerLocation location) const
{
    ads::CDockWidget *first = m_dockOf ? m_dockOf(location) : nullptr;
    if (!first)
        return {};
    QList<QWidget *> out;
    ads::CDockAreaWidget *area = first->dockAreaWidget();
    if (!area)
    {
        out.append(first->widget());
        return out;
    }
    for (ads::CDockWidget *dw : area->dockWidgets())
        out.append(dw->widget());
    return out;
}

QString PanelPart::panelTitle(reg::ViewContainerLocation location) const
{
    ads::CDockWidget *dock = m_dockOf ? m_dockOf(location) : nullptr;
    return dock ? dock->windowTitle() : QString();
}

QStringList PanelPart::panelTitles(reg::ViewContainerLocation location) const
{
    QStringList out;
    if (!m_docksOf)
        return out;
    for (ads::CDockWidget *dw : m_docksOf(location))
        out << dw->windowTitle();
    return out;
}

QString PanelPart::activePanelTitle(reg::ViewContainerLocation location) const
{
    if (!m_docksOf)
        return QString();
    const QList<ads::CDockWidget *> docks = m_docksOf(location);
    if (docks.isEmpty() || !docks.first())
        return QString();
    ads::CDockAreaWidget *area = docks.first()->dockAreaWidget();
    if (!area)
        return QString();
    ads::CDockWidget *cur = area->currentDockWidget();
    return cur ? cur->windowTitle() : QString();
}

QString PanelPart::visiblePanelTitle(reg::ViewContainerLocation location) const
{
    if (!m_docksOf)
        return QString();
    for (ads::CDockWidget *dw : m_docksOf(location))
    {
        if (!dw)
            continue;
        QWidget *content = dw->widget();
        if (content && content->isVisible())
            return dw->windowTitle();
    }
    return QString();
}

QStringList PanelPart::contentsOrder(reg::ViewContainerLocation location) const
{
    QStringList out;
    if (!m_docksOf)
        return out;
    const QList<ads::CDockWidget *> docks = m_docksOf(location);
    if (docks.isEmpty() || !docks.first())
        return out;
    ads::CDockAreaWidget *area = docks.first()->dockAreaWidget();
    if (!area)
        return out;
    for (int i = 0; i < area->dockWidgetsCount(); ++i)
    {
        ads::CDockWidget *dw = area->dockWidget(i);
        out << (dw ? dw->windowTitle() : QString());
    }
    return out;
}

QWidget *PanelPart::createContent(QWidget *parent)
{
    Q_UNUSED(parent);
    return nullptr;
}

} // namespace nextpilot::plotscope::workbench
