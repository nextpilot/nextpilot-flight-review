#include "titlebar/titlebarPart.h"

#include "platform/actions/common/actions.h"
#include "platform/actions/common/actions.h"
#include "platform/commands/common/commands.h"
#include "workbench/services/extensions/common/extensionDescriptionRegistry.h"
#include "workbench/services/extensions/common/extensions.h"
#include "platform/theme/common/themeService.h"

#include "base/browser/ui/actionbar/actionbar.h"
#include "platform/theme/common/iconRegistry.h"

#include "SARibbonBar.h"
#include "SARibbonButtonGroupWidget.h"
#include "SARibbonMainWindow.h"
#include "SARibbonSystemButtonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonGallery.h"
#include "SARibbonGalleryGroup.h"
#include "SARibbonPanel.h"
#include "SARibbonTabBar.h"
#include "SARibbonToolButton.h"
#include "SARibbonTitleIconWidget.h"

#include <QAction>
#include <QEvent>
#include <QObject>
#include <QJsonDocument>
#include <QFile>
#include <QIcon>
#include "workbench/services/themes/browser/workbenchThemeService.h"
#include <QKeySequence>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QToolButton>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

namespace {
// 图标名 -> QIcon。资源由外壳统一管理（:/icons/<name>.svg）。
// ribbon 按钮图标同样走 ThemeIcon + token：否则深色主题下图标仍是浅色主题的灰。
QIcon iconFor(const QString &name) { return WorkbenchThemeService::iconFor({name}); }

// VSCode Layout Controls 的四个 codicon 图元，按 16×16 逻辑网格直接绘制。
// 走位图（QIcon / QSvgRenderer）在 1.25 缩放下会出现图元底边丢失，
// 直接画路径可保证任意 dpr 下边框闭合。
// 形状逐点复刻基准 codicon（@vscode/codicons 0.0.36 的同名 SVG：fill currentColor
// + 反向子路径剖空）：layout-sidebar-left / layout-sidebar-right / layout-panel /
// layout 及其 *-off 变体。on 态 = 1px 切角外框挖一个格洞（留出实心区域条）；
// off 态挖两个格洞，只剩外框 + 分隔线勾出区域位置（基准 *-off 没有斜线）。
// 三个显隐按钮按 dock 当前状态切换两套图元，语义对位 layoutActions.ts 的
// icon + toggled.icon（如 panelLeftOffIcon / panelLeftIcon）。
void paintLayoutGlyph(QPainter &painter, const QRectF &rect, const QString &name, const QColor &color)
{
    const qreal k = rect.width() / 16.0;
    const auto pt = [&](qreal x, qreal y) { return QPointF(rect.left() + x * k, rect.top() + y * k); };
    const auto cell = [&](qreal x1, qreal y1, qreal x2, qreal y2) { return QRectF(pt(x1, y1), pt(x2, y2)); };

    QPainterPath path;
    path.setFillRule(Qt::OddEvenFill); // 对位 codicon SVG 的剖空语义

    // 外边界：M2 1 L14 1 L15 2 L15 14 L14 15 L2 15 L1 14 L1 2 Z（四角 1px 切角）。
    QPolygonF frame;
    frame << pt(2, 1) << pt(14, 1) << pt(15, 2) << pt(15, 14) << pt(14, 15) << pt(2, 15) << pt(1, 14) << pt(1, 2);
    path.addPolygon(frame);
    path.closeSubpath();

    const bool off = name.endsWith(QLatin1String("Off"));
    const QString base = off ? name.left(name.size() - 3) : name;
    // 洞的坐标逐点取自 codicon SVG 的 path 子路径。
    if (base == QLatin1String("layoutSidebarLeft"))
    {
        path.addRect(cell(7, 2, 14, 14)); // 开态唯一洞：右侧格 → 左栏实心条
        if (off)
            path.addRect(cell(2, 2, 6, 14)); // 关态再挖左格 → 只剩竖分隔线 @x6..7
    }
    else if (base == QLatin1String("layoutSidebarRight"))
    {
        path.addRect(cell(2, 2, 9, 14));
        if (off)
            path.addRect(cell(10, 2, 14, 14)); // 分隔线 @x9..10
    }
    else if (base == QLatin1String("panel"))
    {
        path.addRect(cell(2, 2, 14, 10));
        if (off)
            path.addRect(cell(2, 11, 14, 14)); // 分隔线 @y10..11
    }
    else if (base == QLatin1String("layoutConfigure"))
    {
        // codicon layout：三格全是 1px 空心环（外多边形 + 内矩形洞），无实心填充。
        const auto ring = [&path, &pt](std::initializer_list<QPointF> outline, const QRectF &hole) {
            path.addPolygon(QPolygonF(outline));
            path.closeSubpath();
            path.addRect(hole);
        };
        // 左竖条环：M3 2 L2 3 V13 L3 14 H7 L8 13 V3 L7 2 Z
        ring({pt(3, 2), pt(7, 2), pt(8, 3), pt(8, 13), pt(7, 14), pt(2, 14), pt(2, 13), pt(2, 3)}, cell(3, 3, 7, 13));
        // 右上格环：M10 3 L11 2 H14 L15 3 V6 L14 7 H11 L10 6 Z
        ring({pt(10, 3), pt(11, 2), pt(14, 2), pt(15, 3), pt(15, 6), pt(14, 7), pt(11, 7), pt(10, 6)},
             cell(11, 3, 14, 6));
        // 右下格环：M10 10 L11 9 H14 L15 10 V13 L14 14 H11 L10 13 Z
        ring({pt(10, 10), pt(11, 9), pt(14, 9), pt(15, 10), pt(15, 13), pt(14, 14), pt(11, 14), pt(10, 13)},
             cell(11, 10, 14, 13));
    }

    painter.fillPath(path, color);
}

class LayoutGlyphButton : public QToolButton
{
public:
    LayoutGlyphButton(const QString &onIcon, const QString &offIcon, QWidget *parent)
        : QToolButton(parent), m_onName(onIcon), m_offName(offIcon)
    {
        setAutoRaise(true);
        setCursor(Qt::ArrowCursor);
    }

