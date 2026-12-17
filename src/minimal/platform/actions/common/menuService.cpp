#include "platform/actions/common/menuService.h"

#include "platform/actions/common/actions.h"
#include "platform/contextkey/common/contextkey.h"

#include <QHash>
#include <QSet>
#include <QStringList>
#include <algorithm>
#include <memory>

namespace nextpilot::plotscope::workbench {
namespace {

// 对位基准 menuService.ts:393-397 `_compareTitles`。
// ILocalizedString 在 C++ 承载为 label 串（本仓无 nls 包），直接 localeCompare。
int compareTitles(const QString &a, const QString &b) { return QString::compare(a, b, Qt::CaseSensitive); }

// 对位基准 MenuInfo.compareMenuItems（menuService.ts:349-391）。
// 模板化：MenuItemAction（对外承载）与 RibbonMenuItem（registry 存储）同有 group/order/label。
template <typename Item> bool compareMenuItems(const Item &a, const Item &b)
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

// 对位基准 menuService.ts:173 `type MenuItemGroup = [string, Array<IMenuItem | ISubmenuItem>]`。
// TS tuple 以具名 struct 承载：group + items。
struct MenuItemGroup
{
    QString group;
    QList<RibbonMenuItem> items;
};

// 对位基准 menuService.ts:53 `class PersistedMenuHideState implements IDisposable`：
// 持久化菜单项隐藏状态。本仓以内存 QHash 承载 storage 持久化面，方法签名逐一对位。
class PersistedMenuHideState
{
public:
    // isModifiedFromDefault(menu, commandId): boolean
    bool isModifiedFromDefault(const QString &menu, const QString &commandId) const
    {
        return isHidden(menu, commandId) != isHiddenByDefault(menu, commandId);
    }
    // setDefaultState(menu, commandId, hidden): void
    void setDefaultState(const QString &menu, const QString &commandId, bool hidden)
    {
        const QString key = menu + QLatin1Char('/') + commandId;
        if (hidden)
            m_hiddenByDefault.insert(key);
        else
            m_hiddenByDefault.remove(key);
    }
    // isHidden(menu, commandId): boolean
    bool isHidden(const QString &menu, const QString &commandId) const
    {
        const bool hiddenByDefault = isHiddenByDefault(menu, commandId);
        const bool state = m_data.value(menu).contains(commandId);
        return hiddenByDefault ? !state : state;
    }
    // updateHidden(menu, commandId, hidden): void
    void updateHidden(const QString &menu, const QString &commandId, bool hidden)
    {
        const bool hiddenByDefault = isHiddenByDefault(menu, commandId);
        if (hiddenByDefault)
            hidden = !hidden;
        QStringList entries = m_data.value(menu);
        if (!hidden)
        {
            entries.removeAll(commandId);
            if (entries.isEmpty())
                m_data.remove(menu);
            else
                m_data.insert(menu, entries);
        }
        else
        {
            if (!entries.contains(commandId))
            {
                entries.append(commandId);
                m_data.insert(menu, entries);
            }
        }
    }
    // reset(menus?): void
    void reset(const QStringList &menus = {})
    {
        if (menus.isEmpty())
            m_data.clear();
        else
            for (const QString &id : menus)
                m_data.remove(id);
    }

private:
    bool isHiddenByDefault(const QString &menu, const QString &commandId) const
    {
        return m_hiddenByDefault.contains(menu + QLatin1Char('/') + commandId);
    }
    QHash<QString, QStringList> m_data;
    QSet<QString> m_hiddenByDefault;
};

// 对位基准 menuService.ts:235 `class MenuInfoSnapshot`：
// 收集菜单结构/precondition/toggled 上下文键与所有 menu id，提供只读 getter + refresh。
class MenuInfoSnapshot
{
public:
    MenuInfoSnapshot(const QString &id, bool collectContextKeysForSubmenus)
        : m_id(id), m_collectContextKeysForSubmenus(collectContextKeysForSubmenus)
    {
        refresh();
    }
    virtual ~MenuInfoSnapshot() = default;

    const QSet<QString> &allMenuIds() const { return m_allMenuIds; }
    const QSet<QString> &structureContextKeys() const { return m_structureContextKeys; }
    const QSet<QString> &preconditionContextKeys() const { return m_preconditionContextKeys; }
    const QSet<QString> &toggledContextKeys() const { return m_toggledContextKeys; }

    void refresh()
    {
        m_allMenuIds.clear();
        m_structureContextKeys.clear();
        m_preconditionContextKeys.clear();
        m_toggledContextKeys.clear();

        const QList<RibbonMenuItem> menuItems = sort(menuRegistry().getMenuItems(m_id));
        for (const auto &item : menuItems)
            collectContextKeysAndSubmenuIds(item);
        m_allMenuIds.insert(m_id);
    }

protected:
    virtual QList<RibbonMenuItem> sort(QList<RibbonMenuItem> menuItems) { return menuItems; }

    QString m_id;
    bool m_collectContextKeysForSubmenus = false;
    QList<MenuItemGroup> m_menuGroups;

private:
    // 对位基准 _fillInKbExprKeys(exp, set)：本仓 when 以 QString 承载，整串作为一个键。
    static void fillInKeys(const QString &when, QSet<QString> &set)
    {
        if (!when.isEmpty())
            set.insert(when);
    }
    void collectContextKeysAndSubmenuIds(const RibbonMenuItem &item)
    {
        fillInKeys(item.when, m_structureContextKeys);
        if (!item.submenuId.isEmpty())
        {
            fillInKeys(item.when, m_toggledContextKeys);
            if (m_collectContextKeysForSubmenus)
            {
                for (const auto &sub : menuRegistry().getMenuItems(item.submenuId))
                    collectContextKeysAndSubmenuIds(sub);
                m_allMenuIds.insert(item.submenuId);
            }
        }
    }

