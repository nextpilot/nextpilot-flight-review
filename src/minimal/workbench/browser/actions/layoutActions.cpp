#include "workbench/browser/actions/layoutActions.h"

#include "workbench/services/layout/browser/layoutService.h"
#include <stdexcept>

namespace nextpilot::plotscope::workbench {

const IAction2Options &ToggleSidebarVisibilityAction::descriptor() const
{
    if (m_desc.id.isEmpty())
    {
        // 对位 layoutActions.ts:344-394 的 descriptor：
        //   id / title / category.View / f1 / keybinding CtrlCmd+B / menu。
        m_desc.id = QStringLiteral("workbench.action.toggleSidebarVisibility");
        // 标题与类别跟 ribbon 菜单项的中文标签同源，避免命令面板里一条英文
        // 一条中文。命令 id / 快捷键仍是 VSCode 原值。
        m_desc.title = QStringLiteral("显示/隐藏左栏");
        m_desc.category = QStringLiteral("视图");
        m_desc.shortcut = QStringLiteral("Ctrl+B");
        m_desc.when = QStringLiteral("!inLayoutMode"); // precondition: LayoutModeContext.negate()
        m_desc.f1 = true;

        // VSCode 菜单挂 LayoutControlMenuSubmenu / MenubarAppearanceMenu（本仓无此 MenuId）。
        // 本仓对位落点：视图页（ribbon.page.view）——Ribbon 由 SARibbon 承载（AGENTS 豁免）。
        RibbonActionMenuItem mi;
        mi.menuId = MenuId::menubar(QStringLiteral("ribbon.page.view"));
        mi.group = QStringLiteral("ribbon.group.view.panels");
        mi.label = QStringLiteral("显示/隐藏左栏");
        mi.icon = QStringLiteral("view_panel");
        mi.order = 0;
        m_desc.menu.append(mi);
    }
    return m_desc;
}

QVariant ToggleSidebarVisibilityAction::run(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    // 对位 layoutActions.ts:382-394：accessor.get(IWorkbenchLayoutService) → isVisible →
    // setPartHidden。本仓无 screen-reader alert，statusbar 提示由 runShellAction 兼容路径保留。
    auto *layout = accessor.get(Extensions::LayoutService);
    if (!layout)
        throw std::runtime_error("IWorkbenchLayoutService unavailable");
    const bool visible = layout->isVisible(Parts::Sidebar);
    layout->setPartHidden(visible, Parts::Sidebar);
    return QVariant(!visible);
}

void registerLayoutActions(commands::CommandsRegistry &commands, MenuRegistry &menus,
                           commands::KeybindingsRegistry &keybindings)
{
    // VSCode 末尾：registerAction2(ToggleSidebarVisibilityAction)。
    static ToggleSidebarVisibilityAction action;
    (void)registerAction2(&action, commands, menus, keybindings);
    static ToggleStatusbarVisibilityAction statusbarAction;
    (void)registerAction2(&statusbarAction, commands, menus, keybindings);
    static ToggleActivityBarVisibilityAction activityBarAction;
    (void)registerAction2(&activityBarAction, commands, menus, keybindings);
}

// ---- 共用：显隐开关类命令的 run 骨架（对位基准 isVisible → setPartHidden）----
static QVariant togglePartViaLayout(const instantiation::ServicesAccessor &accessor, Parts part)
{
    auto *layout = accessor.get(Extensions::LayoutService);
    if (!layout)
        throw std::runtime_error("IWorkbenchLayoutService unavailable");
    const bool visible = layout->isVisible(part);
    layout->setPartHidden(visible, part);
    return QVariant(!visible);
}

const IAction2Options &ToggleStatusbarVisibilityAction::descriptor() const
{
    if (m_desc.id.isEmpty())
    {
        // 对位 layoutActions.ts:456 ToggleStatusbarVisibilityAction。
        m_desc.id = QStringLiteral("workbench.action.toggleStatusbarVisibility");
        m_desc.title = QStringLiteral("显示/隐藏状态栏");
        m_desc.category = QStringLiteral("视图");
        m_desc.f1 = true;
    }
    return m_desc;
}

QVariant ToggleStatusbarVisibilityAction::run(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    return togglePartViaLayout(accessor, Parts::Statusbar);
}

const IAction2Options &ToggleActivityBarVisibilityAction::descriptor() const
{
    if (m_desc.id.isEmpty())
    {
        // 对位 layoutActions.ts:64 ToggleActivityBarVisibilityActionId。
        m_desc.id = QStringLiteral("workbench.action.toggleActivityBarVisibility");
        m_desc.title = QStringLiteral("显示/隐藏活动栏");
        m_desc.category = QStringLiteral("视图");
        m_desc.f1 = true;
    }
    return m_desc;
}

QVariant ToggleActivityBarVisibilityAction::run(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    return togglePartViaLayout(accessor, Parts::Activitybar);
}

} // namespace nextpilot::plotscope::workbench