    // 关闭态图标为空表示这是瞬时按钮（如「自定义布局」），不随状态换图。
    void setOn(bool on)
    {
        if (m_offName.isEmpty() || on == m_on)
            return;
        m_on = on;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        // 先让样式画 hover / pressed / checked 背景。
        QToolButton::paintEvent(event);

        const QString &name = (m_on || m_offName.isEmpty()) ? m_onName : m_offName;
        if (name.isEmpty())
            return;
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QRectF box((width() - 16) / 2.0, (height() - 16) / 2.0, 16, 16);
        paintLayoutGlyph(painter, box, name, WorkbenchThemeService::themeColor(QStringLiteral("foreground")));
    }

private:
    QString m_onName;
    QString m_offName;
    bool m_on = true;
};

// 图库（SARibbonGalleryGroup 是 QListView）的底色吃 palette Base：不灌就会露出
// 系统浅色底，即数据页「数据源」组那块白方块。条目文字另有 QSS `::item`
// 管（见 applyTheme 的选择器），palette 的 Text 压不到那条绘制路径。
void applyGalleryPalette(SARibbonGalleryGroup *group)
{
    if (!group)
        return;
    QPalette palette = group->palette();
    const QColor base = WorkbenchThemeService::themeColor(QStringLiteral("dropdown.background"));
    palette.setColor(QPalette::Base, base);
    palette.setColor(QPalette::Disabled, QPalette::Base, base);
    group->setPalette(palette);
    if (group->viewport())
        group->viewport()->update();
}

// 组内条目超出图库一行可见列数时的呈现：以分组标题命名的大按钮 + 下拉菜单。
// 菜单项就是组内全部 action（已各自接好命令回调），点菜单项与点按钮等价；
// 因此能点到的项不取决于图库面板在窄窗口里的宽度分配。
void addGalleryDropdown(SARibbonPanel *panel, const QString &title, const QList<QAction *> &actions)
{
    if (!panel || actions.isEmpty())
        return;
    QAction *host = new QAction(title.isEmpty() ? actions.first()->text() : title, panel);
    host->setIcon(actions.first()->icon());
    panel->addLargeAction(host);
    QMenu *menu = new QMenu(panel);
    for (QAction *action : actions)
        menu->addAction(action);
    for (SARibbonToolButton *button : panel->findChildren<SARibbonToolButton *>())
    {
        if (button->defaultAction() != host)
            continue;
        button->setMenu(menu);
        button->setPopupMode(QToolButton::InstantPopup);
        break;
    }
}
} // namespace

BrowserTitlebarPart::BrowserTitlebarPart() : Part(QStringLiteral("workbench.titlebar")) {}

void BrowserTitlebarPart::applyTheme(const nextpilot::plotscope::workbench::IThemeService &theme)
{
    if (!m_bar)
        return;
    const QString panel = theme.color(QStringLiteral("dropdown.background")).name();
    // 面板分隔线用基准的 panel.border（#808080 35%），不再借用树缩进参考线色。
    const QString panelBorder = theme.color(QStringLiteral("panel.border")).name();
    // 按钮悬停底色沿用原来的浅灰阶，语义与边框分开，避免跟着边框一起变淡。
    const QString hoverBg = theme.color(QStringLiteral("tree.indentGuidesStroke")).name();
    // 分组标题（面板名）必须用不透明前景色：descriptionForeground 在深色下是
    // #CCCCCCB3（70% 透明），压在 #252526 上会洗成灰、分辨不出。
    const QString textDim = theme.color(QStringLiteral("foreground")).name();
    const QString text = theme.color(QStringLiteral("foreground")).name();
    const QString accent = theme.color(QStringLiteral("focusBorder")).name();
    const QString accentText = theme.color(QStringLiteral("button.foreground")).name();
    // SARibbon 自己用 palette 画页签文字与分隔，QSS 管不到那层；这里把 token 色直接灌进
    // palette，深色/浅色切换时页签文字、按钮文字才有稳定对比。
    QPalette ribbonPalette = m_bar->palette();
    ribbonPalette.setColor(QPalette::WindowText, QColor(text));
    ribbonPalette.setColor(QPalette::Text, QColor(text));
    ribbonPalette.setColor(QPalette::ButtonText, QColor(text));
    ribbonPalette.setColor(QPalette::Highlight, QColor(accent));
    ribbonPalette.setColor(QPalette::HighlightedText, QColor(accentText));
    ribbonPalette.setColor(QPalette::Window, QColor(panel));
    m_bar->setPalette(ribbonPalette);
    // 页签文字由 QTabBar 风格绘制，吃的是 tab bar 自己的 palette（父级 palette 传不到已被
    // SARibbon 显式设过 palette 的子控件），所以单独再灌一遍。
    if (SARibbonTabBar *tabs = m_bar->ribbonTabBar())
    {
        QPalette tabsPalette = tabs->palette();
        tabsPalette.setColor(QPalette::WindowText, QColor(text));
        tabsPalette.setColor(QPalette::ButtonText, QColor(text));
        tabsPalette.setColor(QPalette::Text, QColor(text));
        tabs->setPalette(tabsPalette);
        tabs->update();
    }
    // SARibbon 专属覆盖：设给 SARibbonBar 自身（它自绘，全局 QSS 压不住）。
    // 选择器归本部件，WorkbenchThemeService 只提供 token 实色。
    m_bar->setStyleSheet(QStringLiteral(R"(
SARibbonBar { background: %1; color: %4; }
SARibbonTabBar { background: transparent; color: %4; }
/* SARibbon 自带主题把未选中页签写成 text-disabled（深色下就是灰），必须用同等
   具体度的选择器覆盖，否则页签名在深色底上分辨率不足。 */
SARibbonTabBar::tab { color: %4; }
SARibbonTabBar::tab:!selected { color: %4; border: 1px solid transparent; }
SARibbonTabBar::tab:selected { color: %4; }
SARibbonTabBar::tab:hover:!selected { color: %4; }
SARibbonCategory { background: %1; }
SARibbonCategory > QWidget { background: transparent; }
/* 分组线不要自己再画一遍：SARibbon 的 SARibbonSeparatorWidget 已经在分组左缘
   画了 1px 竖线（其背景取 `color`），外面再加 border-right 就成了两条线。
   这里只把那条 widget 的线色换成主题 token。 */
SARibbonPanel { background: %1; border: none; }
SARibbonPanel > SARibbonSeparatorWidget { color: %2; }
SARibbonPanelLabel { color: %3; background: transparent; }
SARibbonToolButton { color: %4; background: transparent; border: 1px solid transparent; }
SARibbonToolButton:hover { background: %7; color: %4; }
SARibbonToolButton:checked { background: %5; color: %6; }
/* 图库（数据源 / 应用）：SARibbonGalleryGroup 是 QListView，底色与条目文字都吃
   palette（QSS 的 `color` 只落到 WindowText，压不住条目绘制用的 Text）。底色/前景
   由 applyGalleryPalette() 灌，QSS 只留边框与圆角——带 background 的规则会把
   palette 重新覆盖一遍，反而让条目文字回到 SARibbon 自带那套灰。 */
SARibbonGallery { background: transparent; border: none; }
SARibbonGalleryGroup { border: 1px solid %2; border-radius: 3px; }
/* 条目由 delegate 走 CE_ItemViewItem 绘制：只有 ::item 子控件的前景色能压到这条路径
   （直接写在视图上的 `color` 只落到 WindowText，条目仍是黑字，深色下看不见）。 */
SARibbonGalleryGroup::item { color: %4; }
/* 右侧上/下/更多三个箭头是 SARibbonGalleryButton（QToolButton 子类），
   对象名是实例名，选择器必须写类名；底色不透明仍是系统浅色，会留白块。 */
SARibbonGalleryButton { background: transparent; border: none; color: %4; }
SARibbonGalleryButton:hover { background: %7; }
)")
                             .arg(panel, panelBorder, textDim, text, accent, accentText, hoverBg));
    // 已存在的图库（改主题时不重建的那批）补灌一次；重建路径在 rebuild() 里逐组补。
    for (SARibbonGalleryGroup *group : m_bar->findChildren<SARibbonGalleryGroup *>())
        applyGalleryPalette(group);
}

