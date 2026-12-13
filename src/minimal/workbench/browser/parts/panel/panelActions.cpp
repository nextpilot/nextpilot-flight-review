#include "workbench/browser/parts/panel/panelActions.h"

#include "workbench/services/layout/browser/layoutService.h"
#include <stdexcept>

namespace nextpilot::plotscope::workbench {

const IAction2Options &TogglePanelAction::descriptor() const
{
    if (m_desc.id.isEmpty())
    {
        // 对位 panelActions.ts TogglePanelAction 的 descriptor：
        //   id / title / category.View / f1 / keybinding CtrlCmd+J / menu。
        m_desc.id = QStringLiteral("workbench.action.togglePanel");
        // 标题与类别跟 ribbon 菜单项的中文标签同源。
        m_desc.title = QStringLiteral("显示/隐藏底部面板");
        m_desc.category = QStringLiteral("视图");
        m_desc.shortcut = QStringLiteral("Ctrl+J");
        m_desc.when = QStringLiteral("!inLayoutMode");
        m_desc.f1 = true;

        // VSCode 菜单挂 MenubarAppearanceMenu / LayoutControlMenuSubmenu（本仓无此 MenuId）。
        // 本仓对位落点：视图页（ribbon.page.view）——Ribbon 由 SARibbon 承载（AGENTS 豁免）。
        RibbonActionMenuItem mi;
        mi.menuId = MenuId::menubar(QStringLiteral("ribbon.page.view"));
        mi.group = QStringLiteral("ribbon.group.view.panels");
        mi.label = QStringLiteral("显示/隐藏底部面板");
        mi.icon = QStringLiteral("panel");
        mi.order = 1;
        m_desc.menu.append(mi);
    }
    return m_desc;
}

QVariant TogglePanelAction::run(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    // 对位 panelActions.ts：accessor.get(IWorkbenchLayoutService) → isVisible → setPartHidden。
    // 本仓"空壳首次 Ctrl+J 先建 Output"逻辑在 IWorkbenchLayoutService::setPartHidden(Panel)
    // 内承载，action 层保持基准语义（不掺本仓特例）。
    auto *layout = accessor.get(Extensions::LayoutService);
    if (!layout)
        throw std::runtime_error("IWorkbenchLayoutService unavailable");
    const bool visible = layout->isVisible(Parts::Panel);
    layout->setPartHidden(visible, Parts::Panel);
    return QVariant(!visible);
}

void registerPanelActions(commands::CommandsRegistry &commands, MenuRegistry &menus,
                          commands::KeybindingsRegistry &keybindings)
{
    static TogglePanelAction action;
    (void)registerAction2(&action, commands, menus, keybindings);
}

} // namespace nextpilot::plotscope::workbench
