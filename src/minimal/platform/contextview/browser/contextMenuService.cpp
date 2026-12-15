#include "platform/contextview/browser/contextMenuService.h"

#include "platform/actions/common/actions.h"               // actions::IMenuService / MenuAction
#include "platform/contextkey/browser/contextKeyService.h" // ContextKeyService
#include "platform/commands/common/commands.h"             // ICommandService（action.trigger 执行命令）

#include <algorithm>

#include <QAction>
#include <QApplication>
#include <QEvent>
#include <QEventLoop>
#include <QFrame>
#include <QKeyEvent>
#include <QLayoutItem>
#include <QPainter>
#include <QScreen>
#include <QToolButton>
#include <QVBoxLayout>

namespace nextpilot::plotscope::workbench {

namespace {
// 逐条对位 VSCode src/vs/base/common/layout.ts:54 layout() 的一维布局：把菜单沿某轴
// 贴近锚点，越界则翻到锚点另一侧（flipped），两向都放不下则贴可视区边缘（overlap）。
// mode=Align 时锚点退化为一条线（水平对齐用），Avoid 时用锚点矩形本身。
enum class AxisPosition
{
    Before, // 菜单在锚点之后（右/下）：从左/上缘起展开
    After,  // 菜单在锚点之前（左/上）：从右/下缘起展开
};
enum class AxisMode
{
    Avoid,
    Align,
};

struct AxisResult
{
    int position; // 相对可视区起点的偏移
    bool flipped;
};

AxisResult layoutAxis(int viewportSize, int viewSize, int anchorOffset, int anchorSize, AxisPosition position,
                      AxisMode mode)
{
    const int afterBoundary = (mode == AxisMode::Align) ? anchorOffset : anchorOffset + anchorSize;
    const int beforeBoundary = (mode == AxisMode::Align) ? anchorOffset + anchorSize : anchorOffset;

    if (position == AxisPosition::Before)
    {
        if (viewSize <= viewportSize - afterBoundary)
            return {afterBoundary, false}; // 期望方向空间够
        if (viewSize <= beforeBoundary)
            return {beforeBoundary - viewSize, true};         // 翻到锚点另一侧
        return {std::max(viewportSize - viewSize, 0), false}; // 超大：贴可视区末端
    }
    if (viewSize <= beforeBoundary)
        return {beforeBoundary - viewSize, false}; // 期望方向（左/上）空间够
    if (viewSize <= viewportSize - afterBoundary && beforeBoundary < viewSize / 2)
        return {afterBoundary, true}; // 翻到锚点另一侧
    return {0, false};                // 超大：贴可视区起点
}

// E3 外观②：菜单分组分隔线（对位基准 contextMenuService.ts 的 Separator.join 语义：
// IMenuService 项在 group 边界处插入分隔）。承载为哨兵 id 的空 IAction，由
// ContextViewWidget::render 画成水平线（ActionBar 不产生视图项）。
constexpr const char *kSeparatorActionId = "menu.separator";
base::IAction separatorAction()
{
    base::IAction action;
    action.id = QString::fromLatin1(kSeparatorActionId);
    return action;
}
bool isSeparatorAction(const base::IAction &action) { return action.id == QLatin1String(kSeparatorActionId); }

} // namespace

MenuLayoutResult layoutMenuInScreen(const QRect &anchor, const QSize &menuSize, const QRect &screenAvailable,
                                    AnchorAlignment alignment)
{
    MenuLayoutResult result{anchor.topLeft(), false, false};
    if (menuSize.isEmpty() || screenAvailable.isEmpty())
        return result;

    // 水平：对位 layout2d 的 horizontalAnchor = {anchor.left, anchor.width, mode:Align}。
    //   LEFT → position:Before（左缘贴锚点左缘向右展开）；RIGHT → After（右缘贴锚点右缘向左展开）。
    // 垂直：对位 verticalAnchor = {anchor.top, anchor.height, position:Before(BELOW)}，
    //   菜单固定向下展开，下方不够则翻到锚点上方。
    const AxisResult h =
        layoutAxis(screenAvailable.width(), menuSize.width(), anchor.left() - screenAvailable.left(), anchor.width(),
                   alignment == AnchorAlignment::LEFT ? AxisPosition::Before : AxisPosition::After, AxisMode::Align);
    const AxisResult v = layoutAxis(screenAvailable.height(), menuSize.height(), anchor.top() - screenAvailable.top(),
                                    anchor.height(), AxisPosition::Before, AxisMode::Avoid);

    result.topLeft = QPoint(screenAvailable.left() + h.position, screenAvailable.top() + v.position);
    result.flippedHorizontally = h.flipped;
    result.flippedVertically = v.flipped;
    return result;
}

// ---- ContextViewWidget：对位基准 ContextView DOM 浮层（contextView.ts）----
// 独立 QWidget（Qt::Popup 对位 DOM 浮层），内部用 ActionBar 渲染 delegate.getActions()
// （对位基准 ActionBar widget 是菜单项的真正 renderer，不是 QMenu）。

ContextViewWidget::ContextViewWidget(QWidget *parent) : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint)
{
    setObjectName(QStringLiteral("contextView.widget"));
    // 对位基准 monaco-menu 菜单容器有实底背景与边框；本 widget 是 Popup|Frameless，
    // Qt 默认不绘制背景，按钮又 autoRaise 扁平，导致菜单文字直接透到其下的编辑器正文（实机对比 A2）。
    // 显式开不透明背景 + 跟随主题的 QPalette（WorkbenchThemeService 给 qApp 设过 palette），
    // 不硬编码颜色、不引入跨层 theme 依赖（platform 层只读 palette）。
    setAutoFillBackground(true);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    QPalette pal = palette();
    pal.setBrush(QPalette::Window, QBrush(pal.color(QPalette::Window)));
    setPalette(pal);

    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(4, 4, 4, 4);
    m_layout->setSpacing(0);
    // ActionBar 容器是本 widget：QAction parent 归它，生命周期随视图。
    m_actions = new base::ActionBar(this, this);
    setAttribute(Qt::WA_DeleteOnClose, false); // 生命周期由 handler 持有
}

void ContextViewWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.fillRect(rect(), palette().color(QPalette::Window));
    // 1px 边框对位基准菜单容器的 .monaco-menu-container 边界。
    const QColor border = palette().color(QPalette::Mid);
    painter.setPen(QPen(border, 1));
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
}

ContextViewWidget::~ContextViewWidget() = default;

void ContextViewWidget::render(const std::vector<base::IAction> &actions, AnchorAlignment alignment)
{
    m_actions->clear();
    while (QLayoutItem *item = m_layout->takeAt(0))
        delete item->widget();

    // E3 外观②：分隔线项不进 ActionBar（无触发职责），单独画水平线。
    std::vector<base::IAction> itemActions;
    std::vector<int> itemPositions; // itemActions[i] 在 actions 中的下标
    for (int i = 0; i < int(actions.size()); ++i)
    {
        if (!isSeparatorAction(actions.at(i)))
        {
            itemActions.push_back(actions.at(i));
            itemPositions.push_back(i);
        }
    }

    const QList<QAction *> qas = m_actions->push(QList<base::IAction>(itemActions.begin(), itemActions.end()));
    for (int i = 0; i < int(actions.size()); ++i)
    {
        const base::IAction &item = actions.at(i);
        if (isSeparatorAction(item))
        {
            // 分组分隔线（对位基准 monaco-menu 的 separator）：1px 水平线，上下留隙。
            auto *line = new QFrame(this);
            line->setObjectName(QStringLiteral("contextView.separator"));
            line->setFrameShape(QFrame::HLine);
            line->setFrameShadow(QFrame::Sunken);
            line->setFixedHeight(1);
            m_layout->addWidget(line);
            continue;
        }
        const int itemIdx = int(std::find(itemPositions.begin(), itemPositions.end(), i) - itemPositions.begin());
        if (itemIdx >= int(qas.size()))
            continue;
        QAction *qa = qas.at(itemIdx);
        // QToolButton 承载基准 ActionBar 的 viewItem（QAction 是数据+触发器，需可见视图项）。
        auto *btn = new QToolButton(this);
        btn->setDefaultAction(qa);
        btn->setToolButtonStyle(Qt::ToolButtonTextOnly);
        // 对位基准 monaco-menu 项：默认透明、hover 时用菜单项高亮底色。
        // autoRaise 扁平 + 父 widget 无背景时会让文字透到正文；父 widget 已有实底后，
        // 这里保留 hover 高亮（palette(highlight) 跟随主题），左对齐并留内边距。
        btn->setAutoRaise(true);
        btn->setStyleSheet(
            QStringLiteral("QToolButton{border:0;padding:4px 12px;text-align:left;background:transparent;}"
                           "QToolButton:hover{background:palette(highlight);color:palette(highlighted-text);}"));
        m_layout->addWidget(btn);

        if (base::isSubmenuAction(item))
        {
            // 对位基准 SubmenuEntryActionViewItem：submenu 项带展开箭头，点击弹子层 ContextView
            // （不是直接触发 run——基准 SubmenuAction.run 为空，展开由 viewItem 承担）。
            btn->setText(item.text + QStringLiteral(" \u25B8")); // ▸
            const std::vector<base::IAction> children = *item.actions;
            connect(btn, &QToolButton::clicked, this, [this, btn, children]() { showSubmenu(btn, children); });
        }
        else
        {
            // 对位基准 MenuEntryActionViewItem：触发后本项选中、关闭整条菜单链。
            connect(qa, &QAction::triggered, this, [this]() {
                ContextViewWidget *root = m_root ? m_root : this;
                root->m_cancelled = false; // 选中项（含子层项）= 非取消；对位 onHide(didCancel=false)
                root->close();
            });
        }
    }
    m_alignment = alignment;
    if (alignment == AnchorAlignment::RIGHT)
        setLayoutDirection(Qt::RightToLeft);
}

