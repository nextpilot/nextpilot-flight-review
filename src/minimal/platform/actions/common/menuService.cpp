#include "platform/actions/common/actions.h"
#include "platform/contextkey/common/contextkey.h"

#include <QHash>
#include <QStringList>
#include <algorithm>

namespace nextpilot::plotscope::workbench {
namespace {

// 对位基准 menuService.ts:393-397 `_compareTitles`。
// ILocalizedString 在 C++ 承载为 label 串（本仓无 nls 包），直接 localeCompare。
int compareTitles(const QString &a, const QString &b) { return QString::compare(a, b, Qt::CaseSensitive); }

// 对位基准 menuService.ts:349-391 `MenuInfo.compareMenuItems`：
//   group 不同 → falsy 组最后、navigation 组最先、其余按 localeCompare；
//   group 相同 → 按 order；order 相同 → 按 title（C++ 用 label）。
// 严格照抄基准分支顺序，不用"首次出现分组"那套自造语义。
bool compareMenuItems(const actions::MenuAction &a, const actions::MenuAction &b)
{
    const QString aGroup = a.group;
    const QString bGroup = b.group;

    if (aGroup != bGroup)
    {
        // Falsy groups come last
        if (aGroup.isEmpty())
            return false;
        if (bGroup.isEmpty())
            return true;
        // 'navigation' group comes first
        if (aGroup == QLatin1String("navigation"))
            return true;
        if (bGroup == QLatin1String("navigation"))
            return false;
        // lexical sort for groups
        const int value = QString::compare(aGroup, bGroup, Qt::CaseSensitive);
        if (value != 0)
            return value < 0;
    }

    // sort on priority - default is 0
    if (a.order != b.order)
        return a.order < b.order;

    // sort on titles
    return compareTitles(a.label, b.label) < 0;
}

// 对位基准 menuService.ts:182-193 `createMenuActionGroups` 的前两步：
// `MenuRegistry.getMenuItems(id).filter(item => cks.contextMatchesRules(item.when))`
// 再 `.sort(MenuInfo.compareMenuItems)`。基准第三步 createActionGroups 生成
// `[group, MenuItemAction[]][]`；C++ 承载把分组摊平进 MenuAction.group 字段，
// 顺序结果一致（分组信息未丢，只是不做成 tuple 数组）。
QList<actions::MenuAction> collectActions(const QString &menuId, commands::IContextKeyService *context)
{
    QList<actions::MenuAction> result;
    for (const auto &item : menuRegistry().getMenuItems(menuId))
    {
        // when 过滤：基准 contextMatchesRules(item.when)；编译缓存与求值都在上下文服务里。
        if (!context || !context->contextMatchesRules(item.when))
            continue;
        actions::MenuAction action;
        if (!item.submenuId.isEmpty())
        {
            // 对位基准 menuService.ts:221-224：遇 isISubmenuItem 递归 createMenuActionGroups，
            // Separator.join(...groups.map(g => g[1])) 合并子项；C++ 承载把分组摊平，
            // 直接递归收集子菜单项到 submenu（子项自身再递归，支持多层嵌套）。
            action.submenu = collectActions(item.submenuId, context);
            if (action.submenu.isEmpty())
                continue; // 对位基准 `if (submenuActions.length > 0)`：空子菜单不出项。
            action.label = item.label.isEmpty() ? item.submenuId : item.label;
            action.group = item.group;
            action.order = item.order;
        }
        else
        {
            action.command = item.command;
            action.label = item.label.isEmpty() ? item.command : item.label;
            action.group = item.group;
            action.order = item.order;
        }
        result.append(action);
    }
    std::stable_sort(result.begin(), result.end(), compareMenuItems);
    return result;
}

// 对位基准 MenuImpl（menuService.ts:400）：持 menuId + context，getActions 现场求值。
class MenuImpl final : public actions::IMenu
{
public:
    MenuImpl(const QString &menuId, commands::IContextKeyService *context) : m_menuId(menuId), m_context(context) {}

    QList<actions::MenuAction> getActions() override { return collectActions(m_menuId, m_context); }

    foundation::Event<void> onDidChange() override { return m_onDidChange.event(); }

private:
    QString m_menuId;
    commands::IContextKeyService *m_context;
    foundation::Emitter<void> m_onDidChange;
};
} // namespace

std::unique_ptr<actions::IMenu> actions::MenuService::createMenu(const QString &menuId,
                                                                 commands::IContextKeyService *context)
{
    return std::make_unique<MenuImpl>(menuId, context);
}

QList<actions::MenuAction> actions::MenuService::getMenuActions(const QString &menuId,
                                                                commands::IContextKeyService *context)
{
    return collectActions(menuId, context);
}

} // namespace nextpilot::plotscope::workbench