    QSet<QString> m_allMenuIds;
    QSet<QString> m_structureContextKeys;
    QSet<QString> m_preconditionContextKeys;
    QSet<QString> m_toggledContextKeys;
};

// 对位基准 menuService.ts:325 `class MenuInfo extends MenuInfoSnapshot`：
// 覆写 _sort（compareMenuItems），并按 when 过滤后生成 action groups。
class MenuInfo final : public MenuInfoSnapshot
{
public:
    MenuInfo(const QString &id, const QStringList &contextKeys, bool collectContextKeysForSubmenus)
        : MenuInfoSnapshot(id, collectContextKeysForSubmenus), m_contextKeys(contextKeys)
    {
    }

    // createActionGroups(options): [string, Array][]。本仓摊平为 QList<MenuItemAction>。
    QList<RibbonMenuItem> createActionGroups()
    {
        QList<RibbonMenuItem> result;
        const QList<RibbonMenuItem> items = sort(menuRegistry().getMenuItems(m_id));
        for (const auto &item : items)
        {
            if (!m_contextKeys.isEmpty() && item.when.isEmpty())
                continue;
            result.append(item);
        }
        return result;
    }

protected:
    QList<RibbonMenuItem> sort(QList<RibbonMenuItem> menuItems) override
    {
        std::stable_sort(menuItems.begin(), menuItems.end(),
                         [](const RibbonMenuItem &a, const RibbonMenuItem &b) { return compareMenuItems(a, b); });
        return menuItems;
    }

private:
    QStringList m_contextKeys;
};

// 前向声明：MenuImpl::getActions / MenuService 成员在下方定义。
QList<actions::MenuItemAction> collectActions(const QString &menuId, commands::IContextKeyService *context);

// 对位基准 MenuImpl（menuService.ts:400）：持 menuId + context，getActions 现场求值。
class MenuImpl final : public actions::IMenu
{
public:
    MenuImpl(const QString &menuId, commands::IContextKeyService *context) : m_menuId(menuId), m_context(context) {}

    QList<actions::MenuItemAction> getActions() override { return collectActions(m_menuId, m_context); }

    foundation::Event<void> onDidChange() override { return m_onDidChange.event(); }

private:
    QString m_menuId;
    commands::IContextKeyService *m_context;
    foundation::Emitter<void> m_onDidChange;
};

// 对位基准 menuService.ts:20 `class MenuService extends Disposable implements IMenuService`：
// 完整服务面：createMenu / getMenuActions / getMenuContexts / resetHiddenStates。
// 命名空间隔离于 actions::MenuService（其承载 IMenuService 接口，供服务注册使用）。
class MenuService
{
public:
    // createMenu(id, context): IMenu
    std::unique_ptr<actions::IMenu> createMenu(const QString &id, commands::IContextKeyService *context) const
    {
        return std::make_unique<MenuImpl>(id, context);
    }
    // getMenuActions(id, context): [string, Array][]
    QList<actions::MenuItemAction> getMenuActions(const QString &id, commands::IContextKeyService *context) const
    {
        return collectActions(id, context);
    }
    // getMenuContexts(id): ReadonlySet<string>
    QSet<QString> getMenuContexts(const QString &id) const
    {
        MenuInfoSnapshot info(id, false);
        QSet<QString> out = info.structureContextKeys();
        out.unite(info.preconditionContextKeys());
        out.unite(info.toggledContextKeys());
        return out;
    }
    // resetHiddenStates(ids?): void
    void resetHiddenStates(const QStringList &ids = {}) { m_hiddenStates.reset(ids); }

private:
    PersistedMenuHideState m_hiddenStates;
};

// 对位基准 menuService.ts:182-193 `createMenuActionGroups`：
// MenuRegistry.getMenuItems(id).filter(contextMatchesRules) 再 sort(MenuInfo.compareMenuItems)。
QList<actions::MenuItemAction> collectActions(const QString &menuId, commands::IContextKeyService *context)
{
    QList<actions::MenuItemAction> result;
    for (const auto &item : menuRegistry().getMenuItems(menuId))
    {
        if (!context || !context->contextMatchesRules(item.when))
            continue;
        actions::MenuItemAction action;
        if (!item.submenuId.isEmpty())
        {
            action.actions = collectActions(item.submenuId, context);
            if (action.actions.isEmpty())
                continue;
            action.label = item.label.isEmpty() ? item.submenuId : item.label;
            action.group = item.group;
            action.order = item.order;
        }
        else
        {
            action.id = item.command;
            action.label = item.label.isEmpty() ? item.command : item.label;
            action.group = item.group;
            action.order = item.order;
        }
        result.append(action);
    }
    std::stable_sort(
        result.begin(), result.end(),
        [](const actions::MenuItemAction &a, const actions::MenuItemAction &b) { return compareMenuItems(a, b); });
    return result;
}

} // namespace

std::unique_ptr<actions::IMenu> actions::MenuService::createMenu(const QString &menuId,
                                                                 commands::IContextKeyService *context)
{
    return std::make_unique<MenuImpl>(menuId, context);
}

QList<actions::MenuItemAction> actions::MenuService::getMenuActions(const QString &menuId,
                                                                    commands::IContextKeyService *context)
{
    return collectActions(menuId, context);
}

} // namespace nextpilot::plotscope::workbench
