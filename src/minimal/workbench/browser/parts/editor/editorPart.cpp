#include "parts/editor/editorPart.h"

// ADS（vendored）：用相对路径引入，避开与工作台目录同名文件的歧义。
#include "../../../3rdparty/ads/src/DockAreaTabBar.h"
#include "../../../3rdparty/ads/src/DockAreaTitleBar.h"
#include "../../../3rdparty/ads/src/DockAreaWidget.h"
#include "../../../3rdparty/ads/src/DockContainerWidget.h"
#include "../../../3rdparty/ads/src/DockManager.h"
#include "../../../3rdparty/ads/src/DockWidget.h"

#include <QApplication>
#include <QAction>
#include <QDebug>
#include <QIcon>
#include <functional>
#include <QDir>
#include <QFile>
#include <QMouseEvent>
#include <QObject>
#include <QPointer>
#include <QTextStream>
#include <QHBoxLayout>
#include <QLabel>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QWidget>

#include "workbench/browser/parts/editor/breadcrumbsControl.h"
#include "platform/configuration/common/configuration.h"
#include "platform/theme/common/themeService.h"

#include <QColor>
#include <QVBoxLayout>
#include "editor/browser/services/codeEditorService.h"

namespace {
// ADS tabBar 没有双击信号；装一个事件过滤器捕获 MouseButtonDblClick，
// 命中页签后把索引交给回调（对位基准 multiEditorTabsControl.ts:1261 的双击分发）。
// EditorPart 不是 QObject，过滤器以 tabBar 为父对象，随 tabBar 析构自动回收。
class TabDoubleClickFilter final : public QObject
{
public:
    explicit TabDoubleClickFilter(std::function<void(int)> handler, QObject *parent)
        : QObject(parent), m_handler(std::move(handler))
    {
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() != QEvent::MouseButtonDblClick)
            return false;
        auto *bar = qobject_cast<ads::CDockAreaTabBar *>(watched);
        if (!bar)
            return false;
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton)
            return false;
        const int index = bar->tabAt(mouse->position().toPoint());
        if (index >= 0 && m_handler)
            m_handler(index);
        // 不拦截：让 ADS 照常处理双击（激活页签等），本过滤器只附加语义。
        return false;
    }

private:
    std::function<void(int)> m_handler;
};
} // namespace