void BrowserTitlebarPart::attach(SARibbonBar *bar)
{
    if (bar)
        m_bar = bar;
}

SARibbonBar *BrowserTitlebarPart::bar() const { return m_bar.data(); }

bool BrowserTitlebarPart::whenVisible(const QString &when) const
{
    // 空表达式=恒真；没有求值器时一律可见（headless/测试环境不崩）。
    return when.isEmpty() || !m_whenEval || m_whenEval(when);
}

QWidget *BrowserTitlebarPart::createContent(QWidget *)
{
    // 容器就是宿主的 SARibbonBar，本部件不新建控件。
    return m_bar.data();
}

void BrowserTitlebarPart::createRibbon(SARibbonBar *ribbon)
{
    if (!ribbon)
        return;
    if (bar() == ribbon)
        return;
    attach(ribbon);
    // 结构层交给 SARibbon：页签溢出、键盘导航、面板布局都是它的事。
    // 紧凑单行风格（SARibbon 主推的 Compact 形态）：
    // setRibbonStyle(Compact) 内部会自动 setTabOnTitle(isCompactStyle())=true，
    // 页签画进标题行、与拖拽带共用一条，不再单独占一行。应用名文字用
    // setTitleVisible(false) 关掉（对位 VSCode 无独立应用名行）。
    ribbon->setRibbonStyle(SARibbonBar::RibbonStyleCompactSingleRow);
    // 对位 VSCode：title bar 保持一条 30px（对位 VSCode 无 command center
    // 的 DEFAULT_CUSTOM_TITLEBAR_HEIGHT）。titleBarHeight 必须保持非 0：Windows
    // nativeEvent 的 WM_NCHITTEST 在 <=0 时恒不返回 HTCAPTION，Linux SAFramelessHelper
    // 用 eventPosY<titleHeight 判定拖拽；setTitleVisible(false) 只关标题文字绘制、
    // 不动高度，故拖拽/双击最大化不受影响。
    ribbon->setTitleVisible(false);
    ribbon->setTitleBarHeight(30, true);
    ribbon->setTabBarHeight(26);
    // 收缩能力：双击页签可把面板收起只留页签行。
    // 右下角 chevron 在 UseRibbonFrame 下会和窗口的关闭按钮叠在一起（见截图），
    // 因此不显示它——折叠功能仍在（双击页签）。
    ribbon->showMinimumModeButton(false);
    ribbon->setTabDoubleClickToMinimumMode(true);
    ribbon->setPanelTitleHeight(14);
    // 分组标题画在面板底边内，category 高度必须把它算进去。
    ribbon->setEnableShowPanelTitle(true);
    ribbon->setPanelToolButtonIconSize(QSize(18, 18), QSize(26, 26));
    ribbon->setPanelSpacing(3);
    ribbon->setCategoryHeight(78, true);

    // 左上角默认带一个空 application button，留白很难看——藏掉。
    if (auto *ab = ribbon->applicationButton())
        ab->hide();

    // 标题栏左上角应用图标（对位 VSCode 窗口图标 / SARibbon 原生 titleIconWidget）：
    // 用官方 logo，走 SARibbon 原生图标位——布局时它在最左侧、与页签/系统按钮同一
    // 标题行、高度按 titleBarHeight 缩放，且被排除在拖拽判定之外（点图标不拖动窗口）。
    // 同时设到窗口本身，让任务栏/Alt+Tab 也用同一图标。
    const QIcon appIcon(QStringLiteral(":/icons/appicon.png"));
    if (!appIcon.isNull())
    {
        ribbon->setTitleIconVisible(true);
        if (auto *titleIcon = ribbon->titleIconWidget())
            titleIcon->setIcon(appIcon);
        if (QWidget *win = ribbon->window())
            win->setWindowIcon(appIcon);
    }

    // 标题栏右侧 Layout Controls（VSCode workbench.layoutControl.type=both）：
    // 左栏/底面板/右栏显隐开关 + 布局下拉。装在 rightButtonGroup（tab 行右端），
    // 挂在窗口系统按钮左侧，位置与 VSCode 标题栏右侧一致。只装一次。
    installLayoutControls();

    rebuild();
}