// 对位基准 DropdownMenuActionViewItem.show / SubmenuEntryActionViewItem：以按钮为锚点弹出
// 子层 ContextView，渲染 SubmenuAction.actions；子层递归支持再下一层 submenu。
void ContextViewWidget::showSubmenu(QToolButton *button, const std::vector<base::IAction> &children)
{
    closeSubView();
    auto *sub = new ContextViewWidget(this);
    sub->setRoot(m_root ? m_root : this);
    sub->render(children, AnchorAlignment::LEFT);
    m_subView = sub;
    // 锚点 = 按钮右缘（对位基准菜单项 hover/click 在右侧展开子菜单）。
    const QRect btnGeom = button->rect();
    QPoint topLeft = button->mapToGlobal(btnGeom.topRight());
    sub->showAt(QRect(topLeft, QSize(1, btnGeom.height())));
}

void ContextViewWidget::closeSubView()
{
    if (m_subView)
    {
        m_subView->close();
        m_subView.clear();
    }
}

void ContextViewWidget::showAt(const QRect &anchor)
{
    // 对位基准 ContextView._reposition → layout2d：用锚点所在屏幕的可视区（对位基准
    // containerWindow），对 X/Y 双轴收敛。IL2K1V：此前只翻 Y、X 直接 move，编辑器
    // 最大化时 ⋮ 锚点贴屏幕右缘 → 菜单整体飞出屏幕；此处交给 layoutMenuInScreen。
    QScreen *screen = QGuiApplication::screenAt(anchor.center());
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    const QRect available = screen ? screen->availableGeometry() : QRect();

    const MenuLayoutResult layout = layoutMenuInScreen(anchor, sizeHint(), available, m_alignment);
    move(layout.topLeft);
    show();
    raise();
    activateWindow();
    setFocus();
}

int ContextViewWidget::actionCount() const { return m_actions ? m_actions->count() : 0; }

bool ContextViewWidget::eventFilter(QObject *watched, QEvent *event)
{
    // blockMouse：菜单外鼠标按下关闭（对位基准 ContextMenuHandler 的全屏 block div）。
    if (event->type() == QEvent::MouseButtonPress)
    {
        auto *w = qobject_cast<QWidget *>(watched);
        if (w && w != this && !isAncestorOf(w))
            close();
    }
    return QWidget::eventFilter(watched, event);
}

void ContextViewWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape)
    {
        close();
        return; // 对位基准 onKeyDown Esc → hide(didCancel=true)
    }
    QWidget::keyPressEvent(event);
}

void ContextViewWidget::closeEvent(QCloseEvent *event)
{
    closeSubView(); // 级联关闭子层（对位基准 dispose 递归销毁子菜单 view item）
    QWidget::closeEvent(event);
    Q_EMIT closed();
}

// ---- ContextMenuHandler：对位基准 contextMenuHandler.ts:45 ----

ContextMenuHandler::ContextMenuHandler(QObject *parent) : QObject(parent) {}

ContextMenuHandler::~ContextMenuHandler() { hideContextMenu(); }

bool ContextMenuHandler::showContextMenu(const IContextMenuDelegate &delegate)
{
    const auto actions = delegate.getActions();
    if (actions.empty())
        return false; // 对位基准：无动作直接返回 false

    hideContextMenu();
    m_view = new ContextViewWidget();
    m_view->render(actions, delegate.anchorAlignment());

    // blockMouse：对位基准把 block div 挂到 document，拦截全局 mousedown。
    if (delegate.blockMouse())
        qApp->installEventFilter(m_view);

    // 对位基准 showContextView(...) + onHide(didCancel) 事件回路。
    // C++ 承载（Promise→同步，dialogs §3.1 已登记）：模态 exec 保证 delegate 在菜单存活期有效，
    // 关闭后同步回调 delegate.onHide(didCancel)——否则栈 delegate 在非模态返回后即悬垂。
    m_view->showAt(delegate.getAnchor());
    // 事件回路：blockMouse/Esc/QAction 触发 → close → closed() → quit。
    // 对位基准 ContextView 的事件驱动 hide（C++ 承载 Promise→同步，dialogs §3.1）。
    QEventLoop loop;
    connect(m_view, &ContextViewWidget::closed, &loop, &QEventLoop::quit);
    loop.exec();

    const bool didCancel = m_view->wasCancelled();
    qApp->removeEventFilter(m_view);
    delegate.onHide(didCancel);
    delete m_view;
    m_view = nullptr;
    return true;
}