namespace nextpilot::plotscope::workbench {

namespace {
const QString kEditorDockObjectName = QStringLiteral("ps.dock.editor");
const QString kCentralTabObjectPrefix = QStringLiteral("ps.dock.central.tab.");
// 空组水印页签（基准：空组的容器）。按设计约定取固定前缀 `ps.dock.editor.watermark`：
// 首组用裸前缀，其余组追加序号保证 ADS 快照里的键唯一。
// 用 `constexpr char[]` 而不是 `const QString = QStringLiteral(...)`：QString 的构造在静态
// 初始化期可能抛异常（clang-tidy bugprone-throwing-static-initialization），字面量数组不会。
constexpr char kWatermarkDockObjectName[] = "ps.dock.editor.watermark";

// 中央编辑器区的页签名判定：真实编辑器页签（`ps.dock.editor` / `ps.dock.central.tab.N`）
// 与水印页签（`ps.dock.editor.watermark[.N]`）都算中央区，布局恢复与兜底据此寻址。
bool isCentralDockName(const QString &name)
{
    return name == kEditorDockObjectName || name.startsWith(QLatin1String(kWatermarkDockObjectName)) ||
           name.startsWith(kCentralTabObjectPrefix);
}
// 空组水印页签的窗口标题：基准的空组不渲染页签条（`.tabs.hidden`），标题只在 ADS
// 内部（浮动窗标题、工具提示）可见，取中性的部件名。同样是字面量数组，避免静态初始化抛异常；
// 标题含中文，取用时显式 `QString::fromUtf8`。
constexpr char kEditorPartTitle[] = "编辑器";
// F9 页签脏角标：ADS tab 无独立 dirty 槽（第三方底座），在标题文本尾部追加可见圆点，
// 对位 VSCode multiEditorTabsControl 给 dirty tab 加圆点的语义。原值存 dock property，
// titles()/currentTitle() 读回时剥离，避免污染 contextKey / 快速访问标题。
const QString kDirtyMark = QStringLiteral(" ●");
const char kDirtyBaseTitleProp[] = "ps.editor.dirtyBaseTitle";
// 读回标题时剥掉脏标记，保持 contextKey / 快速访问拿到干净文件名。
QString cleanTabTitle(const QString &title)
{
    return title.endsWith(kDirtyMark) ? title.chopped(kDirtyMark.size()) : title;
}
constexpr int kEditorMinWidth = 320;
constexpr int kEditorMinHeight = 300;

// 编辑器组的页签条显隐：空组不渲染页签条（对位基准 `.tabs.hidden`），有内容才显示。
// 1TO1-EXEMPT:WatermarkTitleBarToggle（基准靠 CSS 切换，ADS 需要一次真实旗标变化才重算）。
// ADS 的 setDockAreaFlag 只在旗标值真正变化时才重算标题栏（setDockAreaFlags 比
// ChangedFlags），而新建 area 的默认值本身就是 HideSingleWidgetTitleBar=true ——
// 首组再设同值不会触发重算，标题栏会一直留在屏上。这里先置反再置回，借一次真实变化
// 逼 ADS 重算（updateTitleBarVisibility 是 protected，没有更直接的口子；两次调用在同一
// 事件循环内，不会真的闪一次）。
void syncTitleBarVisibility(ads::CDockAreaWidget *area, bool empty)
{
    if (!area)
        return;
    area->setDockAreaFlag(ads::CDockAreaWidget::HideSingleWidgetTitleBar, !empty);
    area->setDockAreaFlag(ads::CDockAreaWidget::HideSingleWidgetTitleBar, empty);
}
} // namespace

EditorPart::EditorPart() : Part(QStringLiteral("workbench.editor")) {}

EditorPart::~EditorPart()
{
    for (const QMetaObject::Connection &connection : m_connections)
        QObject::disconnect(connection);
}

void EditorPart::attach(ads::CDockManager *dock)
{
    if (dock)
        m_dock = dock;
}

EditorGroupWatermark *EditorPart::watermarkWidget()
{
    // 对位 VSCode EditorGroupWatermark（editorGroupWatermark.ts）：空组中央显示字标 +
    // 快捷键条目，不再是"欢迎"页签——基准里 Welcome 只是 startupEditor 打开的普通可关
    // 编辑器，关掉最后一个编辑器后组变成空组、页签条隐藏、露出水印。
    auto *watermark = new EditorGroupWatermark;
    watermark->setEntries(m_watermarkEntries);
    watermark->setCommandHandler(m_watermarkCommandHandler);
    watermark->setCompact(m_groups.size() > 1);
    watermark->setScheme(m_watermarkScheme);
    return watermark;
}

ads::CDockWidget *EditorPart::newWatermarkDock(bool primary)
{
    EditorGroupWatermark *content = watermarkWidget();
    content->setMinimumWidth(kEditorMinWidth);
    content->setMinimumHeight(kEditorMinHeight);
    auto *dock = new ads::CDockWidget(m_dock, QString::fromUtf8(kEditorPartTitle));
    dock->setObjectName(primary ? QString::fromLatin1(kWatermarkDockObjectName)
                                : QString::fromLatin1(kWatermarkDockObjectName) + QStringLiteral(".") +
                                      QString::number(m_seq++));
    dock->setWidget(content);
    dock->setMinimumWidth(kEditorMinWidth);
    dock->setMinimumHeight(kEditorMinHeight);
    // 1TO1-EXEMPT:EditorGroupWatermarkDock（基准水印是空组容器内的 div，ADS 无容器概念）。
    // 空组的水印页签是"组的容器"：任何一条特性被打开都会让空组消失，或把中央区收进
    // 自动隐藏容器，布局随即重排。也刻意不挂 titleBarActions —— ADS 的
    // CDockAreaWidget::updateTitleBarVisibility 只在"单页签且无 titleBarActions"时隐藏
    // 整条标题栏，这正是空组不渲染页签条（基准 `.tabs.hidden`）的实现抓手。
    dock->setFeature(ads::CDockWidget::DockWidgetClosable, false);
    dock->setFeature(ads::CDockWidget::DockWidgetMovable, false);
    dock->setFeature(ads::CDockWidget::DockWidgetFloatable, false);
    // 不许钉住（ADS 的 Pinnable 默认开，按钮就是标题栏那个"钉住"图标）：一钉就把中央区
    // 收进自动隐藏容器，区域停靠区随之重排，左侧/底部出现空白区。
    dock->setFeature(ads::CDockWidget::DockWidgetPinnable, false);
    // 明确清空标题栏动作：ADS 的标题栏显隐判据里"titleBarActions 为空"是必要条件。
    dock->setTitleBarActions({});
    return dock;
}

void EditorPart::syncWatermarks()
{
    const bool compact = m_groups.size() > 1;
    for (const EditorGroupView &group : m_groups)
    {
        ads::CDockAreaWidget *area = group.area.data();
        if (!area)
            continue;
        for (ads::CDockWidget *dock : area->dockWidgets())
        {
            auto *watermark = dock ? qobject_cast<EditorGroupWatermark *>(dock->widget()) : nullptr;
            if (!watermark)
                continue;
            watermark->setEntries(m_watermarkEntries);
            watermark->setCommandHandler(m_watermarkCommandHandler);
            watermark->setCompact(compact);
            watermark->setScheme(m_watermarkScheme);
        }
    }
}

void EditorPart::setBreadcrumbServices(IConfigurationService *configuration, IThemeService *theme,
                                       ::nextpilot::plotscope::editor::OutlineModelService *outlineService,
                                       ::nextpilot::plotscope::quickinput::IQuickInputService *quickInput)
{
    m_configuration = configuration;
    m_outlineModelService = outlineService;
    m_quickInput = quickInput;
    if (m_theme == theme)
        return;
    if (m_themeConnection)
        QObject::disconnect(m_themeConnection);
    m_themeConnection = QMetaObject::Connection();
    m_theme = theme;
    if (!m_theme)
        return;
    // 主题切换：已建的控制条按 breadcrumb.* token 重取色（对位 registerThemingParticipant）。
    m_themeConnection = m_theme->onDidChangeTheme([this](const QString &) {
        for (const QPointer<BreadcrumbsControlFactory> &factory : m_breadcrumbsByHost)
        {
            if (factory && factory->control())
                factory->control()->refreshTheme();
        }
    });
}

QWidget *EditorPart::hostForContent(QWidget *content) const
{
    if (!content)
        return nullptr;
    const auto it = m_hostByContent.constFind(content);
    return it == m_hostByContent.constEnd() ? content : it.value();
}

QWidget *EditorPart::contentFor(QWidget *widget) const
{
    if (!widget)
        return nullptr;
    const auto known = m_contentByHost.constFind(widget);
    return known == m_contentByHost.constEnd() ? widget : known.value();
}

QWidget *EditorPart::wrapWithBreadcrumbs(QWidget *content)
{
    if (!content)
        return nullptr;
    const auto known = m_hostByContent.constFind(content);
    if (known != m_hostByContent.constEnd())
        return known.value();
    // 只有代码编辑器内容需要面包屑；其它内容（设置页、欢迎页等）原样返回。
    auto *editor = qobject_cast<editor::ICodeEditor *>(content);
    if (!editor || !m_configuration)
        return content;

    auto *host = new QWidget();
    auto *layout = new QVBoxLayout(host);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    // 面包屑槽位：不显示时高度 0，显示时 22，由 control 自己切换（对位 HEIGHT）。
    auto *slot = new QWidget(host);
    slot->setFixedHeight(0);
    slot->setVisible(false);
    layout->addWidget(slot);
    layout->addWidget(content, 1);

    BreadcrumbsControl::ColorProvider provider = [this](const QString &token) {
        return m_theme ? m_theme->color(token) : QColor();
    };
    auto *factory =
        new BreadcrumbsControlFactory(slot, editor, m_outlineModelService, m_configuration, provider, m_quickInput);
    // 编辑器状态变化（光标行等）后重算面包屑：control 自己取数，编辑器不参与呈现。
    m_connections.append(
        QObject::connect(dynamic_cast<QObject *>(editor), SIGNAL(statusChanged()), factory, SLOT(update())));

    m_contentByHost.insert(host, content);
    m_hostByContent.insert(content, host);
    m_breadcrumbsByHost.insert(host, factory);
    return host;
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
    // 页签可拖到中央区其它组，也可浮出来成独立窗口（对位 VSCode 标签页"移到新窗口"）；
    // 但不许停靠到侧边栏（allowedAreas 只有 Center）。
    // DeleteOnClose：ADS 默认的"关闭"只把页签隐藏、仍留在 area 里，
    // 那样空组永远判不空、组内页签数也虚高；中央区页签关掉就该销毁。
    dock->setFeature(ads::CDockWidget::DockWidgetClosable, closable);
    dock->setFeature(ads::CDockWidget::DockWidgetDeleteOnClose, closable);
    dock->setFeature(ads::CDockWidget::DockWidgetMovable, true);
    dock->setFeature(ads::CDockWidget::DockWidgetFloatable, true);
    // 不许钉住：Pinnable 是 ADS 的默认特性，标题栏的"钉住"会把整条中央区收进
    // 自动隐藏容器——区域停靠区随之重排成"左侧留白、区域页签占中间"，
    // 恢复写盘后就是永久畸形布局。中央区按 VSCode 口径只做显隐命令，不做钉住。
    dock->setFeature(ads::CDockWidget::DockWidgetPinnable, false);
    // 组级控件：每个编辑器页签都挂同一组"拆分/更多"动作，切到哪个 tab 都可见。
    installEditorTitleActions(dock);
    return dock;
}

void EditorPart::installFirstGroup()
{
    QWidget *content = m_content ? m_content : watermarkWidget();
    // 对位 VSCode：组内有内容时页签条照常显示（showTabs=multiple）；空组不渲染页签条，
    // 中央露出水印。空组页签的标题只在 ADS 内部可见，取中性部件名。
    m_editorDock =
        new ads::CDockWidget(m_dock, m_content ? QStringLiteral("主视图") : QString::fromUtf8(kEditorPartTitle));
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
    // 中央区不许钉住（Pinnable 默认开）：钉住=收进自动隐藏容器，编辑器区被折叠，
    // 区域停靠区重排后左侧留空白。编辑器区的显隐没有这条入口。
    m_editorDock->setFeature(ads::CDockWidget::DockWidgetPinnable, false);

    // 用 addDockWidget(CenterDockWidgetArea) 而不是 setCentralWidget()：后者会把
    // 中央控件排除在普通 dock 体系之外，与"画布区是一个可停靠区域"的语义不符。
    if (auto *area = m_dock->addDockWidget(ads::CenterDockWidgetArea, m_editorDock))
    {
        // 对位 VSCode：组内有内容时页签条照常显示（`workbench.editor.showTabs: multiple`
        // 的默认语义），空组不渲染页签条、中央露水印（基准 `.tabs.hidden`）。
        // ADS 用 HideSingleWidgetTitleBar 表达"单页签不画标题栏"，正好承载空组态：
        // 空组只有一个不可关闭的水印页签，且不挂 titleBarActions，旗标即生效。
        // 首个真实内容到达时由 setContent() 把旗标翻回 false，页签条随之出现。
        syncTitleBarVisibility(area, m_content == nullptr);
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
        m_connections.append(
            QObject::connect(m_dock, &ads::CDockManager::focusedDockWidgetChanged, m_dock,
                             [this](ads::CDockWidget *, ads::CDockWidget *now) { syncActiveGroup(now); }));
        // 编辑器页签落回中央区（浮窗落回 / 跨区拖回）时把组重新绑到活树。
        m_connections.append(QObject::connect(m_dock, &ads::CDockManager::dockWidgetAdded, m_dock,
                                              [this](ads::CDockWidget *dock) { adoptReturnedTab(dock); }));
    }
    m_installed = true;
}

void EditorPart::adoptGroup(ads::CDockAreaWidget *area, ads::CDockWidget *home, bool empty)
{
    EditorGroupView group;
    group.id = m_groupSeq++;
    group.home = home;
    group.empty = empty;
    // 对位基准 EditorGroupView.model：每组一个 EditorGroupModel 作逻辑状态源，
    // 用视图组 id 作为模型 id（一组一模型）。
    group.model = std::make_shared<workbench::EditorGroupModel>(std::nullopt,
                                                                std::optional<workbench::GroupIdentifier>(group.id));
    m_groups.append(group);
    bindGroupArea(m_groups.last(), area);
}

void EditorPart::bindGroupArea(EditorGroupView &group, ads::CDockAreaWidget *area)
{
    group.area = area;
    if (!area)
        return;
    installNewTabButton(area);
    installTabContextMenu(area);
    installTabDoubleClick(area);
    // 组内切页签也要把该组置为激活组：focusedDockWidgetChanged 只在焦点换到别的
    // dock 时触发，同一组内点另一个页签不一定改变焦点，靠这个信号兜住。
    const int groupId = group.id;
    m_connections.append(QObject::connect(area, &ads::CDockAreaWidget::currentChanged, area, [this, groupId](int) {
        for (int i = 0; i < m_groups.size(); ++i)
        {
            if (m_groups[i].id == groupId)
            {
                m_activeGroup = i;
                return;
            }
        }
    }));
}

void EditorPart::installEditorTitleActions(ads::CDockWidget *dock)
{
    // 编辑器标签栏右侧固定操作区（从左到右）：拆分编辑器 → 更多操作（...）。
    // 对位基准 editor title 右侧的 editor actions。新建（＋）不在此列——它是 owner
    // 明确要求的自建增强，紧跟在页签右边（由 installNewTabButton 插到 tabBar 之后），
    // 而非固定在最右侧操作区。VSCode 1.148 默认也无此按钮，新建入口在标签页列表末尾。
    // 基准里这组控件挂在 editor tabs 容器（EditorTabsControl.editorActionsToolbar）
    // 上，是编辑器组级控件，不随当前 tab 变化。ADS 没有组级动作入口，只有
    // CDockWidget::setTitleBarActions()，且只渲染当前激活 tab 所属 dock 的动作
    // （DockAreaTitleBar::updateDockWidgetActionsButtons）。故每个编辑器 dock
    // 都挂同一组动作（幂等），切到哪个 tab 都能看到、都对当前组生效。
    if (!dock || !dock->titleBarActions().isEmpty())
        return;

    auto makeAction = [this, dock](const QString &objectName, const QString &text, const QIcon &icon,
                                   const QString &tooltip, std::function<void()> handler) {
        auto *action = new QAction(icon, text, dock);
        action->setObjectName(objectName);
        action->setToolTip(tooltip);
        m_connections.append(QObject::connect(action, &QAction::triggered, dock, [handler = std::move(handler)]() {
            if (handler)
                handler();
        }));
        return action;
    };

    // 拆分（Split Editor）：对位 VSCode codicon splitHorizontal（竖向分屏方框）。
    auto *split = makeAction(QStringLiteral("ps.editor.splitButton"), QString(),
                             QIcon(QStringLiteral(":/icons/editorSplit.svg")), QStringLiteral("拆分编辑器"), [this]() {
                                 if (m_splitEditorHandler)
                                     m_splitEditorHandler();
                             });
    // 更多操作（...）：对位 VSCode editor title 的 ellipsis 动作菜单 MenuId.EditorTitle。
    // 基准里 "..." 与页签右键是两个独立菜单（editor.contribution.ts:514 的 EditorTitle
    // vs :421 的 EditorTitleContext），动作集不同。EditorTitle 走独立的 editor/title 通道。
    auto *more = makeAction(QStringLiteral("ps.editor.moreButton"), QString(),
                            QIcon(QStringLiteral(":/icons/ellipsis.svg")), QStringLiteral("更多操作"), [this, dock]() {
                                if (!m_editorTitleMenuHandler)
                                    return;
                                // "..." 作用于当前已激活页签/组，不改变激活项；把按钮屏幕坐标
                                // 交给组合根弹 EditorTitle 菜单。锚点取 ⋮ 按钮的真实全局位置
                                // （对位基准 DropdownMenuActionViewItem 以按钮为锚）：锚点取 ⋮ 按钮的真实全局位置。
                                // 收敛由 layoutMenuInScreen 负责。
                                QPoint pos = dock->mapToGlobal(QPoint(dock->width() - 8, 12));
                                ads::CDockAreaWidget *area = dock->dockAreaWidget();
                                ads::CDockAreaTitleBar *titleBar = area ? area->titleBar() : nullptr;
                                QToolButton *button =
                                    titleBar
                                        ? titleBar->findChild<QToolButton *>(QStringLiteral("ps.editor.moreButton"))
                                        : nullptr;
                                if (button)
                                    pos = button->mapToGlobal(QPoint(0, button->height()));
                                m_editorTitleMenuHandler(pos);
                            });
    dock->setTitleBarActions(QList<QAction *>{split, more});
}

void EditorPart::ensureNewTabButtonsNow()
{
    // 页签右边的「＋」新建编辑器按钮：owner 明确要求的自建增强（方便新建）。
    // VSCode 1.148 默认无此按钮（新建入口在标签页列表末尾），故不属对位项，按自建
    // 增强如实登记，不伪装成基准行为。点击交给组合根注入的 handler（newUntitledFile）。
    for (auto &group : m_groups)
    {
        ads::CDockAreaWidget *area = group.area.data();
        ads::CDockAreaTitleBar *titleBar = area ? area->titleBar() : nullptr;
        ads::CDockAreaTabBar *tabBar = titleBar ? titleBar->tabBar() : nullptr;
        if (!tabBar || titleBar->findChild<QToolButton *>(QStringLiteral("ps.editor.newTabButton")))
            continue;
        auto *button = new QToolButton(titleBar);
        button->setObjectName(QStringLiteral("ps.editor.newTabButton"));
        button->setAutoRaise(true);
        button->setIcon(QIcon(QStringLiteral(":/icons/plus.svg")));
        button->setToolTip(QStringLiteral("新建编辑器"));
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        // 紧跟页签右边：ADS 布局末段是 [Spacer][TabBar]，插到 indexOf(tabBar)+1 即落在
        // 页签列表之后；拆分/更多走 titleBarActions，渲染在最右侧操作区，不受影响。
        titleBar->insertWidget(titleBar->indexOf(tabBar) + 1, button);
        m_connections.append(QObject::connect(button, &QToolButton::clicked, button, [this]() {
            if (m_newEditorHandler)
                m_newEditorHandler();
        }));
    }
}

void EditorPart::installNewTabButton(ads::CDockAreaWidget *area)
{
    // ADS 在事件循环里处理 addDockWidget/setDockAreaFlag 时会重建 titleBar 的 layout，
    // 同步插入的按钮会被清掉。故排到事件循环末尾，从 m_groups 取当前有效 area 补插。
    QTimer::singleShot(0, m_dock, [this]() { ensureNewTabButtonsNow(); });
    // titleBar 重建后新页签加入时补插（用 property 保证每个 tabBar 只接一次）。
    ads::CDockAreaTabBar *tabBar = area ? (area->titleBar() ? area->titleBar()->tabBar() : nullptr) : nullptr;
    if (tabBar && !tabBar->property("ps.editor.newTabWatch").toBool())
    {
        tabBar->setProperty("ps.editor.newTabWatch", true);
        m_connections.append(
            QObject::connect(tabBar, &ads::CDockAreaTabBar::tabOpened, tabBar, [this]() { ensureNewTabButtonsNow(); }));
    }
    // 空组（水印页签）不挂标题栏动作：ADS 只在"单页签且 titleBarActions 为空"时隐藏
    // 整条标题栏（CDockAreaWidget::updateTitleBarVisibility），给水印页签挂上动作
    // 就等于把空组的页签条强行留在屏上，与基准 `.tabs.hidden` 相反。
    ads::CDockWidget *current = area ? area->currentDockWidget() : nullptr;
    if (current && !qobject_cast<EditorGroupWatermark *>(current->widget()))
        installEditorTitleActions(current);
}

void EditorPart::installTabContextMenu(ads::CDockAreaWidget *area)
{
    // 编辑器页签右键：对位基准 editor/title/context 菜单入口。
    // 页签栏由 ADS 承载（第三方基座豁免），这里只在它上面接 Qt 的
    // customContextMenuRequested，把 (屏幕坐标, tabAt) 交给组合根注入的 handler；
    // 菜单本体（ContextView widget + ActionBar + menuId 变换）由 IContextMenuService 负责。
    ads::CDockAreaTitleBar *titleBar = area ? area->titleBar() : nullptr;
    ads::CDockAreaTabBar *tabBar = titleBar ? titleBar->tabBar() : nullptr;
    if (!tabBar || tabBar->property("ps.editor.tabContextMenu").toBool())
        return; // 幂等：布局恢复后同一 tabBar 不重复接线
    tabBar->setProperty("ps.editor.tabContextMenu", true);
    tabBar->setContextMenuPolicy(Qt::CustomContextMenu);
    m_connections.append(
        QObject::connect(tabBar, &QWidget::customContextMenuRequested, tabBar, [this, tabBar](const QPoint &pos) {
            if (m_contextMenuHandler)
                m_contextMenuHandler(tabBar->mapToGlobal(pos), tabBar->tabAt(pos));
        }));
}

void EditorPart::installTabDoubleClick(ads::CDockAreaWidget *area)
{
    // 页签双击：对位基准 multiEditorTabsControl.ts:1261 的 "either pin or toggle maximized"。
    // ADS 的 CDockAreaTabBar 无双击信号，装事件过滤器捕获 MouseButtonDblClick，tabAt 取索引，
    // 交给组合根注入的 handler（由它查 groupModel 的 pinned 态与配置，调用纯决策逻辑）。
    // 过滤器以 tabBar 为父，随 tabBar 析构；用 property 保证布局重建后不重复安装。
    ads::CDockAreaTitleBar *titleBar = area ? area->titleBar() : nullptr;
    ads::CDockAreaTabBar *tabBar = titleBar ? titleBar->tabBar() : nullptr;
    if (!tabBar || tabBar->property("ps.editor.tabDblClick").toBool())
        return;
    tabBar->setProperty("ps.editor.tabDblClick", true);
    auto *filter = new TabDoubleClickFilter(
        [this](int tabIndex) {
            if (m_tabDoubleClickHandler)
                m_tabDoubleClickHandler(tabIndex);
        },
        tabBar);
    tabBar->installEventFilter(filter);
}

void EditorPart::adoptReturnedTab(ads::CDockWidget *dock)
{
    // 编辑器页签浮出去时，原组的 area 里一个页签都不剩，ADS 会把那条 area 连根摘掉
    // （EditorPart 缓存的 QPointer 随之悬空）。用户把页签拖回中央时 ADS 新建一条 area，
    // 本部件不认它：组 area 悬空 → widgets() 变空、下一次 setContent 还会在中央再建一条
    // area（第二个页签栏）。所以页签落位时按活树把组重新绑回真实 area。
    // 对位 VSCode：标签页拖回编辑器组即回到该组，组不因为短暂空过而消失。
    if (!dock || !isEditorDock(dock))
        return;
    ads::CDockAreaWidget *area = dock->dockAreaWidget();
    if (!area || isEditorArea(area))
        return;
    // 浮窗容器自己的 area 不归编辑器组（那是"移到新窗口"，不是落在中央区）。
    if (ads::CDockContainerWidget *container = area->dockContainer(); container && container->isFloating())
        return;

    // **反方向手势**：用户把编辑器页签拖到侧栏/面板区。ADS 会先把这条页签挂进
    // 侧区（该区里本来就有侧栏视图），同时把原编辑组那条 area 连根摘掉——组 area 悬空后，
    // 任何按"中央区还在"假设走的路径（重建页签栏、组间同步、布局校验）都会踩空崩溃。
    // 编辑器页签只属于编辑器区（对位基准：标签页只能在编辑器组之间移动，侧栏不收标签页），
    // 落到混有非编辑器页签的区时排队搬回中央区，不在这里 rebind 组。
    for (ads::CDockWidget *inArea : area->dockWidgets())
    {
        if (inArea && !isEditorDock(inArea))
        {
            const QPointer<ads::CDockWidget> guarded(dock);
            // 排队到本次停靠动作结束再动树：dockWidgetAdded 是 ADS 改树中途发出的，
            // 就地再调 addDockWidget 会对同一棵树重入（与侧栏守卫同一原因）。
            QTimer::singleShot(0, m_dock, [this, guarded]() {
                ads::CDockWidget *target = guarded.data();
                if (!target)
                    return;
                // 回中央：原组 area 若已随摘除而消失，ADS 会在中央区新建一条 area，
                // 下一次 dockWidgetAdded 由本函数把它绑回组。
                m_dock->addDockWidget(ads::CenterDockWidgetArea, target);
            });
            return;
        }
    }

    for (int i = 0; i < m_groups.size(); ++i)
    {
        if (m_groups[i].home != dock)
            continue;
        bindGroupArea(m_groups[i], area);
        m_activeGroup = i;
        return;
    }
    // 兜底：组的 home 页签已经不是这一个（首组的最后一个页签浮回来时 home 早被换过），
    // 就把唯一一个 area 悬空的组绑到这条 area。
    for (int i = 0; i < m_groups.size(); ++i)
    {
        if (!m_groups[i].area.isNull())
            continue;
        bindGroupArea(m_groups[i], area);
        m_activeGroup = i;
        return;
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
    EditorGroupView &group = m_groups[index];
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
    notifyActiveCodeEditorChanged();
}

ads::CDockWidget *EditorPart::setContent(QWidget *content, const QString &title, const QIcon &icon, int groupIndex,
                                         const workbench::EditorInputPtr &input)
{
    if (!content || !m_dock)
        return nullptr;
    // 页签内容是组内容容器（面包屑槽位 + 编辑器）；对外仍按编辑器本体寻址。
    QWidget *host = wrapWithBreadcrumbs(content);
    if (!host)
        return nullptr;
    install();
    if (m_groups.isEmpty())
        return nullptr;

    const int index = (groupIndex < 0 || groupIndex >= m_groups.size()) ? m_activeGroup : groupIndex;
    EditorGroupView &group = m_groups[index];
    // 组内页签全部关掉后，ADS 会把空 area 从容器摘走（可能还在 deleteLater
    // 队列里）：这里把它当成"无 area"，后面的重建路径会新建一条页签栏。
    if (group.area && group.area->dockWidgets().isEmpty())
    {
        group.area = nullptr;
        group.home = nullptr;
        group.empty = true;
    }

    if (!group.area)
    {
        // 组还在、页签栏没了（首组关空或内容关光）：重建一个页签承接内容。
        ads::CDockWidget *dock = newDock(host, title, icon, true);
        ads::CDockAreaWidget *rebuilt = addCentralDock(dock);
        if (!rebuilt)
        {
            dock->takeWidget(); // 内容归调用方，删页签不连带删它
            delete dock;
            return nullptr;
        }
        // 重建区承接的是真实内容：按基准 showTabs=multiple 显示标签栏，不隐藏。
        syncTitleBarVisibility(rebuilt, false);
        rebuilt->setAllowedAreas(ads::CenterDockWidgetArea);
        group.area = rebuilt;
        group.home = dock;
        group.empty = false;
        if (index == 0)
        {
            m_editorDock = dock;
            m_content = content;
        }
        // ADS 在空 area 被摘走后会新建一条 area/titleBar：原绑在其上的 ＋ 与右键
        // 一并销毁。新 area 不经过 bindGroupArea，故在此补装（二者幂等）。
        installNewTabButton(rebuilt);
        installTabContextMenu(rebuilt);
        installTabDoubleClick(rebuilt);
        watchTabClose(dock);
        syncModelOpen(index, dock, input);
        return dock;
    }

    if (group.empty)
    {
        // 组内首个内容：把占位换成本体，页签沿用占位那一个。
        ads::CDockWidget *dock = group.home.data();
        if (!dock)
            return nullptr;
        if (QWidget *placeholder = dock->takeWidget())
            placeholder->deleteLater();
        dock->setWindowTitle(title.isEmpty() ? QStringLiteral("主视图") : title);
        if (!icon.isNull())
            dock->setIcon(icon);
        content->setMinimumWidth(kEditorMinWidth);
        content->setMinimumHeight(kEditorMinHeight);
        dock->setWidget(host);
        // 占位换成真实内容：由空态的"隐藏栏"翻成 showTabs=multiple 的"显示栏"。
        // 分裂组的占位被首个内容替换时也走这里，同样翻成显示。
        if (auto *area = dock->dockAreaWidget())
            syncTitleBarVisibility(area, false);
        // 空组态没挂过标题栏动作（隐藏的标题栏用不上），转成真实页签时补挂：
        // 否则第一个页签会缺"拆分/更多"这组组级控件，与后续页签不一致。
        installEditorTitleActions(dock);
        // 组内首个内容与普通页签同权：可关闭、关掉即销毁，也可浮出来成独立窗口。
        // 首组关空后组留着，下次 setContent 重建页签栏。
        dock->setFeature(ads::CDockWidget::DockWidgetClosable, true);
        dock->setFeature(ads::CDockWidget::DockWidgetDeleteOnClose, true);
        dock->setFeature(ads::CDockWidget::DockWidgetMovable, true);
        dock->setFeature(ads::CDockWidget::DockWidgetFloatable, true);
        // 水印页签承接真实内容后就变回普通编辑器页签：objectName 从水印名改回编辑器名，
        // ADS 快照与按名寻址（布局恢复/中央区兜底）才认得出它是中央编辑器。
        dock->setObjectName(index == 0 ? kEditorDockObjectName : kCentralTabObjectPrefix + QString::number(m_seq++));
        group.empty = false;
        if (index == 0)
        {
            // 空组态的 m_editorDock 曾被置空（水印页签不是编辑器页签）；承接内容后必须
            // 回填，否则 editorDock() 恒为 nullptr，Layout 里按它算比例/归位的 6 处全部
            // 失明，applyProportions() 会直接 return —— 正是"关空后再开内容比例不重算"。
            m_editorDock = dock;
            m_content = content;
        }
        // 占位换本体时 titleBar 可能被 ADS 刷新，补装 ＋（幂等）。
        if (auto *area = dock->dockAreaWidget())
            installNewTabButton(area);
        // 组内首个内容同样要监听关闭：分裂组的唯一页签关掉后，整组要回收。
        watchTabClose(dock);
        syncModelOpen(index, dock, input);
        return dock;
    }

    ads::CDockWidget *dock = newDock(host, title, icon, true);
    if (auto *area = group.area.data())
    {
        m_dock->addDockWidgetTabToArea(dock, area);
        installNewTabButton(area); // 新页签加入后补装 ＋（幂等）
    }
    watchTabClose(dock);
    syncModelOpen(index, dock, input);
    return dock;
    notifyActiveCodeEditorChanged();
}

void EditorPart::syncModelOpen(int groupIndex, ads::CDockWidget *dock, const workbench::EditorInputPtr &input)
{
    if (!input || !dock || groupIndex < 0 || groupIndex >= m_groups.size())
        return;
    EditorGroupView &group = m_groups[size_t(groupIndex)];
    if (!group.model)
        return;
    // 对位基准 openEditor：程序化打开视为 pinned + active（用户手势打开即固定），
    // 预览/粘性由模型状态承载，视图（ADS）只呈现，不自行决定顺序。
    workbench::IEditorOpenOptions options;
    options.pinned = true;
    options.active = true;
    group.model->openEditor(input, options);
    m_inputByDockName.insert(dock->objectName(), input);

    // F9 页签脏角标：对位基准 EditorGroupView.registerEditorListeners —— 订阅 input 的
    // onDidChangeDirty，每次翻转 (1) 转发进组模型（fire EditorDirty，供其他模型监听），
    // (2) 在 ADS tab 标题后追加/去掉可见圆点。原始标题存档在 dock property，
    // titles()/currentTitle() 读回时剥离圆点，不污染 contextKey/快速访问。
    // 订阅按 dock objectName 存档，dock 关闭时统一 dispose。
    QPointer<ads::CDockWidget> guardedDock(dock);
    const QString dockName = dock->objectName();
    const int modelGroup = groupIndex;
    // 用当前干净标题作 base（布局恢复/页签复用时 property 可能残留旧值）。
    dock->setProperty(kDirtyBaseTitleProp, cleanTabTitle(dock->windowTitle()));
    auto subscription = input->onDidChangeDirty([this, guardedDock, dockName, modelGroup](bool dirty) {
        if (!guardedDock)
            return;
        const QString base = guardedDock->property(kDirtyBaseTitleProp).toString();
        guardedDock->setWindowTitle(dirty ? base + kDirtyMark : base);
        // 转发进该 input 所属组的模型（不是当前激活组：input 可能在后台组变脏）。
        if (modelGroup >= 0 && modelGroup < m_groups.size())
            if (auto *model = m_groups[size_t(modelGroup)].model.get())
                if (auto tracked = m_inputByDockName.value(dockName))
                    model->notifyEditorDirty(tracked);
    });
    if (subscription)
        m_dirtySubscriptions.insert(dockName, std::shared_ptr<base::IDisposable>(std::move(subscription)));
    // 边界：崩溃恢复回填的 input 在订阅建立前就已 dirty，收不到翻转事件；
    // 订阅后立即读一次当前脏态补齐角标（对位基准 registerEditorListeners 先读一次 isDirty）。
    if (input->isDirty())
        dock->setWindowTitle(cleanTabTitle(dock->windowTitle()) + kDirtyMark);
}

workbench::EditorGroupModel *EditorPart::groupModel(int index) const
{
    if (index < 0 || index >= m_groups.size())
        return nullptr;
    return m_groups[size_t(index)].model.get();
}

workbench::EditorGroupModel *EditorPart::activeGroupModel() const { return groupModel(m_activeGroup); }

bool EditorPart::splitGroup()
{
    if (!m_dock || !m_installed || m_groups.isEmpty())
        return false;
    const EditorGroupView &active = m_groups[m_activeGroup];
    auto *area = active.area ? active.area.data() : (m_editorDock ? m_editorDock->dockAreaWidget() : nullptr);
    if (!area)
        return false;

    // 新组先是空组：水印页签占住 area，内容到达后由 setContent 取走（group.empty 分支）。
    ads::CDockWidget *dock = newWatermarkDock(false);
    // 分裂出的空组可以整组关掉（对位 VSCode 空组的关闭入口）：关掉它所在的页签即回收该组，
    // 首组的水印页签则保持不可关闭（首组永不回收）。
    dock->setFeature(ads::CDockWidget::DockWidgetClosable, true);
    dock->setFeature(ads::CDockWidget::DockWidgetDeleteOnClose, true);
    auto *newArea = m_dock->addDockWidget(ads::RightDockWidgetArea, dock, area);
    if (!newArea)
    {
        dock->deleteLater();
        return false;
    }
    syncTitleBarVisibility(newArea, true);
    newArea->setAllowedAreas(ads::CenterDockWidgetArea);
    adoptGroup(newArea, dock, true);
    watchTabClose(dock); // 关掉空组的水印页签 → 该组回收
    syncWatermarks();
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
    // 对位基准 setActive(undefined)：组激活通过模型发 GROUP_ACTIVE 事件。
    if (workbench::EditorGroupModel *model = groupModel(index))
        model->fireGroupActive();
    return true;
}

void EditorPart::syncActiveGroup(ads::CDockWidget *dock)
{
    if (dock)
    {
        const int index = groupIndexOf(dock->dockAreaWidget());
        if (index >= 0)
            m_activeGroup = index;
    }
    // 页签被拖出组不会触发 closed，组可能悄悄变空，这里兜一次。
    removeEmptyGroups();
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

bool EditorPart::isEditorArea(const ads::CDockAreaWidget *area) const { return groupIndexOf(area) >= 0; }

bool EditorPart::isEditorDock(const ads::CDockWidget *dock) const
{
    if (!dock)
        return false;
    const QString name = dock->objectName();
    return name == kEditorDockObjectName || name.startsWith(kCentralTabObjectPrefix);
}

ads::CDockAreaWidget *EditorPart::activeGroupArea() const
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return nullptr;
    return m_groups[size_t(m_activeGroup)].area.data();
}

void EditorPart::watchTabClose(ads::CDockWidget *dock)
{
    if (!dock)
        return;
    const QPointer<ads::CDockAreaWidget> area = dock->dockAreaWidget();
    // 按组 id 回收：停靠区可能已被 ADS 销毁，不能靠 area 指针反查。
    int groupId = -1;
    for (const EditorGroupView &group : m_groups)
        if (group.area == area)
            groupId = group.id;
    if (groupId < 0)
        return;

    // 关闭前保位（页签 × 路径）：ADS 在 area 内容空掉时会把该 area 从容器摘掉
    // （DockAreaWidget.cpp removeDockWidget → removeDockArea），紧接着 addDockArea 的
    // "只剩一个 area 就改写根分割器方向"会让左侧栏被顶到上方、中央区缩成一条
    // —— 就是"关掉最后一个文本页签后布局塌陷"的现场。
    // closeRequested 在 deleteDockWidget() **之前**发出（DockWidget.cpp closeDockWidgetInternal），
    // 此刻还能往同一个 area 里插页签，于是"关最后一个"从"摘 area"变成"留一个空组"，
    // 对位 VSCode：组不消失，变空组并露出水印。
    m_connections.append(QObject::connect(dock, &ads::CDockWidget::closeRequested, dock, [this, dock]() {
        const int index = groupIndexOf(dock->dockAreaWidget());
        // 只有首组需要保位：其它组关空就该回收（对位 VSCode 关掉空组的语义），
        // 若也保位，空组会永久常驻，removeEmptyGroups 因 group.empty 永远扫不掉它。
        if (index != 0)
            return;
        ads::CDockAreaWidget *area = m_groups[size_t(index)].area.data();
        if (!area || area->dockWidgets().size() > 1)
            return; // 组里还有别的页签：不是最后一个，不需要保位
        (void)holdGroupWithWatermark(index, dock);
    }));

    m_connections.append(QObject::connect(dock, &ads::CDockWidget::closed, dock, [this, dock, area, groupId]() {
        if (dock == m_editorDock)
        {
            m_editorDock = nullptr;
            m_content = nullptr;
        }
        const int index = indexOfGroupId(groupId);
        if (index < 0)
            return;
        // 对位基准 closeEditor：页签关闭时从组的模型移除对应输入。
        const QString dockName = dock->objectName();
        // 撤销脏角标订阅（对位 registerEditorListeners 的 disposable.dispose），
        // 避免 input 后续被工作副本服务回调时写回已销毁的 dock。
        m_dirtySubscriptions.remove(dockName);
        if (auto input = m_inputByDockName.take(dockName))
            if (workbench::EditorGroupModel *model = m_groups[size_t(index)].model.get())
                model->closeEditor(input, workbench::EditorCloseContext::Unknown, false);
        EditorGroupView &group = m_groups[size_t(index)];
        if (area && !area->dockWidgets().isEmpty())
        {
            // area 还在：先看剩下的是不是"水印页签"。
            ads::CDockWidget *watermarkDock = nullptr;
            for (ads::CDockWidget *rest : area->dockWidgets())
            {
                if (rest && rest != dock && qobject_cast<EditorGroupWatermark *>(rest->widget()))
                {
                    watermarkDock = rest;
                    break;
                }
            }
            group.area = area;
            if (!watermarkDock)
            {
                // 组里还有真实页签：只是少了一个编辑器，组状态不变（home 若指向被关页签则改指当前页签）。
                if (!group.home)
                    group.home = area->currentDockWidget();
                return;
            }
            // 保位成功：area 里剩的就是水印页签。组退化为空组，area 与根分割器方向都不动
            // （对位 VSCode：空组保位、页签条隐藏、中央露水印）。
            group.empty = true;
            group.home = watermarkDock; // 下次 setContent 复用这个页签
            syncWatermarks();
            return;
        }
        if (index != 0)
        {
            dropGroupById(groupId);
            return;
        }
        // 兜底路径（保位没赶上：整区关闭、布局恢复后旧 area 已摘除等）：首组不能回收，
        // 状态退化为空组，等本轮事件循环再补一个水印空组，保证中央区永远有编辑器组。
        group.home = nullptr;
        group.empty = true;
        group.area = nullptr;
        const int firstGroupId = group.id;
        // 以停靠管理器作 context：它先于本 Part 被销毁时，这个延时调用自动作废，
        // 不会回调到已析构的 this。
        QTimer::singleShot(0, m_dock, [this, firstGroupId]() { restoreWatermark(firstGroupId); });
    }));
}

bool EditorPart::holdGroupWithWatermark(int groupIndex, ads::CDockWidget *closing)
{
    // 见 watchTabClose 的 closeRequested 分支：在最后一个页签被销毁之前，先往同一个
    // area 里塞一个不可关闭的水印页签，area 就不会因为空掉而被 ADS 摘除，根分割器的
    // 方向也就不会被改写。语义上这正对位 VSCode 的"空组"：组留着，页签条不渲染。
    if (!m_dock || groupIndex < 0 || groupIndex >= m_groups.size())
        return false;
    EditorGroupView &group = m_groups[size_t(groupIndex)];
    ads::CDockAreaWidget *area = group.area.data();
    if (!area)
        return false;
    // 幂等：area 里已经有水印页签（连续关页签）就不再插。
    for (ads::CDockWidget *dock : area->dockWidgets())
        if (dock && qobject_cast<EditorGroupWatermark *>(dock->widget()))
            return true;

    ads::CDockWidget *dock = newWatermarkDock(groupIndex == 0);

    m_dock->addDockWidgetTabToArea(dock, area);
    // 单页签 + 无 titleBarActions ⇒ ADS 隐藏整条标题栏（DockAreaWidget.cpp
    // updateTitleBarVisibility）：空组不渲染页签条，与基准 `.tabs.hidden` 一致。
    syncTitleBarVisibility(area, true);
    area->setAllowedAreas(ads::CenterDockWidgetArea);

    // 组状态不在这里改：它只在关闭**真正发生**后由 watchTabClose 的 closed 分支切到
    // "空组"。先改状态会让"关闭被拦下"的情形留下一个 empty 组——而 removeEmptyGroups
    // 会跳过 empty 组，那个组从此不会被回收，也再没有内容能落到它上面。
    // 关闭没发生就回滚：ADS 的 closeDockWidget 是"先发 closeRequested、后摘页签"，
    // DeleteOnClose 还走 deleteLater，调用返回时读不到最终结果；等一拍再看，目标页签
    // 仍挂在 area 上就说明这次关闭没发生，撤掉刚插的水印页签。
    if (closing)
    {
        QPointer<ads::CDockWidget> target(closing);
        QPointer<ads::CDockWidget> inserted(dock);
        QTimer::singleShot(0, m_dock, [this, target, inserted]() {
            if (!target || !inserted)
                return; // 目标已销毁（关闭已发生）或水印页签已回收
            if (!target->dockAreaWidget())
                return; // 关闭已发生，closed 分支已接管组状态
            // 组状态从未被改写（保位不预写 empty/home），回滚只需要把页签摘掉、
            // 让标题栏回到"有内容"的显示态。
            if (auto *hostArea = inserted->dockAreaWidget())
            {
                m_dock->removeDockWidget(inserted);
                inserted->deleteLater();
                syncTitleBarVisibility(hostArea, false);
            }
        });
    }
    return true;
}

ads::CDockAreaWidget *EditorPart::addCentralDock(ads::CDockWidget *dock)
{
    // 中央区归位。容器里已经没有中央 area 时（首组关空、坏快照），直接
    // addDockWidget(CenterDockWidgetArea) 有方向风险：Center 的插入参数是
    // (Vertical, append)（ads_globals.cpp dockAreaInsertParameters），而
    // CDockContainerWidgetPrivate::addDockArea 在 DockAreas.count() <= 1 时会
    // 无条件把根分割器改成该方向 —— 只剩左侧栏一个 area 时，横排被改成竖排，
    // 左侧栏被顶到上方、中央区挤成一条（复现过的塌陷）。
    // 1TO1-EXEMPT:CentralAreaAnchor（基准有中心格子位，ADS 只有插入几何）。
    // 改用 RightDockWidgetArea + 最左 area 作锚：插入参数是 (Horizontal, append)，
    // 根分割器保持横向，锚点右邻即中央位（ADS 没有中心区语义，只有插入几何）。
    if (!m_dock || !dock)
        return nullptr;
    ads::CDockAreaWidget *anchor = nullptr;
    for (int i = 0; i < m_dock->dockAreaCount(); ++i)
    {
        ads::CDockAreaWidget *candidate = m_dock->dockArea(i);
        if (!candidate || !candidate->isVisible())
            continue;
        if (!anchor)
        {
            anchor = candidate;
            continue;
        }
        const QPoint left = candidate->mapTo(m_dock, QPoint(0, 0));
        const QPoint base = anchor->mapTo(m_dock, QPoint(0, 0));
        if (left.x() < base.x() || (left.x() == base.x() && left.y() < base.y()))
            anchor = candidate;
    }
    if (anchor)
        return m_dock->addDockWidget(ads::RightDockWidgetArea, dock, anchor);
    return m_dock->addDockWidget(ads::CenterDockWidgetArea, dock);
}

void EditorPart::restoreWatermark(int groupId)
{
    // 首组关空后的兜底（见 watchTabClose 的兜底分支）。对位 VSCode：编辑器区不可关闭，
    // 关掉最后一个编辑器后组仍在，只是变成空组并露出水印，不会整块消失。
    if (!m_dock || !m_installed)
        return;
    const int index = indexOfGroupId(groupId);
    if (index != 0)
        return; // 只兜首组；其它组关空走 dropGroupById 回收
    EditorGroupView &group = m_groups[size_t(index)];
    if (group.area && !group.area->dockWidgets().isEmpty())
        return;           // 期间已经重建（例如内容先到了）
    group.area = nullptr; // 旧 area 已被 ADS 摘除，指针残留要清掉

    // 这里不能再走 holdGroupWithWatermark（它只往既有 area 里插页签）：area 已经没了，
    // 需要连 area 一起重建。
    ads::CDockWidget *dock = newWatermarkDock(true);
    auto *area = addCentralDock(dock);
    if (!area)
    {
        delete dock;
        return;
    }
    syncTitleBarVisibility(area, true);
    area->setAllowedAreas(ads::CenterDockWidgetArea);
    group.area = area;
    group.home = dock;
    group.empty = true;
    m_editorDock = nullptr;
    m_content = nullptr;
    syncWatermarks();
}

void EditorPart::reconcileAfterLayoutRestore()
{
    // 为什么需要这步：ADS 的 restoreState 不是"填回旧对象"，而是把整棵容器/area 树
    // 删掉重建，页签 dock 按 objectName 复用、area 全部换新。EditorPart 里存的是
    // QPointer<CDockAreaWidget>，恢复后立刻悬空；此时任何 setContent 都会命中
    // "组还在、页签栏没了"分支，在中央另建一条 area（截图里的第二个"设置"页面、
    // 一百多像素宽的怪区域、原中央被收起，全是这条分支的产物）。
    // 这里恢复后立刻按活树把首组绑回真实 area/页签。
    if (!m_dock || !m_installed || m_groups.isEmpty())
        return;

    ads::CDockWidget *central = nullptr;
    for (ads::CDockWidget *dock : m_dock->dockWidgetsMap())
    {
        if (dock && isCentralDockName(dock->objectName()))
        {
            central = dock;
            break;
        }
    }

    EditorGroupView &group = m_groups[0];
    if (!central)
    {
        // 快照里没有中央页签（曾被整区关掉）：清掉悬空缓存，交给 ensureCentralArea 补占位。
        group.area = nullptr;
        group.home = nullptr;
        m_editorDock = nullptr;
        m_content = nullptr;
        group.empty = true;
        return;
    }

    m_editorDock = central;
    group.home = central;
    group.area = central->dockAreaWidget();
    QWidget *content = central->widget();
    // 页签内容是占位控件，就仍是"空组"（首个真实内容到达时替换它）。
    const bool placeholder = !content || qobject_cast<EditorGroupWatermark *>(content) != nullptr;
    group.empty = placeholder;
    m_content = placeholder ? nullptr : content;
    if (auto *area = group.area.data())
    {
        // 空组不渲染页签条（基准 `.tabs.hidden`），非空则照常显示。
        syncTitleBarVisibility(area, placeholder);
        area->setAllowedAreas(ads::CenterDockWidgetArea);
    }
    syncWatermarks();
}

void EditorPart::ensureCentralArea()
{
    // 对位 VSCode：编辑器区不可关闭，任何时刻窗口中央都得有一个编辑器组。
    // restoreState 之后要过一道：坏快照（中央区曾被整区关掉）恢复出来时中央 area 已被
    // ADS 清空，这里补回占位页签，避免"启动就是空中央、且再也回不来"。
    if (!m_dock || !m_installed)
        return;
    for (ads::CDockWidget *dock : m_dock->dockWidgetsMap())
        if (dock && isCentralDockName(dock->objectName()))
            return; // 中央页签（含水印页签）还在，无需兜底
    if (m_groups.isEmpty())
    {
        installFirstGroup();
        return;
    }
    restoreWatermark(m_groups[0].id);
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

int EditorPart::indexOfGroupId(int id) const
{
    for (int i = 0; i < m_groups.size(); ++i)
        if (m_groups[i].id == id)
            return i;
    return -1;
}

void EditorPart::removeEmptyGroups()
{
    // 页签被拖出组时不会触发 closed，组可能已经空掉；每次焦点/页签变化都扫一遍。
    if (m_reaping || m_groups.size() <= 1)
        return;
    m_reaping = true;
    // 首组常驻：不参与清扫，语义与 dropGroupById 一致。
    for (int i = m_groups.size() - 1; i >= 1 && m_groups.size() > 1; --i)
    {
        const EditorGroupView &group = m_groups[i];
        if (group.empty)
            continue; // 占位态是合法空组，留着等首个内容
        ads::CDockAreaWidget *area = group.area.data();
        if (area && !area->dockWidgets().isEmpty())
            continue;
        m_groups.removeAt(i);
        if (i < m_activeGroup)
            --m_activeGroup;
    }
    if (m_activeGroup >= m_groups.size())
        m_activeGroup = int(m_groups.size()) - 1;
    if (m_activeGroup < 0)
        m_activeGroup = 0;
    m_reaping = false;
}

ads::CDockWidget *EditorPart::dockForContent(QWidget *content) const
{
    if (!content)
        return nullptr;
    for (const EditorGroupView &group : m_groups)
    {
        ads::CDockAreaWidget *area = group.area.data();
        if (!area)
            continue;
        for (ads::CDockWidget *dock : area->dockWidgets())
        {
            QWidget *widget = dock ? dock->widget() : nullptr;
            if (widget && (widget == content || widget->isAncestorOf(content)))
                return dock;
        }
    }
    return nullptr;
}

bool EditorPart::closeContent(QWidget *content)
{
    ads::CDockWidget *dock = dockForContent(content);
    if (!dock)
        return false;
    // 同 closeCurrent 路径：dock->requestCloseDockWidget() 触发 watchTabClose，从组模型移除对应 input；
    // DockWidgetDeleteOnClose 让旧页签连同旧视图销毁（对位基准 dispose 旧 editor pane）。
    // 注意不能走 QWidget::close()：那只是把 dock 隐藏，页签仍留在标题栏（实测 saveAs 换身份后旧页签残留）。
    dock->requestCloseDockWidget();
    return true;
}

QList<QWidget *> EditorPart::groupWidgets(const EditorGroupView &group) const
{
    QList<QWidget *> out;
    if (!group.area || group.empty)
        return out;
    for (ads::CDockWidget *dock : group.area->dockWidgets())
    {
        if (!dock)
            continue;
        if (QWidget *content = dock->widget())
            out.append(hostForContent(content));
    }
    return out;
}

std::unique_ptr<base::IDisposable> EditorPart::onDidActiveCodeEditorChange(std::function<void(ICodeEditor *)> listener)
{
    const int id = ++m_activeCodeEditorListenerId;
    m_activeCodeEditorListeners.emplace_back(id, std::move(listener));
    return base::toDisposable([this, id]() {
        for (auto it = m_activeCodeEditorListeners.begin(); it != m_activeCodeEditorListeners.end(); ++it)
            if (it->first == id)
            {
                m_activeCodeEditorListeners.erase(it);
                break;
            }
    });
}

void EditorPart::notifyActiveCodeEditorChanged()
{
    if (m_activeCodeEditorListeners.empty())
        return;
    ICodeEditor *editor = getActiveCodeEditor();
    // 快照遍历：回调里可能退订（erase），不能让迭代器失效。
    const auto listeners = m_activeCodeEditorListeners;
    for (const auto &entry : listeners)
        if (entry.second)
            entry.second(editor);
}

ICodeEditor *EditorPart::getActiveCodeEditor() const
{
    // 对位 ICodeEditorService.getActiveCodeEditor()：激活组当前页签的编辑器。
    const int idx = currentIndex();
    if (idx < 0)
        return nullptr;
    const QList<QWidget *> w = widgets();
    if (idx >= w.size() || !w[idx])
        return nullptr;
    return qobject_cast<ICodeEditor *>(contentFor(w[idx]));
}

ICodeEditor *EditorPart::getFocusedCodeEditor() const
{
    // 对位 ICodeEditorService.getFocusedCodeEditor()：焦点所在的编辑器（可能在内部控件）。
    QWidget *focus = QApplication::focusWidget();
    if (!focus)
        return nullptr;
    for (const EditorGroupView &group : m_groups)
        for (QWidget *content : groupWidgets(group))
        {
            if (!content || !(content == focus || content->isAncestorOf(focus)))
                continue;
            if (auto *editor = qobject_cast<ICodeEditor *>(contentFor(content)))
                return editor;
        }
    return nullptr;
}

QList<QWidget *> EditorPart::widgets() const
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return {};
    return groupWidgets(m_groups[m_activeGroup]);
}

workbench::EditorInputPtr EditorPart::inputAt(int tabIndex) const
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size() || tabIndex < 0)
        return nullptr;
    const EditorGroupView &group = m_groups[m_activeGroup];
    if (!group.area || group.empty)
        return nullptr;
    const QList<ads::CDockWidget *> docks = group.area->dockWidgets();
    if (tabIndex >= docks.size())
        return nullptr;
    ads::CDockWidget *dock = docks.at(tabIndex);
    return dock ? m_inputByDockName.value(dock->objectName()) : nullptr;
}

