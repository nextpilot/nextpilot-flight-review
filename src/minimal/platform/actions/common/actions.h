#pragma once

// actions.h —— 对位 VSCode src/vs/platform/actions/common/actions.ts。
// 该文件在基准同时定义 MenuId(actions.ts:96) / IMenuItem / MenuRegistry(actions.ts:530)，
// 本仓按管理员 52586169 第1步把 MenuId.h + MenuRegistry.h 并入此处，不另立文件。
// 类名/方法签名保持 PascalCase 不变。

#include <QHash>
#include <QList>
#include <QMetaObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include "base/common/errors.h"
#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "platform/commands/common/commands.h"
#include "platform/keybinding/common/keybindingsRegistry.h"
#include "platform/instantiation/common/instantiation.h"

namespace nextpilot::plotscope {
namespace commands {
class IContextKeyService; // 前置声明，避免 actions.h → contextkey 反向依赖。
}
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::workbench {

// 菜单标识（VSCode `src/vs/platform/actions/common/actions.ts` 的 `MenuId`）。
//
// 值域只允许本文件里的形态：`menubar/<pageId>`、`view/title` 等固定 id。
// 过去工作台里拼的 RibbonPage 页路径字符串一律作废——RibbonPage 只是 BrowserTitlebarPart 内部控件名。
struct MenuId
{
    // 菜单栏某一页：`menubar/<pageId>`，pageId 来自 contributes，与 `dock()` / openView 同源。
    static QString menubar(const QString &pageId);

    // 容器标题栏（VSCode `MenuId.ViewContainerTitle`）。
    static QString viewContainerTitle();

    // 视图标题栏（VSCode `MenuId.ViewTitle`）。
    static QString viewTitle();

    // 视图项右键（VSCode `MenuId.ViewItemContext`）。
    static QString viewItemContext();

    // 命令面板（VSCode `MenuId.CommandPalette`，actions.ts:100 `new MenuId('CommandPalette')`）。
    // 基准 registerAction2 在 f1 为真时把命令贡献到此菜单，命令面板 provider 从
    // `MenuRegistry.getMenuItems(MenuId.CommandPalette)` 收集候选；本仓 1:1 对位该贡献点，
    // 使新增命令只需 f1 或 appendMenuItem，无需改命令面板文件。
    static QString commandPalette();

    // ---- 右键/上下文菜单 MenuId：对位基准 actions.ts 的静态不透明实例 ----
    // EditorContext      = new MenuId('EditorContext')      (actions.ts:114)
    // EditorTitle        = new MenuId('EditorTitle')        (actions.ts:121)
    // EditorTitleContext = new MenuId('EditorTitleContext') (actions.ts:128)
    // ExplorerContext    = new MenuId('ExplorerContext')    (actions.ts:141)
    // OpenEditorsContext = new MenuId('OpenEditorsContext') (actions.ts:174)
    // 基准 MenuId 构造器私有、实例不透明（只有 .id）；C++ 承载为 QString 工厂，
    // 返回值就是基准 new MenuId('...') 里的字符串，调用方不得拼字面量。
    static QString editorContext();
    // 编辑器组标题栏"..."动作菜单（对位基准 MenuId.EditorTitle）：与页签右键的
    // EditorTitleContext 是两个不同菜单，基准各挂不同动作集，不得混用。
    static QString editorTitle();
    static QString editorTitleContext();
    static QString explorerContext();
    static QString openEditorsContext();
};

// ---- place key → MenuId 单表 ----
// 对位基准 workbench/services/actions/common/menusExtensionPoint.ts 的 place 表
// （menusExtensionPoint.ts:82/88/93 等 place → MenuId 的唯一定义处）。
// 基准把这张表放在 workbench 层，是因为注册菜单项的入口（menusExtensionPoint）在那里；
// 但 contributes.menus 的 place 校验发生在声明层（platform/extensions/common），
// 表若留在 workbench 会让声明层反向依赖工作台。故表的承载随 MenuId 一起放在
// platform/actions/common：声明层用它认 place，工作台用它取 MenuId，全仓只此一处枚举。
// place 未登记返回空串；调用方据此判定"未支持的菜单 place"。

// place key 原串 → MenuId 不透明 id；未知 place 返回空串。
QString menuIdForPlace(const QString &place);

// place 是否在表内（声明层据此决定是否跳过该 place 的贡献）。
bool isKnownMenuPlace(const QString &place);

// 全部已登记 place（诊断/白名单求值用，避免另一处手写枚举）。
QStringList knownMenuPlaces();

} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::workbench {

// 菜单注册表（VSCode `src/vs/platform/actions/common/actions.ts` 的 `MenuRegistry`）。
//
// VSCode 形态：贡献在激活时静态登记菜单项（`appendMenuItem(menuId, item)`），
// 读取用 `getMenuItems(menuId)`，变更发 `onDidChangeMenu` 事件。
// 菜单不是动态数据源：没有 per-menu provider、没有工作台侧注册。
// 本类不创建 QAction、不渲染——那是 gui 层 ActionBar / Part 的事。
// VSCode `IMenuItem`（actions.ts:18）——基类只用基准名、只放基准字段，形质照抄：
//   command / alt / when / group / order / isHiddenByDefault。
// 本仓 SARibbon 对接所需的呈现字段不混入基类，另立派生类 RibbonMenuItem（用户裁定：
// 基准名留给基准契约，自造扩展单独成类、一眼可分）。
struct IMenuItem
{
    QString command;                // VSCode `IMenuItem.command`：命令 id
    QString alt;                    // VSCode `IMenuItem.alt`：替代命令 id（可选）
    QString when;                   // VSCode `IMenuItem.when`：可见性条件（空 = 恒真）
    QString group;                  // VSCode `IMenuItem.group`
    int order = 0;                  // VSCode `IMenuItem.order`
    bool isHiddenByDefault = false; // VSCode `IMenuItem.isHiddenByDefault`
};

// 对位基准 ISubmenuItem（actions.ts:31）：菜单里可贡献一个 submenu 项（而非命令项）。
// title/submenu/when/group/order 逐字段照抄；toggled/isSelection/图标等 DOM/键盘专属面，
// 本仓 submenu 渲染只取标题与子项，不承载（C 类形式差异，不搬）。
// 对位 actions.ts:79 isISubmenuItem 的判据：submenu id 非空即 submenu 项。
struct ISubmenuItem
{
    QString title;   // ICommandActionTitle → C++ 承载为 label 串
    QString submenu; // MenuId（不透明 id 值）
    QString when;
    QString group;
    int order = 0;
};
inline bool isISubmenuItem(const ISubmenuItem &item) { return !item.submenu.isEmpty(); }

// SARibbon 扩展对接（第三方基座豁免）：呈现字段自成派生类，与基准契约严格分离。
// value = 基准 ICommandAction.arguments 的 C++ 形态；owner = 基准 IDisposable 返回值的
// C++ 形态；其余为 Ribbon renderer 的呈现面（标题/图标/按钮形态/图库归属）。
struct RibbonMenuItem : public IMenuItem
{
    QVariant value;
    QString owner;
    QString label; // 显式标题；空 = 取 command metadata.title
    QString icon;  // 显式图标；空 = 取 command metadata.icon

    // 呈现侧键：actionId 空时退回 command（VSCode 二者同值）；有值时按钮/图库/快捷键
    // 共用它，同一 command 可由多个 action 入口引用而不被菜单去重吃掉。
    QString actionId;
    bool checkable = false; // 切换态按钮（网格/边框/图例/工具模式）
    bool large = false;     // 显式声明主入口（Ribbon 大按钮）
    QString galleryGroup;   // 非空则进图库，按组名聚合
    // 非空 = 本项是宿主动作按钮的下拉菜单项（值是宿主 actionId），不进分组按钮区。
    // 与宿主必须声明在同一 ribbon 组，跨组不装配。
    QString submenuHost;
    // 仅宿主动作用：本动作在下拉菜单里的文案；空 = 与按钮同名。
    // 按钮受宽度限制只能放短名（截图），下拉里可写完整说法（整个窗口）。
    QString submenuLabel;

    // 对位基准 ISubmenuItem.submenu（actions.ts:33）：非空 = 本登记项是 submenu 项。
    // C++ 承载把 union `IMenuItem | ISubmenuItem` 统一存进本结构（appendMenuItem 两个重载），
    // 避免 MenuRegistry 内部再立 variant 容器；menuService 据此递归展开子菜单。
    QString submenuId;

    // 构造函数：基准基类字段 + Ribbon 扩展字段（C++ 聚合初始化不支持跨继承平铺，改用显式构造）。
    RibbonMenuItem(QString command_, QString group_, QString when_, QVariant value_, int order_, QString owner_,
                   QString label_ = {}, QString icon_ = {}, QString actionId_ = {}, bool checkable_ = false,
                   bool large_ = false, QString galleryGroup_ = {}, QString alt_ = {}, bool isHiddenByDefault_ = false,
                   QString submenuHost_ = {}, QString submenuLabel_ = {}, QString submenuId_ = {})
        : IMenuItem{std::move(command_), std::move(alt_), std::move(when_),
                    std::move(group_),   order_,          isHiddenByDefault_},
          value(std::move(value_)), owner(std::move(owner_)), label(std::move(label_)), icon(std::move(icon_)),
          actionId(std::move(actionId_)), checkable(checkable_), large(large_), galleryGroup(std::move(galleryGroup_)),
          submenuHost(std::move(submenuHost_)), submenuLabel(std::move(submenuLabel_)), submenuId(std::move(submenuId_))
    {
    }
};

inline QString menuItemActionId(const RibbonMenuItem &item)
{
    return item.actionId.isEmpty() ? item.command : item.actionId;
}

// ---- 运行时菜单契约：对位基准 vs/platform/actions/common（actions.ts:408-470,
//      menuService.ts:20）----
// 命名空间 `actions` 对位基准模块路径 platform/actions；它把运行时 IMenu 与
// extensions.ts:95 的 manifest IMenu（workbench 域）分开——基准里二者分属两个模块、
// 同名不冲突，C++ 用命名空间还原这层模块隔离，两个 IMenu 都保留基准原名。
// 基准 menuService.ts 只 `class MenuService implements IMenuService`、不定义接口；
// 故接口归 actions.h（与 MenuId / IMenuItem / MenuRegistry 同文件），实现归 menuService.cpp。
namespace actions {

// 对位基准 actions.ts:472 `type ICommandsMap = Map<string, ICommandAction>`：
// 命令 id -> 命令元数据的映射。本仓命令元数据以字符串承载，QHash 忠实承载 Map 语义。
struct ICommandsMap
{
    QHash<QString, QString> commands;
};

// 对位基准 actions.ts:666 `MenuItemAction implements IAction`（菜单项的可执行承载）。
// 基准把子菜单项单列一型 `SubmenuItemAction extends SubmenuAction`（actions.ts:642，
// 子项 `readonly IAction[]`）；C++ 值语义下 QList 不能切片，故把子项面并入同一结构：
// **actions 非空即对位 SubmenuItemAction 项**（基准按类型区分，本仓按该字段区分）。
// 字段名按基准：id 对位 ICommandAction.id，actions 对位 SubmenuItemAction.actions，
// group/order 对位 IMenuItem.group / IMenuItem.order（组内排序元数据）。
// 基准 IAction 的事件面（onDidChange）在本仓无订阅者，故以值语义承载。
struct MenuItemAction
{
    QString id;
    QString label;
    QString tooltip;
    QString group;
    int order = 0;
    bool enabled = true;
    std::optional<bool> checked;
    QString groupTitle;
    std::function<void(const QVariantMap &)> run;
    QList<MenuItemAction> actions;
};

// 对位基准 IMenu（actions.ts:415）：getActions + onDidChange，IDisposable→RAII 析构。
class IMenu
{
public:
    virtual ~IMenu() = default;
    virtual QList<MenuItemAction> getActions() = 0;
    virtual foundation::Event<void> onDidChange() = 0;
};

// 对位基准 IMenuService（actions.ts:437-470）：createMenu + getMenuActions。
// getMenuActions 是 contextMenuService.ts:91 从 menuId 取菜单项的入口；本仓 C++ 承载
// 把它与 createMenu 并列暴露（基准二者同接口，只是 getMenuActions 不建 IMenu 对象）。
class IMenuService
{
public:
    virtual ~IMenuService() = default;
    virtual std::unique_ptr<IMenu> createMenu(const QString &menuId, commands::IContextKeyService *context) = 0;
    virtual QList<MenuItemAction> getMenuActions(const QString &menuId, commands::IContextKeyService *context) = 0;
};

// 对位基准 menuService.ts:20 `class MenuService extends Disposable implements IMenuService`。
// 服务实现随契约同处（本仓惯例：descriptor 需可见 ctor），注册在 workbench.common.main.cpp。
class MenuService final : public IMenuService
{
public:
    std::unique_ptr<IMenu> createMenu(const QString &menuId, commands::IContextKeyService *context) override;
    QList<MenuItemAction> getMenuActions(const QString &menuId, commands::IContextKeyService *context) override;
};

} // namespace actions

// 服务标识（对位基准 `IMenuService = createDecorator('menuService')`）。
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<actions::IMenuService> MenuService{"menuService"};
} // namespace Extensions

// 菜单/组只剩**展示元数据**（标题、顺序），不含任何命令：
// - 菜单 = VSCode menubar 的一个顶层菜单（`MenuId::menubar(pageId)`），标题/顺序在 VSCode 里
//   由 menubar 控件持有；本仓 Ribbon 是同一批菜单的另一个 renderer，所以把标题/顺序登记在此。
// - 组 = `IMenuItem.group` 的显示名与顺序。VSCode 的 menubar 不给组标题（ribbon 才有），
//   这是本仓 Ribbon renderer 需要的展示信息，与命令声明严格分离。
//
// 判据（不许违反）：命令只经 `appendMenuItem` 登记一次；`registerMenu` / `registerMenuGroup`
// 永远不带命令、不带回调、不维护条目列表。命令元数据归 `commands::CommandsRegistry`。

// SARibbon 菜单展示元数据（第三方基座豁免；基准 menubar 标题由控件持有、不进 MenuRegistry）。
struct RibbonMenu
{
    QString menuId;
    QString title;
    int order = 0;
    QString owner;
};

// VSCode `IMenuGroup`（actions.ts:87）——基类只用基准名、只放基准字段：
//   group（组标识）/ title（非交互组标题）。
struct IMenuGroup
{
    QString group;
    QString title;
};

// SARibbon 组展示与卸载对接（第三方基座豁免）：menuId 归属 / order 排序 / owner 撤销，自成派生类。
struct RibbonMenuGroup : public IMenuGroup
{
    QString menuId;
    int order = 0;
    QString owner;
};

// 对位基准 actions.ts:508 IMenuRegistry（菜单登记接口）。
// MenuRegistry 是它的具体实现（本仓带 Ribbon 呈现扩展），显式继承使基准接口在公共面有具名承载者。
class IMenuRegistry
{
public:
    virtual ~IMenuRegistry() = default;
    virtual std::unique_ptr<base::IDisposable> appendMenuItem(const QString &menuId, const RibbonMenuItem &item) = 0;
    virtual std::unique_ptr<base::IDisposable> appendMenuItem(const QString &menuId, const ISubmenuItem &item) = 0;
    virtual QList<RibbonMenuItem> getMenuItems(const QString &menuId) const = 0;
};

// 对位基准 actions.ts:474 IMenuRegistryChangeEvent（has(id) 判定菜单是否受影响）。
// 命名空间级具名接口；MenuRegistry::MenuRegistryChangeEvent 是其值语义承载实现。
struct IMenuRegistryChangeEvent
{
    virtual ~IMenuRegistryChangeEvent() = default;
    virtual bool has(const QString &id) const = 0;
};

// 对位基准 actions.ts:478 `class MenuRegistryChangeEvent`（非 export，守卫计入具名类）：
// for(id) 按 id 缓存单例；merge(events) 归并；has(id) 判等。本仓 MenuId 以 QString 承载。
class MenuRegistryChangeEvent
{
public:
    static MenuRegistryChangeEvent &forId(const QString &id)
    {
        auto it = all().find(id);
        if (it == all().end())
            it = all().insert(id, MenuRegistryChangeEvent(id));
        return it.value();
    }

