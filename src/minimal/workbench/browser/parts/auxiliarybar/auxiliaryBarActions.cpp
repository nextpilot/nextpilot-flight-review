#include "workbench/browser/parts/auxiliarybar/auxiliaryBarActions.h"

#include "workbench/services/layout/browser/layoutService.h"
#include <stdexcept>

namespace nextpilot::plotscope::workbench {

const IAction2Options &ToggleAuxiliaryBarAction::descriptor() const
{
    if (m_desc.id.isEmpty())
    {
        // 对位 auxiliaryBarActions.ts ToggleAuxiliaryBarAction 的 descriptor：
        //   id / title / category.View / f1 / keybinding CtrlCmd+Alt+B / menu。
        m_desc.id = QStringLiteral("workbench.action.toggleAuxiliaryBar");
        // 标题与类别跟 ribbon 菜单项的中文标签同源。
        m_desc.title = QStringLiteral("显示/隐藏辅助栏");
        m_desc.category = QStringLiteral("视图");
        m_desc.shortcut = QStringLiteral("Ctrl+Alt+B");
        m_desc.when = QStringLiteral("!inLayoutMode");
        m_desc.f1 = true;

        RibbonActionMenuItem mi;
        mi.menuId = MenuId::menubar(QStringLiteral("ribbon.page.view"));
        mi.group = QStringLiteral("ribbon.group.view.panels");
        mi.label = QStringLiteral("显示/隐藏辅助栏");
        mi.icon = QStringLiteral("layoutSidebarRight");
        mi.order = 2;
        m_desc.menu.append(mi);
    }
    return m_desc;
}

QVariant ToggleAuxiliaryBarAction::run(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    // 对位 auxiliaryBarActions.ts：accessor.get(IWorkbenchLayoutService) → toggleSecondarySideBar。
    auto *layout = accessor.get(Extensions::LayoutService);
    if (!layout)
        throw std::runtime_error("IWorkbenchLayoutService unavailable");
    const bool visible = layout->isVisible(Parts::AuxiliaryBar);
    layout->setPartHidden(visible, Parts::AuxiliaryBar);
    // 返回值取真实状态：辅助栏还没有视图容器（空壳）时显隐不会发生，
    // 这里若仍报 !visible 会让上层以为"已显示"，屏幕上却什么都没有。
    return QVariant(layout->isVisible(Parts::AuxiliaryBar) != visible);
}

void registerAuxiliaryBarActions(commands::CommandsRegistry &commands, MenuRegistry &menus,
                                 commands::KeybindingsRegistry &keybindings)
{
    static ToggleAuxiliaryBarAction action;
    (void)registerAction2(&action, commands, menus, keybindings);
}

} // namespace nextpilot::plotscope::workbench