void BrowserTitlebarPart::installLayoutControls()
{
    // 对位 VSCode 1.148 `workbench.layoutControl.type=both` 的标题栏右侧 4 项：
    //   Toggle Primary Side Bar → Toggle Panel → Toggle Secondary Side Bar → Customize Layout（最右，
    //   下拉）。前三个是 LayoutControlMenu group:navigation 的显隐开关（order 0/1/2）。
    // 承载：SARibbon 系统按钮栏 SASystemButtonBar 自带 SASystemButtonGroup（最小化按钮左侧、
    // 高度等于整条标题栏）。把按钮 addWidget 进这块 group，就与最小/最大/关闭**同一行、同高**，
    // 这正是 VSCode layout control 与 window control 同处标题栏的布局——不再用事件过滤器挪
    // rightButtonGroup（那条路 y 来自 ribbon tab 行，必然与系统按钮行错位、尺寸也不成套）。
    if (!bar() || !m_layoutToggles.isEmpty())
        return;
    auto *mainWindow = qobject_cast<SARibbonMainWindow *>(bar()->window());
    if (!mainWindow)
        return;
    SARibbonSystemButtonBar *sysbar = mainWindow->windowButtonBar();
    if (!sysbar)
        return;

    // 系统按钮栏会随标题栏高度变化；标题带恢复 30px 后，系统按钮栏高度随之等于
    // titleBarHeight()，qMax(20,...) 是 SARibbon sizeHint 的兜底下限。按钮高度**不**按它
    // 固定：SARibbonButtonGroupWidget 是 QToolBar，只有放开高度它才会把成员撑满按钮栏，
    // 固定高度会溢出工具栏、底部被裁掉（图元缺底边的根因之一）。
    const int barHeight = qMax(20, sysbar->windowTitleHeight());

    struct ControlSpec
    {
        const char *partKey;
        const char *commandId;
        const char *iconName;
        const char *iconNameOff; // 关闭态图标；空表示瞬时按钮，不随状态换图
        const char *tooltip;
    };
    // 顺序照官方基准：三个显隐按钮在前（LayoutControlMenu group:navigation 的 order
    // 0/1/2），Customize Layout 固定**最右**——VSCode 官方文档 custom-layout 明确
    // "The rightmost button brings up the Customize Layout dropdown"，官方截图
    // toggle-UI-visibility.png 同序。三个显隐按钮各带一对「开 / 关」图标，
    // 对位 VSCode 的 *Off codicon 变体。
    static const ControlSpec kSpecs[] = {
        {"Sidebar", "workbench.action.toggleSidebarVisibility", "layoutSidebarLeft", "layoutSidebarLeftOff",
         "显示/隐藏侧边栏"},
        {"Panel", "workbench.action.togglePanel", "panel", "panelOff", "显示/隐藏底部面板"},
        {"AuxiliaryBar", "workbench.action.toggleAuxiliaryBar", "layoutSidebarRight", "layoutSidebarRightOff",
         "显示/隐藏辅助栏"},
        {"ConfigureLayout", "workbench.action.customizeLayout", "layoutConfigure", "", "自定义布局..."},
    };

    for (const ControlSpec &spec : kSpecs)
    {
        auto *button = new LayoutGlyphButton(QLatin1String(spec.iconName), QLatin1String(spec.iconNameOff), sysbar);
        button->setObjectName(QStringLiteral("ps.layoutControl.%1").arg(QLatin1String(spec.partKey)));
        // tooltip 是 UTF-8 中文字面量：QLatin1String 按 Latin-1 逐字节解读会乱码。
        button->setToolTip(QString::fromUtf8(spec.tooltip));
        // 宽度与系统按钮同口径（windowButtonWidth）；高度**不**固定：SARibbonButtonGroupWidget
        // 是 QToolBar，只有放开高度它才会把成员撑满按钮栏，固定高度会溢出工具栏被裁掉。
        button->setFixedWidth(sysbar->windowButtonWidth());
        button->setMinimumHeight(16);
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        const QString partKey = QLatin1String(spec.partKey);
        const QString commandId = QLatin1String(spec.commandId);
        QObject::connect(button, &QToolButton::clicked, button, [this, partKey, commandId]() {
            // 与 ribbon 页内按钮同一条意图路径：commandId 供计数/诊断，执行按 commandId。
            bumpTrigger(commandId);
            if (m_dispatch)
                m_dispatch(commandId, commandId, QString());
            // 命令执行后按真实状态回写（isVisible 来自外壳注入）。
            syncLayoutControls();
        });
        // 三个显隐开关按真实状态回写按下态；Configure Layout 是瞬时菜单按钮，不参与。
        if (partKey != QStringLiteral("ConfigureLayout"))
            m_layoutToggles.insert(partKey, button);
        sysbar->addWidget(button);
    }
    // addWidget  Internal 把按钮加进 SASystemButtonGroup；记住这块 group 供测试/诊断。
    m_layoutGroup = sysbar->findChild<SARibbonButtonGroupWidget *>(QStringLiteral("SASystemButtonGroup"));
    // 加完后让系统按钮栏按新 sizeHint 重新排布：整条栏变宽、整体左移，布局按钮就位。
    sysbar->setWindowTitleHeight(barHeight);
    syncLayoutControls();
}

