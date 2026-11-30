#include "platform/actions/common/MenuRegistry.h"

#include <algorithm>

namespace nextpilot::plotscope::workbench {

MenuRegistry::MenuRegistry(QObject *parent) : QObject(parent) {}

void MenuRegistry::appendMenuItem(const QString &menuId, const IMenuItem &item)
{
    if (menuId.isEmpty() || item.action.id.isEmpty())
        return;
    for (const IMenuItem &e : m_items.value(menuId))
        if (e.action.id == item.action.id)
            return; // 先到者为准（VSCode 同 menu 同 id 不重复出项）
    m_items[menuId].append(item);
    emit menuChanged(menuId);
}

int MenuRegistry::removeMenuItems(const QString &menuId, const QString &owner)
{
    int removed = 0;
    QList<IMenuItem> &list = m_items[menuId];
    for (int i = list.size() - 1; i >= 0; --i)
    {
        if (list.at(i).owner == owner)
        {
            list.removeAt(i);
            ++removed;
        }
    }
    if (removed > 0)
        emit menuChanged(menuId);
    return removed;
}

QList<IMenuItem> MenuRegistry::getMenuItems(const QString &menuId) const { return m_items.value(menuId); }

void MenuRegistry::registerMenu(const QString &menuId, const QString &title, int order, const QString &owner)
{
    if (menuId.isEmpty())
        return;
    // 先到者为准（同 menuId 不重复登记）；标题为空表示只占顺序，渲染侧跳过。
    if (m_menus.contains(menuId))
        return;
    m_menus.insert(menuId, MenuSpec{menuId, title, order, owner});
    emit menuChanged(menuId);
}

void MenuRegistry::registerMenuGroup(const QString &menuId, const QString &group, const QString &title, int order,
                                     const QString &owner)
{
    if (menuId.isEmpty() || group.isEmpty())
        return;
    for (const MenuGroupSpec &g : m_menuGroups)
        if (g.menuId == menuId && g.group == group)
            return; // 先到者为准
    m_menuGroups.append(MenuGroupSpec{menuId, group, title, order, owner});
    emit menuChanged(menuId);
}

int MenuRegistry::removeMenuMetadata(const QString &owner)
{
    int removed = 0;
    for (auto it = m_menus.begin(); it != m_menus.end();)
    {
        if (it.value().owner == owner)
        {
            it = m_menus.erase(it);
            ++removed;
        }
        else
            ++it;
    }
    for (int i = m_menuGroups.size() - 1; i >= 0; --i)
    {
        if (m_menuGroups.at(i).owner == owner)
        {
            m_menuGroups.removeAt(i);
            ++removed;
        }
    }
    return removed;
}

bool MenuRegistry::addCommand(const CommandMetadata &command)
{
    if (command.id.isEmpty() || command.title.isEmpty() || this->command(command.id))
        return false;
    m_commands.append(command);
    return true;
}

int MenuRegistry::removeCommands(const QString &owner)
{
    int removed = 0;
    for (int i = m_commands.size() - 1; i >= 0; --i)
        if (m_commands.at(i).provider == owner)
        {
            m_commands.removeAt(i);
            ++removed;
        }
    return removed;
}

const CommandMetadata *MenuRegistry::command(const QString &id) const
{
    for (const CommandMetadata &command : m_commands)
        if (command.id == id)
            return &command;
    return nullptr;
}

QStringList MenuRegistry::commandIds() const
{
    QStringList out;
    for (const CommandMetadata &command : m_commands)
        out.append(command.id);
    out.sort();
    return out;
}

QList<MenuSpec> MenuRegistry::menus() const
{
    QList<MenuSpec> out = m_menus.values();
    std::sort(out.begin(), out.end(), [](const MenuSpec &lhs, const MenuSpec &rhs) {
        if (lhs.order != rhs.order)
            return lhs.order < rhs.order;
        return lhs.menuId < rhs.menuId;
    });
    return out;
}

QList<MenuGroupSpec> MenuRegistry::menuGroupsOf(const QString &menuId) const
{
    QList<MenuGroupSpec> out;
    for (const MenuGroupSpec &g : m_menuGroups)
        if (g.menuId == menuId)
            out.append(g);
    std::sort(out.begin(), out.end(), [](const MenuGroupSpec &lhs, const MenuGroupSpec &rhs) {
        if (lhs.order != rhs.order)
            return lhs.order < rhs.order;
        return lhs.group < rhs.group;
    });
    return out;
}

QMetaObject::Connection MenuRegistry::onDidChangeMenu(const QString &menuId, std::function<void()> listener)
{
    return connect(this, &MenuRegistry::menuChanged, this, [menuId, listener](const QString &changed) {
        if (changed == menuId && listener)
            listener();
    });
}

} // namespace nextpilot::plotscope::workbench