    // 对位基准 merge(events): IMenuRegistryChangeEvent[] -> IMenuRegistryChangeEvent。
    // 本仓以 id 集合承载归并结果（std::set 语义：has 即 contains）。
    struct Merged : IMenuRegistryChangeEvent
    {
        QSet<QString> ids;
        bool has(const QString &id) const override { return ids.contains(id); }
    };
    static Merged merge(const QList<const IMenuRegistryChangeEvent *> &events)
    {
        Merged out;
        for (const auto *item : events)
        {
            if (auto *impl = dynamic_cast<const MenuRegistryChangeEvent *>(item))
                out.ids.insert(impl->m_id);
        }
        return out;
    }

    bool has(const QString &id) const { return id == m_id; }

private:
    explicit MenuRegistryChangeEvent(QString id) : m_id(std::move(id)) {}
    static QHash<QString, MenuRegistryChangeEvent> &all()
    {
        static QHash<QString, MenuRegistryChangeEvent> cache;
        return cache;
    }
    QString m_id;
};

class MenuRegistry : public QObject, public IMenuRegistry
{
    Q_OBJECT

public:
    explicit MenuRegistry(QObject *parent = nullptr);

    // 对位基准 IMenuRegistryChangeEvent（actions.ts:474）：C++ 承载 Set 为 QStringList，
    // has(id) 语义与基准一致。
    struct MenuRegistryChangeEvent final : public IMenuRegistryChangeEvent
    {
        explicit MenuRegistryChangeEvent(QStringList value) : ids(std::move(value)) {}
        QStringList ids;
        bool has(const QString &id) const override { return ids.contains(id); }
    };