void BrowserTitlebarPart::syncLayoutControls()
{
    for (auto it = m_layoutToggles.constBegin(); it != m_layoutToggles.constEnd(); ++it)
    {
        QToolButton *button = it.value();
        if (!button)
            continue;
        const bool visible = m_layoutVisibility ? m_layoutVisibility(it.key()) : false;
        if (button->isChecked() != visible)
            button->setChecked(visible);
        // 按下态之外再换图：dock 可见用实心图元，隐藏用 *Off 变体。
        // m_layoutToggles 只装本文件创建的 LayoutGlyphButton，故直接转型（无 Q_OBJECT）。
        static_cast<LayoutGlyphButton *>(button)->setOn(visible);
    }
}

void BrowserTitlebarPart::refreshWhenVisible()
{
    // 只有可见集合真的变了才重建：上下文每改一个键都重建 ribbon 会闪。
    if (!bar())
        return;
    if (visibleRibbonPageLabels() == lastVisiblePages())
        return;
    rebuild();
}

QStringList BrowserTitlebarPart::visibleRibbonPageLabels() const
{
    QStringList out;
    const auto pages = ribbonPages();
    for (const auto &page : pages)
        out << page.label;
    return out;
}

QList<nextpilot::plotscope::workbench::RibbonPageDescriptor> BrowserTitlebarPart::ribbonPages() const
{
    if (!m_menus)
        return {};
    QList<RibbonPageDescriptor> pages;
    for (const RibbonMenu &spec : m_menus->menus())
        pages.append(RibbonPageDescriptor{spec.menuId, spec.title, spec.order});
    std::sort(pages.begin(), pages.end(), [](const RibbonPageDescriptor &a, const RibbonPageDescriptor &b) {
        return a.order == b.order ? a.id < b.id : a.order < b.order;
    });
    return pages;
}

QList<nextpilot::plotscope::workbench::RibbonGroupDescriptor>
BrowserTitlebarPart::ribbonGroupsOf(const QString &pageId) const
{
    if (!m_menus)
        return {};
    QList<RibbonGroupDescriptor> groups;
    for (const RibbonMenuGroup &spec : m_menus->menuGroupsOf(pageId))
        groups.append(RibbonGroupDescriptor{spec.group, spec.title, spec.menuId, spec.order});
    std::sort(groups.begin(), groups.end(), [](const RibbonGroupDescriptor &a, const RibbonGroupDescriptor &b) {
        return a.order == b.order ? a.id < b.id : a.order < b.order;
    });
    return groups;
}

