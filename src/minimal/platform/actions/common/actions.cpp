#include "platform/actions/common/actions.h"

#include <algorithm>

#include <QDebug>

namespace nextpilot::plotscope::workbench {

QString MenuId::menubar(const QString &pageId) { return QStringLiteral("menubar/") + pageId; }

QString MenuId::viewContainerTitle() { return QStringLiteral("viewContainer/title"); }

QString MenuId::viewTitle() { return QStringLiteral("view/title"); }

QString MenuId::viewItemContext() { return QStringLiteral("view/item/context"); }

QString MenuId::commandPalette() { return QStringLiteral("CommandPalette"); }

// 对位基准 actions.ts:114/121/128/141/174 的 `new MenuId('...')` 不透明实例。
QString MenuId::editorContext() { return QStringLiteral("EditorContext"); }

QString MenuId::editorTitle() { return QStringLiteral("EditorTitle"); }

QString MenuId::editorTitleContext() { return QStringLiteral("EditorTitleContext"); }

QString MenuId::explorerContext() { return QStringLiteral("ExplorerContext"); }

QString MenuId::openEditorsContext() { return QStringLiteral("OpenEditorsContext"); }

} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::workbench {

MenuRegistry::MenuRegistry(QObject *parent) : QObject(parent) {}

// 对位基准 appendMenuItem(menu, item): IDisposable。返回句柄 dispose 撤销本次登记。
// 判别键对位基准 `isISubmenuItem ? item.submenu.id : item.command.id`（menuService.ts:496）：
// submenu 项用 submenuId 作键，普通项用 actionId，二者互不冲突。
static QString menuEntryKey(const RibbonMenuItem &item)
{
    // isISubmenuItem 判据 = submenu 非空（actions.ts:79）；C++ 承载里 submenuId 即该字段。
    return !item.submenuId.isEmpty() ? item.submenuId : menuItemActionId(item);
}

std::unique_ptr<base::IDisposable> MenuRegistry::appendMenuItem(const QString &menuId, const RibbonMenuItem &item)
{
    const bool isSubmenu = !item.submenuId.isEmpty();
    if (menuId.isEmpty() || (!isSubmenu && item.command.isEmpty()))
        return base::toDisposable([] {});
    const QString key = menuEntryKey(item);
    for (const RibbonMenuItem &e : m_items.value(menuId))
        if (menuEntryKey(e) == key)
            return base::toDisposable([] {}); // 先到者为准（同 action 键不重复出项）
    m_items[menuId].append(item);
    emit menuChanged(menuId);
    return base::toDisposable([this, menuId, key]() {
        QList<RibbonMenuItem> &list = m_items[menuId];
        for (int i = list.size() - 1; i >= 0; --i)
            if (menuEntryKey(list.at(i)) == key)
            {
                list.removeAt(i);
                emit menuChanged(menuId);
                break;
            }
    });
}

// 对位基准 appendMenuItem 的 ISubmenuItem 一支（actions.ts:519）：转 submenuId 非空的
// RibbonMenuItem 存同一容器，label 取 title（基准 ISubmenuItem.title）。
std::unique_ptr<base::IDisposable> MenuRegistry::appendMenuItem(const QString &menuId, const ISubmenuItem &item)
{
    if (!isISubmenuItem(item))
        return base::toDisposable([] {});
    RibbonMenuItem asItem(QString(), item.group, item.when, QVariant(), item.order, QString(), item.title);
    asItem.submenuId = item.submenu;
    return appendMenuItem(menuId, asItem);
}

std::unique_ptr<base::IDisposable> MenuRegistry::appendMenuItems(const QList<std::pair<QString, RibbonMenuItem>> &items)
{
    auto store = std::make_shared<base::DisposableStore>();
    for (const auto &entry : items)
    {
        std::unique_ptr<base::IDisposable> h = appendMenuItem(entry.first, entry.second);
        if (h)
            store->add(std::shared_ptr<base::IDisposable>(std::move(h)));
    }
    return base::toDisposable([store]() { store->dispose(); });
}

int MenuRegistry::removeMenuItems(const QString &menuId, const QString &owner)
{
    int removed = 0;
    QList<RibbonMenuItem> &list = m_items[menuId];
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

QList<RibbonMenuItem> MenuRegistry::getMenuItems(const QString &menuId) const { return m_items.value(menuId); }

void MenuRegistry::registerMenu(const QString &menuId, const QString &title, int order, const QString &owner)
{
    if (menuId.isEmpty())
        return;
    // 先到者为准（同 menuId 不重复登记）；标题为空表示只占顺序，渲染侧跳过。
    if (m_menus.contains(menuId))
        return;
    m_menus.insert(menuId, RibbonMenu{menuId, title, order, owner});
    emit menuChanged(menuId);
}

void MenuRegistry::registerMenuGroup(const QString &menuId, const QString &group, const QString &title, int order,
                                     const QString &owner)
{
    if (menuId.isEmpty() || group.isEmpty())
        return;
    for (const RibbonMenuGroup &g : m_menuGroups)
        if (g.menuId == menuId && g.group == group)
            return; // 先到者为准
    m_menuGroups.append(RibbonMenuGroup{{group, title}, menuId, order, owner});
    emit menuChanged(menuId);
}

int MenuRegistry::removeMenuItemsByOwner(const QString &owner)
{
    int removed = 0;
    QStringList changed;
    for (auto it = m_items.begin(); it != m_items.end();)
    {
        QList<RibbonMenuItem> &items = it.value();
        const int before = items.size();
        items.erase(
            std::remove_if(items.begin(), items.end(), [&](const RibbonMenuItem &item) { return item.owner == owner; }),
            items.end());
        const int delta = before - items.size();
        if (delta > 0)
        {
            removed += delta;
            changed.append(it.key());
        }
        if (items.isEmpty())
            it = m_items.erase(it);
        else
            ++it;
    }
    for (const QString &menuId : changed)
        emit menuChanged(menuId);
    return removed;
}

int MenuRegistry::removeMenuMetadata(const QString &owner)
{
    int removed = 0;
    QStringList changed;
    for (auto it = m_menus.begin(); it != m_menus.end();)
    {
        if (it.value().owner == owner)
        {
            changed.append(it.key());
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
            changed.append(m_menuGroups.at(i).menuId);
            m_menuGroups.removeAt(i);
            ++removed;
        }
    }
    changed.removeDuplicates();
    for (const QString &menuId : changed)
        emit menuChanged(menuId);
    return removed;
}

QList<RibbonMenu> MenuRegistry::menus() const
{
    QList<RibbonMenu> out = m_menus.values();
    std::sort(out.begin(), out.end(), [](const RibbonMenu &lhs, const RibbonMenu &rhs) {
        if (lhs.order != rhs.order)
            return lhs.order < rhs.order;
        return lhs.menuId < rhs.menuId;
    });
    return out;
}

QList<RibbonMenuGroup> MenuRegistry::menuGroupsOf(const QString &menuId) const
{
    QList<RibbonMenuGroup> out;
    for (const RibbonMenuGroup &g : m_menuGroups)
        if (g.menuId == menuId)
            out.append(g);
    std::sort(out.begin(), out.end(), [](const RibbonMenuGroup &lhs, const RibbonMenuGroup &rhs) {
        if (lhs.order != rhs.order)
            return lhs.order < rhs.order;
        return lhs.group < rhs.group;
    });
    return out;
}

// 对位基准 onDidChangeMenu: Event<IMenuRegistryChangeEvent>。返回 IDisposable 撤销订阅。
std::unique_ptr<base::IDisposable>
MenuRegistry::onDidChangeMenu(std::function<void(const MenuRegistryChangeEvent &)> listener)
{
    QMetaObject::Connection conn = connect(this, &MenuRegistry::menuChanged, this, [listener](const QString &changed) {
        if (listener)
            listener(MenuRegistryChangeEvent{QStringList{changed}});
    });
    return base::toDisposable([conn]() mutable { QObject::disconnect(conn); });
}

MenuRegistry &menuRegistry()
{
    static MenuRegistry instance;
    return instance;
}

// ---- registerAction2（对位 vs/platform/actions/common/actions.ts:821-874）----
namespace {

class Action2Registration final : public ::nextpilot::plotscope::base::IDisposable
{
public:
    Action2Registration(::nextpilot::plotscope::commands::CommandsRegistry *commands, MenuRegistry *menus,
                        std::unique_ptr<base::IDisposable> commandRegistration,
                        std::unique_ptr<base::IDisposable> keybindingRegistration, QString owner, QStringList menuIds)
        : m_commands(commands), m_menus(menus), m_commandRegistration(std::move(commandRegistration)),
          m_keybindingRegistration(std::move(keybindingRegistration)), m_owner(std::move(owner)),
          m_menuIds(std::move(menuIds))
    {
    }

    void dispose() override
    {
        if (m_disposed)
            return;
        m_disposed = true;
        // 对位基准 registerCommand 返回的 disposable：只撤销本次注册的那一条命令。
        if (m_commandRegistration)
            m_commandRegistration->dispose();
        if (m_commands)
            m_commands->removeCommandPresentations(m_owner);
        if (m_menus)
            for (const QString &menuId : m_menuIds)
                m_menus->removeMenuItems(menuId, m_owner);
        // 对位基准 registerKeybindingRule 返回的 disposable：撤销本次注册的键位。
        if (m_keybindingRegistration)
            m_keybindingRegistration->dispose();
    }

private:
    ::nextpilot::plotscope::commands::CommandsRegistry *m_commands;
    MenuRegistry *m_menus;
    std::unique_ptr<base::IDisposable> m_commandRegistration;
    std::unique_ptr<base::IDisposable> m_keybindingRegistration;
    QString m_owner;
    QStringList m_menuIds;
    bool m_disposed = false;
};

} // namespace

::nextpilot::plotscope::base::IDisposable *
registerAction2(Action2 *action, ::nextpilot::plotscope::commands::CommandsRegistry &commands, MenuRegistry &menus,
                ::nextpilot::plotscope::commands::KeybindingsRegistry &keybindings)
{
    if (!action)
        return nullptr;
    const IAction2Options &desc = action->descriptor();
    if (desc.id.isEmpty())
        return nullptr;

    // 对位基准 `if (CommandsRegistry.getCommand(command.id)) throw`：重复 id 是编程错误，
    // 不许静默再注册一遍（本仓不用异常，改为诊断 + 拒绝，保持"硬失败、不静默"语义）。
    // 命令表是进程级单例，多 Workbench 重入时第二次注册被拒——首次注册的命令/元数据/菜单
    // 仍完整保留，功能幂等不受影响。
    if (commands.hasHandler(desc.id))
    {
        qWarning() << "Cannot register two commands with the same id:" << desc.id;
        return nullptr;
    }

    const QString owner = desc.id;

    ::nextpilot::plotscope::commands::CommandPresentation metadata;
    metadata.id = desc.id;
    metadata.title = desc.title;
    metadata.category = desc.category;
    metadata.icon = desc.icon;
    metadata.when = desc.when;
    metadata.shortcut = desc.shortcut;
    metadata.provider = owner;
    commands.addCommandPresentation(metadata);

    // 对位基准 registerCommand 返回 disposable，由 Action2Registration 持有，dispose 时撤销本次注册。
    std::unique_ptr<base::IDisposable> commandRegistration = commands.registerCommand(
        desc.id, [action](const ::nextpilot::plotscope::instantiation::ServicesAccessor &accessor,
                          const QVariantMap &args) { return action->run(accessor, args); });

    // keybinding（对位基准 actions.ts:852-867 的 registerKeybindingRule）：descriptor 有
    // shortcut 时注册一条默认键位规则。when 取 precondition——基准是
    // `ContextKeyExpr.and(command.precondition, keybinding.when)`，本仓 shortcut 为单一
    // 字符串、无独立 keybinding.when，等价于 and(precondition, "") = precondition。
    std::unique_ptr<base::IDisposable> keybindingRegistration;
    if (!desc.shortcut.isEmpty())
        keybindingRegistration = keybindings.registerKeybindingRule(desc.id, desc.shortcut, desc.when);

    QStringList menuIds;
    for (const RibbonActionMenuItem &mi : desc.menu)
    {
        // 对位基准 registerAction2 的 `appendMenuItem(item.id, {...command, ...item})`：
        // command 取命令 id，group/when/order 取基准字段（when 空则回落 precondition），
        // label/icon/large 为 Ribbon 呈现扩展。
        RibbonMenuItem item(desc.id, mi.group, mi.when.isEmpty() ? desc.when : mi.when, QVariant(), mi.order, owner,
                            mi.label.isEmpty() ? desc.title : mi.label, mi.icon.isEmpty() ? desc.icon : mi.icon,
                            QString(), false, mi.large);
        (void)menus.appendMenuItem(mi.menuId, item);
        menuIds.append(mi.menuId);
    }

    // 对位基准 actions.ts:847-849：
    //   if (f1) {
    //     MenuRegistry.appendMenuItem(MenuId.CommandPalette, { command, when: command.precondition });
    //     MenuRegistry.addCommand(command);
    //   }
    // f1 命令贡献到 MenuId.CommandPalette，命令面板 provider 从该菜单收集候选——
    // 新增命令只需 f1=true 即可进面板，不再改命令面板的数据源代码。
    // when 取 precondition（metadata 已登记，命令面板按 metadata.when 求值）。
    if (desc.f1)
    {
        (void)menus.appendMenuItem(MenuId::commandPalette(),
                                   RibbonMenuItem(desc.id, QString(), desc.when, QVariant(), 0, owner));
        menuIds.append(MenuId::commandPalette());
    }
    menuIds.removeDuplicates();

    return new Action2Registration(&commands, &menus, std::move(commandRegistration), std::move(keybindingRegistration),
                                   owner, std::move(menuIds));
}

// ---- place key → MenuId 单表（见 actions.h 的说明）----
// 对位基准 menusExtensionPoint.ts 的 place 表：
//   editor/title          → MenuId.EditorTitle        (menusExtensionPoint.ts:88)
//   explorer/context      → MenuId.ExplorerContext     (menusExtensionPoint.ts:82)
//   editor/title/context  → MenuId.EditorTitleContext  (menusExtensionPoint.ts:93)
//   editor/context        → MenuId.EditorContext       (menusExtensionPoint.ts:66)
// 值取 MenuId 静态成员（actions.ts:114/128/141），不拼字面量。
// 同时保留本仓既有 place（commandPalette / view/title / view/item/context / menubar/<pageId>），
// 确保 ps_test_contribution_parser 的既有断言不漂移。
QString menuIdForPlace(const QString &place)
{
    if (place == QLatin1String("explorer/context"))
        return MenuId::explorerContext();
    if (place == QLatin1String("editor/title"))
        return MenuId::editorTitle();
    if (place == QLatin1String("editor/title/context"))
        return MenuId::editorTitleContext();
    if (place == QLatin1String("OpenEditorsContext"))
        return MenuId::openEditorsContext();
    if (place == QLatin1String("editor/context"))
        return MenuId::editorContext();
    // 既有 place：MenuId 值保持原样（不透明化只针对新增的三个右键 place）。
    if (place == QLatin1String("commandPalette") || place == MenuId::commandPalette())
        return MenuId::commandPalette();
    if (place == QLatin1String("view/title") || place == MenuId::viewTitle())
        return MenuId::viewTitle();
    if (place == QLatin1String("view/item/context") || place == MenuId::viewItemContext())
        return MenuId::viewItemContext();
    if (place.startsWith(QLatin1String("menubar/")))
        return MenuId::menubar(place.mid(QStringLiteral("menubar/").size()));
    return QString();
}

bool isKnownMenuPlace(const QString &place) { return !menuIdForPlace(place).isEmpty(); }

QStringList knownMenuPlaces()
{
    return {QStringLiteral("commandPalette"),       QStringLiteral("editor/context"),    QStringLiteral("view/title"),
            QStringLiteral("view/item/context"),    QStringLiteral("explorer/context"),  QStringLiteral("editor/title"),
            QStringLiteral("editor/title/context"), QStringLiteral("OpenEditorsContext")};
}

} // namespace nextpilot::plotscope::workbench