void ContextMenuHandler::hideContextMenu()
{
    if (m_view)
    {
        m_view->close();
        delete m_view;
        m_view = nullptr;
    }
}

// ---- ContextMenuService：对位基准 contextMenuService.ts:20 ----

ContextMenuService::ContextMenuService(actions::IMenuService *menuService,
                                       commands::ContextKeyService *contextKeyService,
                                       commands::ICommandService *commandService)
    : m_handler(new ContextMenuHandler(this)), m_menuService(menuService), m_contextKeyService(contextKeyService),
      m_commandService(commandService)
{
}

// 对位基准 ContextMenuMenuDelegate.transform（contextMenuService.ts:81-101）：
//   target = getFlatContextMenuActions(menuService.getMenuActions(menuId, cks, options))
//   return delegate.getActions ? Separator.join(delegate.getActions(), target) : target
// 本仓 MenuAction 摊平即 getFlatContextMenuActions 的结果；Separator 在 C++ 承载里
// 不产生视图项（ActionBar 无 separator 实体），故直接拼接：extra 在前、menu 项在后。
// 对位基准 createActionViewItem（menuEntryActionViewItem.ts:669）：MenuAction 递归转 IAction；
// SubmenuItemAction（a.submenu 非空）转成 base::SubmenuAction，其 children 递归同构。
static base::IAction toAction(const actions::MenuAction &a, commands::ICommandService *cmdSvc)
{
    if (!a.submenu.isEmpty())
    {
        std::vector<base::IAction> children;
        children.reserve(a.submenu.size());
        for (const auto &child : a.submenu)
            children.push_back(toAction(child, cmdSvc));
        return base::SubmenuAction(a.command.isEmpty() ? QStringLiteral("submenuitem.") + a.label : a.command, a.label,
                                   std::move(children));
    }
    base::IAction action;
    action.id = a.command;
    action.text = a.label;
    // 对位基准 MenuItemAction.run → commandService.executeCommand(command.id)。
    action.trigger = [cmdSvc, id = a.command]() {
        if (cmdSvc)
            (void)cmdSvc->executeCommand(id, QVariantMap{});
    };
    return action;
}

std::vector<base::IAction> ContextMenuService::transformActions(const IContextMenuMenuDelegate &delegate) const
{
    std::vector<base::IAction> result = delegate.getActions(); // prepend 额外项

    if (m_menuService && !delegate.menuId().isEmpty())
    {
        const QList<actions::MenuAction> menuActions =
            m_menuService->getMenuActions(delegate.menuId(), m_contextKeyService);
        // 对位基准 getFlatContextMenuActions 的分组拼接（IMenuService 按组返回 Separator）：
        // group 变化即插分隔线；同组内不插。group 为空的项归"无组"，相邻空组间不插。
        QString lastGroup;
        bool haveLastGroup = false;
        for (const auto &a : menuActions)
        {
            if (haveLastGroup && a.group != lastGroup)
                result.push_back(separatorAction());
            lastGroup = a.group;
            haveLastGroup = true;
            result.push_back(toAction(a, m_commandService));
        }
    }
    return result;
}

void ContextMenuService::showContextMenu(const IContextMenuDelegate &delegate)
{
    // 对位基准 contextMenuService.ts:56-72：handler 返回 didShow 时 fire show，
    // handler 的 onHide 内 fire hide。C++ 承载：模态事件回路，show 发生在回路前、
    // hide 在回路后；两事件都照基准各 fire 一次。
    const bool didShow = m_handler->showContextMenu(delegate);
    if (didShow)
        m_onShow.fire();
    m_onHide.fire();
}

void ContextMenuService::showContextMenu(const IContextMenuMenuDelegate &menuDelegate)
{
    // 对位基准 contextMenuService.ts:58：先 transform，再走与 IContextMenuDelegate 同一条 handler。
    struct Transformed final : IContextMenuDelegate
    {
        Transformed(const IContextMenuMenuDelegate &source_, std::vector<base::IAction> actions_)
            : source(source_), actions(std::move(actions_))
        {
        }
        const IContextMenuMenuDelegate &source;
        std::vector<base::IAction> actions;
        QRect getAnchor() const override { return source.getAnchor(); }
        std::vector<base::IAction> getActions() const override { return actions; }
        void onHide(bool didCancel) const override { source.onHide(didCancel); }
        AnchorAlignment anchorAlignment() const override { return source.anchorAlignment(); }
        bool blockMouse() const override { return source.blockMouse(); }
    } delegate(menuDelegate, transformActions(menuDelegate));
    showContextMenu(static_cast<const IContextMenuDelegate &>(delegate));
}

} // namespace nextpilot::plotscope::workbench