void BrowserTitlebarPart::rebuild()
{
    if (!bar())
        return;
    if (!m_commands)
    {
        // 服务未注入是装配错误，不能降级成"每条菜单都缺元数据"的刷屏。
        qWarning() << "Ribbon: command service is not available; rebuild skipped.";
        return;
    }

    m_areaToRestoreAfterRebuild = currentRibbonPageArea();

    // 清空旧页签（重建是幂等的）。
    //
    // 注意：SARibbon 的 removeCategory() 只把 category 从 stacked widget 里
    // **移出**，并不销毁它——对象还在，且 stacked widget 的"当前页"仍可能
    // 指向它。于是重建后新 category 排不上号，内容被孤儿 category 挡住，
    // 表现为"内容挤在左上角一小块"。所以这里显式销毁。
    // 旧动作随旧 category 一起销毁，索引必须同时清空——否则留下的悬垂指针
    // 会在下一次 updateActionStyle 时被 setIcon 崩掉。
    // 对位基准 ActionBar.clear()：先放弃旧账本（QAction parent 是 bar() 宿主，随 category
    // deleteLater 销毁，这里只摘账本+断开 willRun/didRun，不重复 delete）。
    m_actionBar.setContainer(bar());
    m_actionBar.dispose();
    clearActions();
    m_checkedStateById.clear();
    m_enabledStateById.clear();
    m_disabledReasonById.clear();
    m_baseToolTipById.clear();
    const auto categories = bar()->categoryPages();
    for (SARibbonCategory *category : categories)
    {
        bar()->removeCategory(category);
        category->deleteLater();
    }

    // 三级映射：RibbonPageDescriptor → Category，RibbonGroupDescriptor → Panel，UiAction → QAction
    QVector<SARibbonCategory *> built;
    QStringList visiblePages;
    const auto whenVisible = [this](const QString &when) { return this->whenVisible(when); };
    const auto pages = ribbonPages();
    for (const auto &page : pages)
    {
        visiblePages << page.label;
        SARibbonCategory *category = bar()->addCategoryPage(page.label);
        if (!category)
            continue;
        built << category;

        // VSCode 口径：动作从 MenuRegistry 读（MenuId = menubar/<pageId>）；组是
        // IMenuItem.group，SARibbon 只按它聚合渲染。
        const QList<nextpilot::plotscope::workbench::RibbonMenuItem> pageItems =
            m_menus ? m_menus->getMenuItems(nextpilot::plotscope::workbench::MenuId::menubar(page.id))
                    : QList<nextpilot::plotscope::workbench::RibbonMenuItem>{};

        const auto groups = ribbonGroupsOf(page.id);
        for (const auto &group : groups)
        {
            QList<nextpilot::plotscope::workbench::RibbonMenuItem> actions;
            for (const nextpilot::plotscope::workbench::RibbonMenuItem &item : pageItems)
                if (item.group == group.id)
                    actions.append(item);
            // 组内顺序仍按 UiAction.order（id 兜底），与槽位表口径一致。
            std::sort(actions.begin(), actions.end(),
                      [](const nextpilot::plotscope::workbench::RibbonMenuItem &lhs,
                         const nextpilot::plotscope::workbench::RibbonMenuItem &rhs) {
                          if (lhs.order != rhs.order)
                              return lhs.order < rhs.order;
                          return lhs.command < rhs.command;
                      });
            // 空分组不渲染：兼容保留的旧 area（如 home 下的 plottype/sources）
            // 没有 action 时若仍建 panel，会在页上留下几个只有竖排标题的空工作台，很难看。
            if (actions.isEmpty())
                continue;
            // 再按 when 判一次：无编辑器时 nextEditor(editor.multiTab)/closeActiveEditor(editor.closable)
            // 全被过滤，"编辑器"组会剩一个只有竖排组名的空工作台。先滤后判空。
            bool anyVisible = false;
            for (const nextpilot::plotscope::workbench::RibbonMenuItem &item : actions)
            {
                const auto *meta = m_commands->getCommandPresentation(item.command);
                if (!meta)
                    continue;
                const QString when = item.when.isEmpty() ? meta->when : item.when;
                if (whenVisible(when))
                {
                    anyVisible = true;
                    break;
                }
            }
            if (!anyVisible)
                continue;
            SARibbonPanel *panel = category->addPanel(group.label);
            if (!panel)
                continue;

            // 一个 action 若声明了 galleryGroup，就进图库（按组名聚合），
            // 否则是普通按钮。图库项与按钮可以共存在一个分组里。
            // 这是"plot 类型 / parse 类型都能用图库选"的唯一装配点——
            // 外壳不解释图型/格式语义，只按纯数据分组呈现。
            QHash<QString, QList<QAction *>> galleryActions; // 组名 -> 项
            QHash<QString, QString> galleryTitles;           // 组名 -> 所在分组标题
            QStringList galleryOrder;                        // 组出现顺序
            QHash<QString, QList<QAction *>> submenuActions; // 宿主 actionId -> 下拉项
            QHash<QString, QString> submenuHostLabels;       // 宿主 actionId -> 下拉里的宿主文案
            int ordinaryIndex = 0;
            bool hasDeclaredLarge = false;
            for (const nextpilot::plotscope::workbench::RibbonMenuItem &item : actions)
                if (item.large && item.galleryGroup.isEmpty())
                    hasDeclaredLarge = true;
            // 两行排布：避免按钮被挤成一行细条。
            panel->setPanelLayoutMode(SARibbonPanel::TwoRowMode);

            for (const nextpilot::plotscope::workbench::RibbonMenuItem &item : actions)
            {
                const auto *meta = m_commands->getCommandPresentation(item.command);
                if (!meta)
                {
                    // 缺元数据不能静默吞项：启动期警告一次，便于定位贡献声明漏登记。
                    qWarning() << "Ribbon: command" << item.command << "has no metadata; skipped.";
                    continue;
                }

                const QString when = item.when.isEmpty() ? meta->when : item.when;
                if (!whenVisible(when))
                    continue;

                // iconId 是合并后的结果（item.icon 优先，否则 meta->icon）；回退到
                // 资源图标时必须判断这个合并值，而不是 meta->icon——菜单项自带 icon、
                // 命令元数据 icon 为空时（如 declareShell 命令被 add 抬到 Ribbon），
                // 旧判断会让 ico 保持 null，按钮退化成纯文字。
                const QString iconId = item.icon.isEmpty() ? meta->icon : item.icon;
                QIcon ico;
                if (auto contribution = workbench::IconRegistry::instance().getIcon(iconId))
                    ico = contribution->defaults;
                if (ico.isNull() && !iconId.isEmpty())
                    ico = iconFor(iconId);

                const bool checkable = item.checkable || meta->checkable;
                const QString actionId = nextpilot::plotscope::workbench::menuItemActionId(item);
                const QString text = item.label.isEmpty() ? meta->title : item.label;
                const QString tooltip = text.isEmpty() ? actionId : text;
                // 对位基准 ActionBar.push()：把动作视图项登记进有状态账本（QAction parent = bar() 宿主）。
                // 键位不落在 UI 呈现面：基准里 ActionViewItem 从不持有 keybinding，快捷键由
                // KeybindingService 统一 dispatch。这里若把 shortcut 设给按钮 QAction，
                // 同一 sequence 会出现多个 WindowShortcut 持有者（实测每条键位 12 个），
                // Qt 按 ambiguous shortcut 丢弃，且 Workbench 的全局派发载体还会被去重逻辑跳过，
                // 结果就是「按了没反应」。键位提示只走 tooltip 文本。
                base::IAction actionSpec;
                actionSpec.id = actionId;
                actionSpec.label = text;
                actionSpec.tooltip = text;
                actionSpec.icon = ico;
                actionSpec.checked = checkable ? std::optional<bool>(true) : std::nullopt;
                auto *action = m_actionBar.push(actionSpec);
                if (!meta->shortcut.isEmpty())
                    action->setToolTip(QStringLiteral("%1 (%2)").arg(tooltip, meta->shortcut));
                else
                    action->setToolTip(tooltip);
                action->setData(actionId);
                m_baseToolTipById.insert(actionId, action->toolTip());
                if (!item.submenuLabel.isEmpty())
                    submenuHostLabels.insert(actionId, item.submenuLabel);
                // 可执行态：命令声明了前置状态就登记，未声明视为始终可点。
                if (meta->enabledState)
                {
                    m_enabledStateById.insert(actionId, meta->enabledState);
                    m_disabledReasonById.insert(actionId, meta->disabledReason ? meta->disabledReason() : QString());
                }
                if (checkable)
                {
                    action->setCheckable(true);
                    // 切换态按钮不自己记状态：勾选态由命令声明的 checkedState 求值。
                    // 分派后重同步一次，工具三态这类互斥关系也随真实状态收敛。
                    if (meta->checkedState)
                    {
                        m_checkedStateById.insert(actionId, meta->checkedState);
                        action->setChecked(meta->checkedState());
                    }
                }

                const QString commandId = item.command;
                QString actionData;
                if (item.value.canConvert<QString>())
                    actionData = item.value.toString();
                else if (item.value.isValid())
                    actionData =
                        QString::fromUtf8(QJsonDocument::fromVariant(item.value).toJson(QJsonDocument::Compact));
                QObject::connect(action, &QAction::triggered, bar(), [this, actionId, commandId, actionData] {
                    bumpTrigger(actionId);
                    if (m_dispatch)
                        m_dispatch(actionId, commandId, actionData);
                    // 命令执行完再按真实状态回写勾选态：按钮不自行累积"第几次点"。
                    syncCheckedActions();
                    syncEnabledActions();
                });

                registerAction(actionId, action);

                if (!item.submenuHost.isEmpty())
                {
                    // 下拉项：不进按钮区，挂到宿主按钮的菜单上（组尾统一装配）。
                    submenuActions[item.submenuHost].append(action);
                }
                else if (!item.galleryGroup.isEmpty())
                {
                    if (!galleryActions.contains(item.galleryGroup))
                    {
                        galleryOrder << item.galleryGroup;
                        galleryTitles.insert(item.galleryGroup, group.label);
                    }
                    galleryActions[item.galleryGroup].append(action);
                }
                else
                {
                    const bool useLarge = item.large || (ordinaryIndex == 0 && !hasDeclaredLarge);
                    if (useLarge)
                        panel->addLargeAction(action);
                    else
                        panel->addSmallAction(action);
                    ++ordinaryIndex;

                    QMenu *menu = actionMenu(actionId);
                    if (menu)
                    {
                        for (SARibbonToolButton *btn : panel->findChildren<SARibbonToolButton *>())
                        {
                            if (btn->defaultAction() != action)
                                continue;
                            btn->setMenu(menu);
                            btn->setPopupMode(QToolButton::InstantPopup);
                            break;
                        }
                    }
                }
            }

            // 下拉按钮：主区点宿主自己的动作，箭头弹全部子项。
            for (auto it = submenuActions.constBegin(); it != submenuActions.constEnd(); ++it)
            {
                QAction *host = action(it.key());
                if (!host || it.value().isEmpty())
                    continue;
                QMenu *menu = new QMenu(panel);
                // 首项=宿主动作本身；宿主另声明了菜单文案时，菜单里用完整说法（按钮受宽度
                // 限制只能放短名），触发仍走同一动作。
                const QString hostLabel = submenuHostLabels.value(it.key());
                if (hostLabel.isEmpty())
                {
                    menu->addAction(host);
                }
                else
                {
                    QAction *entry = menu->addAction(host->icon(), hostLabel);
                    QObject::connect(entry, &QAction::triggered, host, [host] { host->trigger(); });
                }
                for (QAction *child : it.value())
                    menu->addAction(child);
                for (SARibbonToolButton *btn : panel->findChildren<SARibbonToolButton *>())
                {
                    if (btn->defaultAction() != host)
                        continue;
                    btn->setMenu(menu);
                    btn->setPopupMode(QToolButton::MenuButtonPopup);
                    break;
                }
            }

            // 图库：单行模式 + 按声明顺序分组 + 默认显示第一组。
            if (!galleryOrder.isEmpty())
            {
                panel->setPanelLayoutMode(SARibbonPanel::TwoRowMode);
                // 图库里没有图标的组（绘图图表类型）走 IconWithText，否则
                // IconOnly 会把无图标的项画成一排空格子（页面上只剩一个空框）。
                const bool semanticGallery = group.id == QLatin1String("ribbon.group.analysis.apps") ||
                                             group.id == QLatin1String("ribbon.group.data.sources") ||
                                             group.id == QLatin1String("ribbon.group.plot.type");
                // 图库一行只放得下 3 列；超过就换"大按钮 + 下拉菜单"呈现。
                constexpr int kGalleryVisibleColumns = 3;
                SARibbonGallery *gallery = nullptr;
                SARibbonGalleryGroup *firstGroup = nullptr;
                for (const QString &g : galleryOrder)
                {
                    const QList<QAction *> acts = galleryActions.value(g);
                    // 超出列数的组不进图库：SARibbon 图库把面板外的上/下/更多三个按钮
                    // 与另一份 viewport 塞进同一条布局，窄窗口下按钮被挤成 0 宽、点不到，
                    // 后面的条目没有入口。这类组改挂组标题同名的大按钮 + 下拉菜单，
                    // 全部条目都在菜单里，与窗口宽度无关。
                    if (acts.size() > kGalleryVisibleColumns)
                    {
                        addGalleryDropdown(panel, galleryTitles.value(g), acts);
                        continue;
                    }
                    if (!gallery)
                    {
                        gallery = panel->addGallery();
                        gallery->setSingleRowMode(true);
                    }
                    auto *grp = gallery->addCategoryActions(g, acts);
                    grp->setGalleryGroupStyle(semanticGallery ? SARibbonGalleryGroup::IconWithText
                                                              : SARibbonGalleryGroup::IconOnly);
                    grp->setDisplayRow(SARibbonGalleryGroup::DisplayOneRow);
                    grp->setGridMinimumWidth(88);
                    grp->setGridMaximumWidth(96);
                    applyGalleryPalette(grp);
                    if (!firstGroup)
                        firstGroup = grp;
                }
                if (gallery && firstGroup)
                    gallery->setCurrentViewGroup(firstGroup);
                panel->setMaximumWidth(460);
            }

            // 面板本体撑到能放下大按钮：SARibbon 的 category 高度不会
            // 自动把 panel 拉满，少了这一步按钮会挤成一小块。
            panel->setMinimumHeight(56);
        }
    }

    // **内容填完后必须显式重排几何**。
    //
    // SARibbon 的按钮/面板位置是在 SARibbonBarLayout::doLayout() 里
    // 按 category 的 sizeHint 手工摆的，而 sizeHint 只有在内容变化后
    // 重新计算才会更新。SARibbon 自己在 QEvent::WindowActivate 时会
    // relayout——但那是"窗口被激活"时的事：
    //   · 内容是在窗口显示**之后**才填的（插槽来自模块的 onAttach），
    //     激活事件早已过去；
    //   · 无显示环境（offscreen）根本没有激活事件。
    // 结果就是：ribbon 有 1440px 宽，内容却按空工作台时的 sizeHint 挤在左上角。
    //
    // **内容填完后必须让 ribbon 重新布局一次**。
    //
    // SARibbon 把按钮/面板摆在哪，是 SARibbonBarLayout::doLayout() 按
    // category 的 sizeHint 手工算的；而 sizeHint 只在内容变化后重算才更新。
    // SARibbon 自己在 QEvent::WindowActivate 时会 relayout——但那是"窗口被
    // 激活"时的事：内容是在窗口显示**之后**才填的（插槽来自模块 onAttach），
    // 激活事件早已过去；无显示环境（offscreen）更是根本没有激活事件。
    // 结果：ribbon 有 1440px 宽，内容却按空工作台时的 sizeHint 挤在左上角。
    //
    // SARibbonCategory::updateItemGeometry() 是官方为此提供的入口：
    // 它重算 category 内各面板的按钮几何。
    for (SARibbonCategory *category : built)
        category->updateItemGeometry();

    // 再用公开的尺寸接口触发一次 ribbon 自身的重排
    // （setCategoryHeight 的 resizeByNow 参数就是"立即重排"的意思）。
    bar()->setCategoryHeight(bar()->categoryHeight(), /*resizeByNow=*/true);
    bar()->setPanelTitleHeight(bar()->panelTitleHeight());
    bar()->updateGeometry();

    // 当前页必须指向新建的 category：移出旧页后 stacked widget 的当前页
    // 可能还停在已被移除的孤儿上，新页就显示不出来。先恢复重建前所在页，
    // 该页这次没建出来才落回第 0 页。
    if (!built.isEmpty())
    {
        if (m_areaToRestoreAfterRebuild.isEmpty() || !setRibbonPage(m_areaToRestoreAfterRebuild))
        {
            bar()->setCurrentIndex(0);
            setCurrentPage(0);
        }
    }
    m_areaToRestoreAfterRebuild.clear();

    // 记下本次实际建出来的页集合：applyWhenVisibility 靠它判断"要不要重建"。
    setLastVisiblePages(visiblePages);

    // 建完先按真实状态对齐一次勾选态（切页/换编辑器后还要再对齐）。
    syncCheckedActions();
    syncEnabledActions();
}

