#include "titlebar/TitlebarPart.h"

#include "platform/actions/common/MenuId.h"
#include "platform/actions/common/MenuRegistry.h"
#include "platform/commands/common/CommandsRegistry.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"
#include "workbench/common/include/IExtensionService.h"
#include "platform/theme/common/IThemeService.h"

#include "ActionBar.h"
#include "IconRegistry.h"

#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonGallery.h"
#include "SARibbonGalleryGroup.h"
#include "SARibbonPanel.h"
#include "SARibbonToolButton.h"

#include <QAction>
#include <QJsonDocument>
#include <QFile>
#include <QIcon>
#include <QKeySequence>
#include <QMenu>
#include <QToolButton>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

namespace {
// 图标名 -> QIcon。资源由外壳统一管理（:/icons/<name>.svg）。
QIcon iconFor(const QString &name)
{
    if (name.isEmpty())
        return QIcon();
    const QString path = QStringLiteral(":/icons/%1.svg").arg(name);
    if (!QFile::exists(path))
        return QIcon();
    return QIcon(path);
}
} // namespace

TitlebarPart::TitlebarPart() : Part(QStringLiteral("workbench.titlebar")) {}

void TitlebarPart::applyTheme(const nextpilot::plotscope::workbench::IThemeService &theme)
{
    if (!m_bar)
        return;
    const QString panel = theme.color(QStringLiteral("panel")).name();
    const QString border = theme.color(QStringLiteral("border")).name();
    const QString textDim = theme.color(QStringLiteral("textDim")).name();
    const QString text = theme.color(QStringLiteral("text")).name();
    const QString accent = theme.color(QStringLiteral("accent")).name();
    const QString accentText = theme.color(QStringLiteral("accentText")).name();
    // SARibbon 专属覆盖：设给 SARibbonBar 自身（它自绘，全局 QSS 压不住）。
    // 选择器归本部件，WorkbenchThemeService 只提供 token 实色。
    m_bar->setStyleSheet(QStringLiteral(R"(
SARibbonBar { background: %1; }
SARibbonCategory { background: %1; }
SARibbonCategory > QWidget { background: transparent; }
SARibbonPanel { background: %1; border-right: 1px solid %2; }
SARibbonPanelLabel { color: %3; background: transparent; }
SARibbonToolButton { color: %4; background: transparent; border: 1px solid transparent; }
SARibbonToolButton:hover { background: %2; color: %4; }
SARibbonToolButton:checked { background: %5; color: %6; }
)")
                             .arg(panel, border, textDim, text, accent, accentText));
}

void TitlebarPart::attach(SARibbonBar *bar)
{
    if (bar)
        m_bar = bar;
}

SARibbonBar *TitlebarPart::bar() const { return m_bar.data(); }

bool TitlebarPart::whenVisible(const QString &when) const
{
    // 空表达式=恒真；没有求值器时一律可见（headless/测试环境不崩）。
    return when.isEmpty() || !m_whenEval || m_whenEval(when);
}

QWidget *TitlebarPart::createContent(QWidget *)
{
    // 容器就是宿主的 SARibbonBar，本部件不新建控件。
    return m_bar.data();
}

void TitlebarPart::createRibbon(SARibbonBar *ribbon)
{
    if (!ribbon)
        return;
    if (bar() == ribbon)
        return;
    attach(ribbon);
    // 结构层交给 SARibbon：页签溢出、键盘导航、面板布局都是它的事。
    ribbon->setRibbonStyle(SARibbonBar::RibbonStyleLooseSingleRow);
    ribbon->setTitleVisible(false);     // 窗口标题由系统标题栏承担
    ribbon->setTitleBarHeight(0, true); // 标题带压成 0，否则页签被推低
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

    rebuild();
}

void TitlebarPart::refreshWhenVisible()
{
    // 只有可见集合真的变了才重建：上下文每改一个键都重建 ribbon 会闪。
    if (!bar())
        return;
    if (visibleRibbonPageLabels() == lastVisiblePages())
        return;
    rebuild();
}

QStringList TitlebarPart::visibleRibbonPageLabels() const
{
    QStringList out;
    const auto pages = ribbonPages();
    for (const auto &page : pages)
        out << page.label;
    return out;
}