QStringList EditorPart::titles() const
{
    QStringList out;
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return out;
    const EditorGroupView &group = m_groups[m_activeGroup];
    if (!group.area || group.empty)
        return out;
    for (ads::CDockWidget *dock : group.area->dockWidgets())
        if (dock)
            out.append(cleanTabTitle(dock->windowTitle()));
    return out;
}

int EditorPart::currentIndex() const
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return -1;
    const EditorGroupView &group = m_groups[m_activeGroup];
    if (!group.area)
        return -1;
    return group.area->currentIndex();
}

bool EditorPart::activateIndex(int index)
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return false;
    const EditorGroupView &group = m_groups[m_activeGroup];
    if (!group.area)
        return false;
    if (index < 0 || index >= group.area->dockWidgets().size())
        return false;
    group.area->setCurrentIndex(index);
    return true;
    notifyActiveCodeEditorChanged();
}

QString EditorPart::currentTitle() const
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return QString();
    const EditorGroupView &group = m_groups[m_activeGroup];
    if (!group.area)
        return QString();
    ads::CDockWidget *current = group.area->currentDockWidget();
    return current ? cleanTabTitle(current->windowTitle()) : QString();
}

bool EditorPart::hasClosableTab() const
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return false;
    const EditorGroupView &group = m_groups[m_activeGroup];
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
    for (const EditorGroupView &group : m_groups)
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
    for (const EditorGroupView &group : m_groups)
        for (QWidget *content : groupWidgets(group))
            if (content && (content == focus || content->isAncestorOf(focus)))
                return true;
    return false;
}