void BrowserTitlebarPart::updateMenus()
{
    // 命令执行会直接改文档/视图状态，勾选态与可用态必须当场重算，否则按钮停在旧值上：
    // 典型症状是"点了没反应"（工具按钮两态同时亮、撤销视图该灰不灰）。
    syncCheckedActions();
    syncEnabledActions();
    // 标题栏右侧三个区域显隐开关同样按真实状态回写（区域显隐可由快捷键/菜单触发）。
    syncLayoutControls();
}

void BrowserTitlebarPart::syncEnabledActions()
{
    for (auto it = m_enabledStateById.constBegin(); it != m_enabledStateById.constEnd(); ++it)
    {
        QAction *act = action(it.key());
        if (!act)
            continue;
        const bool enabled = it.value()();
        if (act->isEnabled() != enabled)
            act->setEnabled(enabled);
        // 禁用时把原因写进 tooltip；恢复可用时还原原文。
        const QString base = m_baseToolTipById.value(it.key());
        const QString reason = m_disabledReasonById.value(it.key());
        const QString tooltip = (!enabled && !reason.isEmpty()) ? QStringLiteral("%1（%2）").arg(base, reason) : base;
        if (!tooltip.isEmpty() && act->toolTip() != tooltip)
            act->setToolTip(tooltip);
    }
}