QList<nextpilot::plotscope::workbench::RibbonPageDescriptor> TitlebarPart::ribbonPages() const
{
    if (!m_menus)
        return {};
    QList<RibbonPageDescriptor> pages;
    for (const MenuSpec &spec : m_menus->menus())
        pages.append(RibbonPageDescriptor{spec.menuId, spec.title, spec.order});
    std::sort(pages.begin(), pages.end(), [](const RibbonPageDescriptor &a, const RibbonPageDescriptor &b) {
        return a.order == b.order ? a.id < b.id : a.order < b.order;
    });
    return pages;
}

QList<nextpilot::plotscope::workbench::RibbonGroupDescriptor> TitlebarPart::ribbonGroupsOf(const QString &pageId) const
{
    if (!m_menus)
        return {};
    QList<RibbonGroupDescriptor> groups;
    for (const MenuGroupSpec &spec : m_menus->menuGroupsOf(pageId))
        groups.append(RibbonGroupDescriptor{spec.group, spec.title, spec.menuId, spec.order});
    std::sort(groups.begin(), groups.end(), [](const RibbonGroupDescriptor &a, const RibbonGroupDescriptor &b) {
        return a.order == b.order ? a.id < b.id : a.order < b.order;
    });
    return groups;
}

void TitlebarPart::rebuild()
{
    if (!bar())
        return;
    if (!m_commands)
    {
        // 服务未注入是装配错误，不能降级成"每条菜单都缺元数据"的刷屏。
        qWarning() << "Ribbon: command service is not available; rebuild skipped.";
        return;
    }

    // 清空旧页签（重建是幂等的）。
    //
    // 注意：SARibbon 的 removeCategory() 只把 category 从 stacked widget 里
    // **移出**，并不销毁它——对象还在，且 stacked widget 的"当前页"仍可能
    // 指向它。于是重建后新 category 排不上号，内容被孤儿 category 挡住，
    // 表现为"内容挤在左上角一小块"。所以这里显式销毁。
    // 旧动作随旧 category 一起销毁，索引必须同时清空——否则留下的悬垂指针
    // 会在下一次 updateActionStyle 时被 setIcon 崩掉。
    clearActions();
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
        const QList<nextpilot::plotscope::workbench::IMenuItem> pageItems =
            m_menus ? m_menus->getMenuItems(nextpilot::plotscope::workbench::MenuId::menubar(page.id))
                    : QList<nextpilot::plotscope::workbench::IMenuItem>{};

        const auto groups = ribbonGroupsOf(page.id);
        for (const auto &group : groups)
        {
            QList<nextpilot::plotscope::workbench::IMenuItem> actions;
            for (const nextpilot::plotscope::workbench::IMenuItem &item : pageItems)
                if (item.group == group.id)
                    actions.append(item);
            // 组内顺序仍按 UiAction.order（id 兜底），与槽位表口径一致。
            std::sort(actions.begin(), actions.end(),
                      [](const nextpilot::plotscope::workbench::IMenuItem &lhs,
                         const nextpilot::plotscope::workbench::IMenuItem &rhs) {
                          if (lhs.order != rhs.order)
                              return lhs.order < rhs.order;
                          return lhs.command < rhs.command;
                      });
            // 空分组不渲染：兼容保留的旧 area（如 home 下的 plottype/sources）
            // 没有 action 时若仍建 panel，会在页上留下几个只有竖排标题的空工作台，很难看。
            if (actions.isEmpty())
                continue;
            SARibbonPanel *panel = category->addPanel(group.label);
            if (!panel)
                continue;

            // 一个 action 若声明了 galleryGroup，就进图库（按组名聚合），
            // 否则是普通按钮。图库项与按钮可以共存在一个分组里。
            // 这是"plot 类型 / parse 类型都能用图库选"的唯一装配点——
            // 外壳不解释图型/格式语义，只按纯数据分组呈现。
            QHash<QString, QList<QAction *>> galleryActions; // 组名 -> 项
            QStringList galleryOrder;                        // 组出现顺序
            int ordinaryIndex = 0;
            bool hasDeclaredLarge = false;
            for (const nextpilot::plotscope::workbench::IMenuItem &item : actions)
                if (item.large && item.galleryGroup.isEmpty())
                    hasDeclaredLarge = true;
            // 两行排布：避免按钮被挤成一行细条。
            panel->setPanelLayoutMode(SARibbonPanel::TwoRowMode);

            for (const nextpilot::plotscope::workbench::IMenuItem &item : actions)
            {
                const auto *meta = m_commands->getCommandMetadata(item.command);
                if (!meta)
                {
                    // 缺元数据不能静默吞项：启动期警告一次，便于定位贡献声明漏登记。
                    qWarning() << "Ribbon: command" << item.command << "has no metadata; skipped.";
                    continue;
                }

                const QString when = item.when.isEmpty() ? meta->when : item.when;
                if (!whenVisible(when))
                    continue;

                QIcon ico = workbench::IconRegistry::instance().icon(item.icon.isEmpty() ? meta->icon : item.icon);
                if (ico.isNull() && !meta->icon.isEmpty())
                    ico = iconFor(item.icon.isEmpty() ? meta->icon : item.icon);

                const bool checkable = item.checkable || meta->checkable;
                const QString actionId = nextpilot::plotscope::workbench::menuItemActionId(item);
                const QString text = item.label.isEmpty() ? meta->title : item.label;
                const QString tooltip = text.isEmpty() ? actionId : text;
                auto *action =
                    base::ActionBar::create(bar(), base::IAction{actionId, text, text, ico, checkable, meta->shortcut});
                action->setToolTip(tooltip);
                action->setData(actionId);
                if (checkable)
                    action->setCheckable(true);
                if (!meta->shortcut.isEmpty())
                    action->setShortcut(QKeySequence(meta->shortcut));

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
                });

                registerAction(actionId, action);

                if (!item.galleryGroup.isEmpty())
                {
                    if (!galleryActions.contains(item.galleryGroup))
                        galleryOrder << item.galleryGroup;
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

            // 图库：单行模式 + 按声明顺序分组 + 默认显示第一组。
            if (!galleryOrder.isEmpty())
            {
                panel->setPanelLayoutMode(SARibbonPanel::TwoRowMode);
                auto *gallery = panel->addGallery();
                gallery->setSingleRowMode(true);
                SARibbonGalleryGroup *firstGroup = nullptr;
                const bool semanticGallery = group.id == QLatin1String("ribbon.group.analysis.apps") ||
                                             group.id == QLatin1String("ribbon.group.data.sources");
                for (const QString &g : galleryOrder)
                {
                    auto *grp = gallery->addCategoryActions(g, galleryActions.value(g));
                    grp->setGalleryGroupStyle(semanticGallery ? SARibbonGalleryGroup::IconWithText
                                                              : SARibbonGalleryGroup::IconOnly);
                    grp->setDisplayRow(SARibbonGalleryGroup::DisplayOneRow);
                    grp->setGridMinimumWidth(88);
                    grp->setGridMaximumWidth(96);
                    if (!firstGroup)
                        firstGroup = grp;
                }
                if (firstGroup)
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
    // 可能还停在已被移除的孤儿上，新页就显示不出来。
    if (!built.isEmpty())
        bar()->setCurrentIndex(0);

    // 记下本次实际建出来的页集合：applyWhenVisibility 靠它判断"要不要重建"。
    setLastVisiblePages(visiblePages);
}

void TitlebarPart::updateActionStyle(const QString &actionId, const QIcon &icon, const QString &text)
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

bool TitlebarPart::setRibbonPage(const QString &area)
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
        return currentPage() == i;
    }
    return false;
}

QString TitlebarPart::currentRibbonPageArea() const
{
    if (!bar())
        return QString();
    const auto pages = ribbonPages();
    const int index = bar()->currentIndex();
    return index >= 0 && index < pages.size() ? pages.at(index).id : QString();
}

int TitlebarPart::pendingRibbonPage() const { return pendingPage(); }

bool TitlebarPart::applyPendingRibbonPage()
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

int TitlebarPart::actionTriggerCount(const QString &actionId) const { return triggerCount(actionId); }

bool TitlebarPart::triggerAction(const QString &actionId)
{
    QAction *act = action(actionId);
    if (!act)
        return false;
    act->trigger();
    return true;
}

} // namespace nextpilot::plotscope::workbench