    // `MenuRegistry.appendMenuItem(menu, item): IDisposable`：VSCode 原签名，返回句柄 dispose
    // 撤销本次登记；item.owner 另用于卸载时整批撤销。同 menuId 同 id 先到者为准。
    // 存 RibbonMenuItem（含基准 IMenuItem 契约 + Ribbon 呈现扩展）。
    std::unique_ptr<base::IDisposable> appendMenuItem(const QString &menuId, const RibbonMenuItem &item) override;

    // 对位基准 appendMenuItem(menu, item: IMenuItem | ISubmenuItem)（actions.ts:519）的
    // ISubmenuItem 一支。C++ 承载：转成 submenuId 非空的 RibbonMenuItem 存同一容器，
    // 语义等价于 union 的另一支；menuService 读 submenuId 递归展开。
    std::unique_ptr<base::IDisposable> appendMenuItem(const QString &menuId, const ISubmenuItem &item) override;

    // 对位基准 appendMenuItems(items): IDisposable。
    std::unique_ptr<base::IDisposable> appendMenuItems(const QList<std::pair<QString, RibbonMenuItem>> &items);

    // 撤销某 owner 在 menuId 下的登记（扩展卸载路径）。
    int removeMenuItems(const QString &menuId, const QString &owner);
    // 按 owner 跨菜单整批撤（扩展卸载路径）。
    int removeMenuItemsByOwner(const QString &owner);