bool EditorPart::closeCurrent()
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return false;
    const EditorGroupView &group = m_groups[m_activeGroup];
    if (!group.area)
        return false;
    ads::CDockWidget *current = group.area->currentDockWidget();
    if (!current || !current->features().testFlag(ads::CDockWidget::DockWidgetClosable))
        return false;
    // ForceClose 路径（Ctrl+W / 命令）不发 closeRequested，保位要在这里做：关的若是首组
    // 最后一个页签，先插水印页签占住 area，避免 ADS 摘 area 后根分割器方向被改写。
    if (m_activeGroup == 0 && group.area->dockWidgets().size() <= 1)
        (void)holdGroupWithWatermark(m_activeGroup, current);
    current->closeDockWidget();
    return true;
}

// 批量关闭的公共实现：对激活组的页签按谓词筛选，逐个走 dock->closeDockWidget()
// （与 closeCurrent 同一路径，触发 watchTabClose 从 EditorGroupModel 移除 input）。
// 不可关闭的占位/主体页签与脏页签由谓词排除。返回实际关闭数。
int EditorPart::closeTabsWhere(const std::function<bool(int, ads::CDockWidget *)> &accept)
{
    if (m_activeGroup < 0 || m_activeGroup >= m_groups.size())
        return 0;
    const EditorGroupView &group = m_groups[m_activeGroup];
    if (!group.area)
        return 0;
    const QList<ads::CDockWidget *> docks = group.area->dockWidgets();
    int closed = 0;
    for (int i = 0; i < docks.size(); ++i)
    {
        ads::CDockWidget *dock = docks.at(i);
        if (!dock || !dock->features().testFlag(ads::CDockWidget::DockWidgetClosable))
            continue;
        if (!accept(i, dock))
            continue;
        // 同 closeCurrent：ForceClose 不发 closeRequested，关到首组最后一个页签前先保位。
        if (m_activeGroup == 0 && group.area && group.area->dockWidgets().size() <= 1)
            (void)holdGroupWithWatermark(m_activeGroup, dock);
        dock->closeDockWidget();
        ++closed;
    }
    return closed;
}

int EditorPart::closeOtherTabs()
{
    const int current = currentIndex();
    return closeTabsWhere([current](int i, ads::CDockWidget *) { return i != current; });
}

int EditorPart::closeTabsToRight()
{
    const int current = currentIndex();
    return closeTabsWhere([current](int i, ads::CDockWidget *) { return i > current; });
}

int EditorPart::closeAllTabs()
{
    return closeTabsWhere([](int, ads::CDockWidget *) { return true; });
}

int EditorPart::closeSavedTabs()
{
    return closeTabsWhere([this](int, ads::CDockWidget *dock) {
        const workbench::EditorInputPtr input = m_inputByDockName.value(dock->objectName());
        // 无 input 映射（存量仅摆 UI 的页签）视为已保存，可关；有 input 时按 isDirty 判定。
        return !input || !input->isDirty();
    });
}

QWidget *EditorPart::createContent(QWidget *parent)
{
    Q_UNUSED(parent);
    return m_content;
}

} // namespace nextpilot::plotscope::workbench
