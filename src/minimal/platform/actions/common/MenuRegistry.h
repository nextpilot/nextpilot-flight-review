#pragma once

#include "workbench/common/contributions/Contribution.h"

#include <QHash>
#include <QList>
#include <QMetaObject>
#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>

namespace nextpilot::plotscope::workbench {

// 菜单注册表（VSCode `src/vs/platform/actions/common/actions.ts` 的 `MenuRegistry`）。
//
// VSCode 形态：贡献在激活时静态登记菜单项（`appendMenuItem(menuId, item)`），
// 读取用 `getMenuItems(menuId)`，变更发 `onDidChangeMenu` 事件。
// 菜单不是动态数据源：没有 per-menu provider、没有工作台侧注册。
// 本类不创建 QAction、不渲染——那是 gui 层 ActionBar / Part 的事。
// VSCode `IMenuItem`：动作本身 + 可选 group（同一菜单内的分组，VSCode 原字段）。
// SARibbon 的「组」只是渲染容器，读回时按 group 聚合，不另造层级类型。
struct IMenuItem
{
    UiAction action;
    QString group; // VSCode `IMenuItem.group`
    QString when;  // VSCode `IMenuItem.when`（可见性条件；空 = 恒真，求值归命令层）
    QString owner; // 本仓卸载归属（VSCode 用 IDisposable）
};

// 菜单/组只剩**展示元数据**（标题、顺序），不含任何命令：
// - 菜单 = VSCode menubar 的一个顶层菜单（`MenuId::menubar(pageId)`），标题/顺序在 VSCode 里
//   由 menubar 控件持有；本仓 Ribbon 是同一批菜单的另一个 renderer，所以把标题/顺序登记在此。
// - 组 = `IMenuItem.group` 的显示名与顺序。VSCode 的 menubar 不给组标题（ribbon 才有），
//   这是本仓 Ribbon renderer 需要的展示信息，与命令声明严格分离。
//
// 判据（不许违反）：命令只经 `appendMenuItem` 登记一次；`registerMenu` / `registerMenuGroup`
// 永远不带 UiAction、不带回调、不维护条目列表。
// VSCode `MenuRegistry.addCommand` 的 `ICommandHandlerDescription`：命令的展示元数据。
// 执行面在 `CommandsRegistry`，这里只存 id 空间上的标题/分类/图标/条件，供菜单与面板读取。
struct CommandMetadata
{
    QString id;
    QString title;
    QString category;
    QString icon;
    QString when;
    QString shortcut;
    QString provider;
    std::function<QString()> disabledReason;
};

struct MenuSpec
{
    QString menuId;
    QString title;
    int order = 0;
    QString owner;
};

struct MenuGroupSpec
{
    QString menuId;
    QString group;
    QString title;
    int order = 0;
    QString owner;
};

class MenuRegistry : public QObject
{
    Q_OBJECT

public:
    explicit MenuRegistry(QObject *parent = nullptr);

    // `MenuRegistry.appendMenuItem(menuId, item)`：VSCode 原签名；item.owner 用于卸载时整批撤销。
    // 同 menuId 同 id 先到者为准。
    void appendMenuItem(const QString &menuId, const IMenuItem &item);

    // 撤销某 owner 在 menuId 下的登记（扩展卸载路径）。
    int removeMenuItems(const QString &menuId, const QString &owner);

    // `MenuRegistry.getMenuItems`：登记顺序，同 id 只出第一条。
    QList<IMenuItem> getMenuItems(const QString &menuId) const;

    // 菜单与组的展示元数据（无命令）：登记/撤销/读回。
    void registerMenu(const QString &menuId, const QString &title, int order, const QString &owner);
    void registerMenuGroup(const QString &menuId, const QString &group, const QString &title, int order,
                           const QString &owner);
    int removeMenuMetadata(const QString &owner);
    QList<MenuSpec> menus() const;
    QList<MenuGroupSpec> menuGroupsOf(const QString &menuId) const;

    // `MenuRegistry.addCommand`：命令元数据，先到者为准；owner 卸载时整批撤销。
    bool addCommand(const CommandMetadata &command);
    int removeCommands(const QString &owner);
    const CommandMetadata *command(const QString &id) const;
    QList<CommandMetadata> commands() const { return m_commands; }
    QStringList commandIds() const;

    // `onDidChangeMenu`：只在该 menuId 变更时回调。
    QMetaObject::Connection onDidChangeMenu(const QString &menuId, std::function<void()> listener);

signals:
    void menuChanged(const QString &menuId);

private:
    QList<CommandMetadata> m_commands;
    QHash<QString, QList<IMenuItem>> m_items;
    QHash<QString, MenuSpec> m_menus;  // menuId -> spec
    QList<MenuGroupSpec> m_menuGroups; // 按登记序
};

} // namespace nextpilot::plotscope::workbench