    // `MenuRegistry.getMenuItems`：登记顺序，同 id 只出第一条。
    QList<RibbonMenuItem> getMenuItems(const QString &menuId) const override;

    // 菜单与组的展示元数据（无命令）：登记/撤销/读回。
    void registerMenu(const QString &menuId, const QString &title, int order, const QString &owner);
    void registerMenuGroup(const QString &menuId, const QString &group, const QString &title, int order,
                           const QString &owner);
    int removeMenuMetadata(const QString &owner);
    QList<RibbonMenu> menus() const;
    QList<RibbonMenuGroup> menuGroupsOf(const QString &menuId) const;

    // 对位基准 onDidChangeMenu: Event<IMenuRegistryChangeEvent>。C++ 承载：订阅返回 IDisposable
    // 句柄，listener 收到变更事件（含 menuId 集合，可 .has(id) 过滤）。
    std::unique_ptr<base::IDisposable> onDidChangeMenu(std::function<void(const MenuRegistryChangeEvent &)> listener);

signals:
    void menuChanged(const QString &menuId);

private:
    QHash<QString, QList<RibbonMenuItem>> m_items;
    QHash<QString, RibbonMenu> m_menus;  // menuId -> 展示元数据
    QList<RibbonMenuGroup> m_menuGroups; // 按登记序
};

// 对位 VSCode `export const MenuRegistry`：模块级单例，不是服务。
// 对位基准 `MenuItem`/`MenuRegistry` 的进程级登记面。
MenuRegistry &menuRegistry();

// ---- Action2 / registerAction2（对位 vs/platform/actions/common/actions.ts:760-874）----
// VSCode 用一个 descriptor 同时声明命令、菜单、快捷键、命令面板入口，registerAction2
// 把它拆成 CommandsRegistry.registerCommand + MenuRegistry.appendMenuItem + 元数据三处登记。

// Action2 descriptor 的 menu 元素：基准是内联匿名类型
//   `{ id: MenuId; precondition? } & Omit<IMenuItem,'command'>`（actions.ts:768），
// C++ 必须有具名类。基准字段（id/group/when/order...）+ Ribbon 呈现扩展（label/icon/large），
// 故名带 Ribbon 前缀，明确是本仓对接口令的扩展类，不与基准名混淆。
struct RibbonActionMenuItem
{
    QString menuId; // VSCode `id: MenuId`（本仓 `menubar/<pageId>` 等字符串）
    QString group;  // VSCode `IMenuItem.group`
    QString when;   // VSCode `IMenuItem.when` / precondition
    int order = 0;  // VSCode `IMenuItem.order`

