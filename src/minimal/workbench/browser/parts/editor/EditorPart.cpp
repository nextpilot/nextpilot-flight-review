#include "parts/editor/EditorPart.h"

// ADS（vendored）：用相对路径引入，避开与工作台目录同名文件的歧义。
#include "../../../3rdparty/ads/src/DockAreaWidget.h"
#include "../../../3rdparty/ads/src/DockManager.h"
#include "../../../3rdparty/ads/src/DockWidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QTabWidget>
#include <QWidget>

namespace nextpilot::plotscope::workbench {

namespace {
const QString kEditorDockObjectName = QStringLiteral("ps.dock.editor");
const QString kCentralTabObjectPrefix = QStringLiteral("ps.dock.central.tab.");
const QString kPlaceholderText = QStringLiteral("暂无打开的视图");
constexpr int kEditorMinWidth = 320;
constexpr int kEditorMinHeight = 300;
} // namespace

EditorPart::EditorPart() : Part(QStringLiteral("workbench.editor")) {}

void EditorPart::attach(ads::CDockManager *dock)
{
    if (dock)
        m_dock = dock;
}

QWidget *EditorPart::placeholderWidget()
{
    auto *placeholder = new QLabel(kPlaceholderText);
    placeholder->setAlignment(Qt::AlignCenter);
    placeholder->setObjectName(QStringLiteral("ps.editor.placeholder"));
    auto *layout = new QHBoxLayout(placeholder);
    layout->setContentsMargins(24, 24, 24, 24);
    return placeholder;
}

ads::CDockWidget *EditorPart::newDock(QWidget *content, const QString &title, const QIcon &icon, bool closable)
{
    auto *dock = new ads::CDockWidget(m_dock, title.isEmpty() ? QStringLiteral("视图") : title);
    dock->setObjectName(kCentralTabObjectPrefix + QString::number(m_seq++));
    if (!icon.isNull())
        dock->setIcon(icon);
    content->setMinimumWidth(kEditorMinWidth);
    content->setMinimumHeight(kEditorMinHeight);
    dock->setWidget(content);
    dock->setMinimumWidth(kEditorMinWidth);
    dock->setMinimumHeight(kEditorMinHeight);
    // 页签可拖到中央区其它组；不许停靠到侧边栏，也不许变成浮窗。
    // DeleteOnClose：ADS 默认的"关闭"只把页签隐藏、仍留在 area 里，
    // 那样空组永远判不空、组内页签数也虚高；中央区页签关掉就该销毁。
    dock->setFeature(ads::CDockWidget::DockWidgetClosable, closable);
    dock->setFeature(ads::CDockWidget::DockWidgetDeleteOnClose, closable);
    dock->setFeature(ads::CDockWidget::DockWidgetMovable, true);
    dock->setFeature(ads::CDockWidget::DockWidgetFloatable, false);
    return dock;
}

void EditorPart::installFirstGroup()
{
    QWidget *content = m_content ? m_content : placeholderWidget();
    m_editorDock = new ads::CDockWidget(m_dock, QStringLiteral("主视图"));
    m_editorDock->setObjectName(kEditorDockObjectName);
    content->setMinimumWidth(kEditorMinWidth);
    // 编辑器区高度下限：底部面板可拖高，但不能把画布挤成一条缝。
    content->setMinimumHeight(kEditorMinHeight);
    m_editorDock->setWidget(content);
    m_editorDock->setMinimumWidth(kEditorMinWidth);
    m_editorDock->setMinimumHeight(kEditorMinHeight);
    m_editorDock->setFeature(ads::CDockWidget::DockWidgetClosable, false);
    m_editorDock->setFeature(ads::CDockWidget::DockWidgetMovable, m_content != nullptr);
    m_editorDock->setFeature(ads::CDockWidget::DockWidgetFloatable, false);

    // 用 addDockWidget(CenterDockWidgetArea) 而不是 setCentralWidget()：后者会把
    // 中央控件排除在普通 dock 体系之外，与"画布区是一个可停靠区域"的语义不符。
    if (auto *area = m_dock->addDockWidget(ads::CenterDockWidgetArea, m_editorDock))
    {
        area->setDockAreaFlag(ads::CDockAreaWidget::HideSingleWidgetTitleBar, true);
        // 中央区页签只允许拖到其它中央组；侧边栏与浮窗一律拦回。
        area->setAllowedAreas(ads::CenterDockWidgetArea);
        adoptGroup(area, m_editorDock, m_content == nullptr);
    }
}

void EditorPart::install()
{
    if (!m_dock || m_installed)
        return;

    // 内容此刻可能还没到（画布模块可能尚未 attach）：先用空态占位占住中央位置，
    // 保证后续所有侧边 dock 都排在它之后。内容到达后由 setContent() 取走并销毁。
    installFirstGroup();

    if (m_dock)
    {
        QObject::connect(m_dock, &ads::CDockManager::focusedDockWidgetChanged, m_dock,
                         [this](ads::CDockWidget *, ads::CDockWidget *now) { syncActiveGroup(now); });
    }
    m_installed = true;
}

void EditorPart::adoptGroup(ads::CDockAreaWidget *area, ads::CDockWidget *home, bool empty)
{
    EditorGroup group;
    group.id = m_groupSeq++;
    group.area = area;
    group.home = home;
    group.empty = empty;
    m_groups.append(group);

    // 组内切页签也要把该组置为激活组：focusedDockWidgetChanged 只在焦点换到别的
    // dock 时触发，同一组内点另一个页签不一定改变焦点，靠这个信号兜住。
    if (area)
    {
        const int groupId = group.id;
        QObject::connect(area, &ads::CDockAreaWidget::currentChanged, area, [this, groupId](int) {
            for (int i = 0; i < m_groups.size(); ++i)
            {
                if (m_groups[i].id == groupId)
                {
                    m_activeGroup = i;
                    return;
                }
            }
        });
    }
}

int EditorPart::groupIndexOfContent(QWidget *content) const
{
    if (!content)
        return -1;
    for (int i = 0; i < m_groups.size(); ++i)
    {
        for (QWidget *widget : groupWidgets(m_groups[i]))
        {
            if (widget && (widget == content || widget->isAncestorOf(content)))
                return i;
        }
    }
    return -1;
}

bool EditorPart::activateGroupOf(QWidget *content)
{
    const int index = groupIndexOfContent(content);
    if (index < 0 || index >= m_groups.size())
        return false;
    EditorGroup &group = m_groups[index];
    ads::CDockAreaWidget *area = group.area.data();
    if (!area)
        return false;
    const QList<ads::CDockWidget *> docks = area->dockWidgets();
    for (int at = 0; at < docks.size(); ++at)
    {
        ads::CDockWidget *dock = docks.at(at);
        QWidget *widget = dock ? dock->widget() : nullptr;
        if (!widget || (widget != content && !widget->isAncestorOf(content)))
            continue;
        area->setCurrentIndex(at);
        break;
    }
    m_activeGroup = index;
    return true;
}

ads::CDockWidget *EditorPart::setContent(QWidget *content, const QString &title, const QIcon &icon, int groupIndex)
{
    if (!content || !m_dock)
        return nullptr;
    install();
    if (m_groups.isEmpty())
        return nullptr;

    const int index = (groupIndex < 0 || groupIndex >= m_groups.size()) ? m_activeGroup : groupIndex;
    EditorGroup &group = m_groups[index];
    if (!group.area || !group.home)
        return nullptr;

    if (group.empty)
    {
        // 组内首个内容：把占位换成本体，页签沿用占位那一个。
        ads::CDockWidget *dock = group.home;
        if (QWidget *placeholder = dock->takeWidget())
            placeholder->deleteLater();
        dock->setWindowTitle(title.isEmpty() ? QStringLiteral("主视图") : title);
        if (!icon.isNull())
            dock->setIcon(icon);
        content->setMinimumWidth(kEditorMinWidth);
        content->setMinimumHeight(kEditorMinHeight);
        dock->setWidget(content);
        // 首组首个内容（画布）是主体，不参与关闭；分裂组里的首内容与普通页签同权。
        dock->setFeature(ads::CDockWidget::DockWidgetClosable, index != 0);
        // 分裂组里的首个内容与普通页签同权：关掉即销毁，组随之回收。
        dock->setFeature(ads::CDockWidget::DockWidgetDeleteOnClose, index != 0);
        dock->setFeature(ads::CDockWidget::DockWidgetMovable, true);
        group.empty = false;
        if (index == 0)
            m_content = content;
        // 组内首个内容同样要监听关闭：分裂组的唯一页签关掉后，整组要回收。
        watchTabClose(dock);
        return dock;
    }

    ads::CDockWidget *dock = newDock(content, title, icon, true);
    if (auto *area = group.area.data())
        m_dock->addDockWidgetTabToArea(dock, area);
    watchTabClose(dock);
    return dock;
}

bool EditorPart::splitGroup()
{
    if (!m_dock || !m_installed || m_groups.isEmpty())
        return false;
    const EditorGroup &active = m_groups[m_activeGroup];
    auto *area = active.area ? active.area.data() : (m_editorDock ? m_editorDock->dockAreaWidget() : nullptr);
    if (!area)
        return false;

    // 新组先用占位占住 area；内容到达后由 setContent 取走。
    auto *dock = newDock(placeholderWidget(), QStringLiteral("主视图"), QIcon(), false);
    dock->setFeature(ads::CDockWidget::DockWidgetMovable, false);
    auto *newArea = m_dock->addDockWidget(ads::RightDockWidgetArea, dock, area);
    if (!newArea)
    {
        dock->deleteLater();
        return false;
    }
    newArea->setDockAreaFlag(ads::CDockAreaWidget::HideSingleWidgetTitleBar, true);
    newArea->setAllowedAreas(ads::CenterDockWidgetArea);
    adoptGroup(newArea, dock, true);
    m_activeGroup = int(m_groups.size()) - 1;
    return true;
}

bool EditorPart::setActiveGroup(int index)
{
    if (index < 0 || index >= m_groups.size())
        return false;
    if (auto *area = m_groups[index].area.data())
    {
        if (auto *current = area->currentDockWidget())
        {
            const int at = area->dockWidgets().indexOf(current);
            if (at >= 0)
                area->setCurrentIndex(at);
        }
    }
    m_activeGroup = index;
    return true;
}

void EditorPart::syncActiveGroup(ads::CDockWidget *dock)
{
    if (!dock)
        return;
    const int index = groupIndexOf(dock->dockAreaWidget());
    if (index >= 0)
        m_activeGroup = index;
}

int EditorPart::groupIndexOf(const ads::CDockAreaWidget *area) const
{
    if (!area)
        return -1;
    for (int i = 0; i < m_groups.size(); ++i)
        if (m_groups[i].area == area)
            return i;
    return -1;
}

void EditorPart::watchTabClose(ads::CDockWidget *dock)
{
    if (!dock)
        return;
    const QPointer<ads::CDockAreaWidget> area = dock->dockAreaWidget();
    // 按组 id 回收：停靠区可能已被 ADS 销毁，不能靠 area 指针反查。
    int groupId = -1;
    for (const EditorGroup &group : m_groups)
        if (group.area == area)
            groupId = group.id;
    if (groupId < 0)
        return;
    QObject::connect(dock, &ads::CDockWidget::closed, dock, [this, area, groupId]() {
        if (area && !area->dockWidgets().isEmpty())
            return;
        dropGroupById(groupId);
    });
}

void EditorPart::dropGroupById(int id)
{
    int index = -1;
    for (int i = 0; i < m_groups.size(); ++i)
        if (m_groups[i].id == id)
            index = i;
    if (index < 0)
        return;
    // 首个组建出后常驻：内容关空时保留停靠区，不从组列表移除。
    if (index == 0)
        return;
    m_groups.removeAt(index);
    if (m_activeGroup >= m_groups.size())
        m_activeGroup = int(m_groups.size()) - 1;
    if (m_activeGroup < 0)
        m_activeGroup = 0;
}

QList<QWidget *> EditorPart::groupWidgets(const EditorGroup &group) const
{
    QList<QWidget *> out;
    if (!group.area || group.empty)
        return out;
    for (ads::CDockWidget *dock : group.area->dockWidgets())
    {
        if (!dock)
            continue;
        if (QWidget *content = dock->widget())
            out.append(content);
    }
    return out;
}

QList<QWidget *> EditorPart::widgets() const
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return {};
    return groupWidgets(m_groups[m_activeGroup]);
}