void BrowserTitlebarPart::syncCheckedActions()
{
    for (auto it = m_checkedStateById.constBegin(); it != m_checkedStateById.constEnd(); ++it)
    {
        QAction *act = action(it.key());
        if (!act || !act->isCheckable())
            continue;
        if (act->isChecked() != it.value()())
            act->setChecked(it.value()());
    }
}

void BrowserTitlebarPart::updateActionStyle(const QString &actionId, const QIcon &icon, const QString &text)
{
    QAction *act = action(actionId);
    if (!act)
        return;
    if (!icon.isNull())
        act->setIcon(icon);
    if (!text.isEmpty())
    {
        act->setText(text);
        act->setToolTip(QStringLiteral("%1：点击选择行×列，重排当前页画布").arg(text));
    }
}

bool BrowserTitlebarPart::setRibbonPage(const QString &area)
{
    if (!bar())
        return false;
    const auto pages = ribbonPages();
    for (int i = 0; i < pages.size(); ++i)
    {
        if (pages.at(i).id != area)
            continue;
        if (i >= bar()->categoryPages().size())
            return false;
        bar()->setCurrentIndex(i);
        setCurrentPage(bar()->currentIndex());
        // 切页时画布/编辑器可能已经换过，进页先按真实状态对齐按钮。
        syncCheckedActions();
        syncEnabledActions();
        return currentPage() == i;
    }
    return false;
}

QString BrowserTitlebarPart::currentRibbonPageArea() const
{
    if (!bar())
        return QString();
    const auto pages = ribbonPages();
    const int index = bar()->currentIndex();
    return index >= 0 && index < pages.size() ? pages.at(index).id : QString();
}

int BrowserTitlebarPart::pendingRibbonPage() const { return pendingPage(); }

bool BrowserTitlebarPart::applyPendingRibbonPage()
{
    if (pendingPage() < 0 || !bar())
        return false;
    const int page = pendingPage();
    // 越界说明那一页这次没装配出来（扩展未装），安全降级：放弃，不再反复尝试。
    if (page >= bar()->categoryPages().size())
    {
        setPendingPage(-1);
        return false;
    }
    bar()->setCurrentIndex(page);
    // 只有真的切过去了才更新记录，否则保持实际页——避免把目标值当现状写进快照。
    // 切不成就保留待恢复标记，交给下一次调用（showEvent 里还有一次 300ms 兜底）。
    const int actual = bar()->currentIndex();
    setCurrentPage(actual);
    if (actual == page)
        setPendingPage(-1);
    return actual == page;
}

int BrowserTitlebarPart::actionTriggerCount(const QString &actionId) const { return triggerCount(actionId); }

bool BrowserTitlebarPart::triggerAction(const QString &actionId)
{
    QAction *act = action(actionId);
    if (!act)
        return false;
    act->trigger();
    return true;
}

} // namespace nextpilot::plotscope::workbench