    // ---- SARibbon 扩展对接保留（第三方基座豁免；基准无）----
    QString label;
    QString icon;
    bool large = false;
};

// === 对位基准 actions.ts 的具名数据契约（一比一补齐，部分当前无使用者）===

// 对位基准 actions.ts:394 IMenuActionOptions。
// arg/args: unknown → QVariant / QVariantList（C++ 承载任意值）。
struct IMenuActionOptions
{
    QVariant arg;
    QList<QVariant> args;
    bool shouldForwardArgs = false;
    bool renderShortTitle = false;
};

// 对位基准 actions.ts:401 IMenuItemActionOptions（继承 IMenuActionOptions）。
struct IMenuItemActionOptions : IMenuActionOptions
{
    QString groupTitle;
};

// 对位基准 actions.ts:432 IMenuCreateOptions。
struct IMenuCreateOptions
{
    bool emitEventsForSubmenuChanges = false;
    int eventDebounceDelay = 0;
};

// 对位基准 actions.ts:408 IMenuChangeEvent。
// menu: IMenu → const IMenu *（本仓 IMenu 接口指针），三个变化标志逐字对齐。
struct IMenuChangeEvent
{
    const actions::IMenu *menu = nullptr;
    bool isStructuralChange = false;
    bool isToggleChange = false;
    bool isEnablementChange = false;
};

// 对位基准 actions.ts:425 IMenuData。
// contexts: ReadonlySet<string> → QStringList；actions 的元组数组 → QList<pair<组名, MenuItemAction 列表>>。
struct IMenuData
{
    QStringList contexts;
    QList<std::pair<QString, QList<actions::MenuItemAction>>> actions;
};

// 对位基准 actions.ts:656 IMenuItemHide。
// hide/toggle: IAction → QVariant 承载（避开 base::IAction 字段契约联动区）。
struct IMenuItemHide
{
    bool isHidden = false;
    bool isModifiedFromDefault = false;
    QVariant hide;
    QVariant toggle;
};

// 对位基准 actions.ts:472 ICommandsMap = Map<string, ICommandAction>。
// C++ 以 QMap 承载，键为命令 id；ICommandAction 在本仓以 IMenuItem 的命令面对位。
using ICommandsMap = QMap<QString, IMenuItem>;

// 对位基准 actions.ts:642 SubmenuItemAction extends SubmenuAction（子菜单项动作）。
// 子项面 actions 由基类 actions::MenuItemAction 承载，与基准 readonly IAction[] 同义。
struct SubmenuItemAction : public actions::MenuItemAction
{
    ISubmenuItem item;
};

// 对位基准 actions.ts:764 IAction2CommonOptions（extends ICommandAction）。
// menu: OneOrN<{id:MenuId;precondition?}&Omit<IMenuItem,'command'>> → QList<RibbonActionMenuItem>；
// keybinding: OneOrN<Omit<IKeybindingRule,'id'>> → QStringList（键位串承载）。
struct IAction2CommonOptions
{
    QString title;
    QString category;
    QList<RibbonActionMenuItem> menu;
    QStringList keybinding;
};

// 对位基准 actions.ts:811 IAction2F1RequiredOptions。
struct IAction2F1RequiredOptions
{
    QString title;    // ICommandActionTitle → QString
    QString category; // keyof Categories | ILocalizedString → QString
};

// 对位基准 actions.ts:776 IBaseAction2Options（f1?: false）。
struct IBaseAction2Options : IAction2CommonOptions
{
    bool f1 = false;
};

// 对位基准 actions.ts:785 ICommandPaletteOptions（f1: true）。
struct ICommandPaletteOptions : IAction2CommonOptions
{
    QString title;
    QString category;
    bool f1 = true;
};

// 对位 `IAction2Options`（title/category/f1/menu/keybinding 合并后的 descriptor）。
struct IAction2Options
{
    QString id;       // 命令 id
    QString title;    // ICommandAction.title
    QString category; // ICommandAction.category
    QString icon;
    QString shortcut; // keybinding（字符串，注册进 KeybindingsRegistry 由调用方处理）
    QString when;     // precondition
    bool f1 = false;  // 是否进命令面板
    QList<RibbonActionMenuItem> menu;
};

// 对位 `abstract class Action2`（actions.ts:815-818）：desc + run(accessor, ...args): void。
// 基准 run 返回 void（副作用即结果），抛异常即失败；C++ 承载返回 QVariant
// （有效值 = 结果，invalid = void/失败），不引入基准没有的 Result 包装。
class Action2
{
public:
    virtual ~Action2() = default;
    virtual const IAction2Options &descriptor() const = 0;
    virtual QVariant run(const ::nextpilot::plotscope::instantiation::ServicesAccessor &accessor,
                         const QVariantMap &args) = 0;
};

// 对位 `registerAction2(ctor)`（actions.ts:821-874）：descriptor 拆成命令 handler
// （首参 accessor）+ 命令元数据 + 每个 menu 的菜单项 + 键位规则四处登记，返回 disposable。
// keybindings 对位基准 `KeybindingsRegistry.registerKeybindingRule`：本仓键位注册表由
// 组合根持有，显式注入（基准从模块单例取）。descriptor 有 shortcut 时注册一条键位规则，
// when 取 precondition——对位基准 `and(command.precondition, keybinding.when)`，本仓
// shortcut 无独立 when，等价于 and(precondition, "") = precondition。
::nextpilot::plotscope::base::IDisposable *
registerAction2(Action2 *action, ::nextpilot::plotscope::commands::CommandsRegistry &commands, MenuRegistry &menus,
                ::nextpilot::plotscope::commands::KeybindingsRegistry &keybindings);

} // namespace nextpilot::plotscope::workbench