QStringList EditorPart::titles() const
{
    QStringList out;
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return out;
    const EditorGroup &group = m_groups[m_activeGroup];
    if (!group.area || group.empty)
        return out;
    for (ads::CDockWidget *dock : group.area->dockWidgets())
        if (dock)
            out.append(dock->windowTitle());
    return out;
}

int EditorPart::currentIndex() const
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return -1;
    const EditorGroup &group = m_groups[m_activeGroup];
    if (!group.area)
        return -1;
    return group.area->currentIndex();
}

bool EditorPart::activateIndex(int index)
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return false;
    const EditorGroup &group = m_groups[m_activeGroup];
    if (!group.area)
        return false;
    if (index < 0 || index >= group.area->dockWidgets().size())
        return false;
    group.area->setCurrentIndex(index);
    return true;
}

QString EditorPart::currentTitle() const
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return QString();
    const EditorGroup &group = m_groups[m_activeGroup];
    if (!group.area)
        return QString();
    ads::CDockWidget *current = group.area->currentDockWidget();
    return current ? current->windowTitle() : QString();
}

bool EditorPart::hasClosableTab() const
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return false;
    const EditorGroup &group = m_groups[m_activeGroup];
    if (!group.area)
        return false;
    ads::CDockWidget *current = group.area->currentDockWidget();
    return current && current->features().testFlag(ads::CDockWidget::DockWidgetClosable);
}

bool EditorPart::isMultiTabAtFocus(QWidget *focus) const
{
    // 不能只以 content() 为边界：它只记住首组首个内容（画布）。后到的页签在
    // 兄弟页签或其它组里，content->isAncestorOf(focus) 恒为 false。
    // 遍历全部组的内容，先找到焦点所属页签，再沿父链找它内层的页签栏。
    if (!focus)
        return false;
    for (const EditorGroup &group : m_groups)
    {
        for (QWidget *content : groupWidgets(group))
        {
            if (!content || (content != focus && !content->isAncestorOf(focus)))
                continue;
            for (QWidget *w = focus; w; w = w->parentWidget())
            {
                if (auto *tabs = qobject_cast<QTabWidget *>(w))
                    return tabs->count() > 1;
                if (w == content)
                    break;
            }
        }
    }
    return false;
}

bool EditorPart::containsFocus(QWidget *focus) const
{
    if (!focus)
        return false;
    for (const EditorGroup &group : m_groups)
        for (QWidget *content : groupWidgets(group))
            if (content && (content == focus || content->isAncestorOf(focus)))
                return true;
    return false;
}

bool EditorPart::closeCurrent()
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return false;
    const EditorGroup &group = m_groups[m_activeGroup];
    if (!group.area)
        return false;
    ads::CDockWidget *current = group.area->currentDockWidget();
    if (!current || !current->features().testFlag(ads::CDockWidget::DockWidgetClosable))
        return false;
    current->closeDockWidget();
    return true;
}

QWidget *EditorPart::createContent(QWidget *parent)
{
    Q_UNUSED(parent);
    return m_content;
}

} // namespace nextpilot::plotscope::workbench
