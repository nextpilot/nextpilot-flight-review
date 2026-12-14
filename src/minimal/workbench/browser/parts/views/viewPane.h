#pragma once

#include "base/browser/ui/actionbar/actionbar.h"

#include <QHash>
#include <QList>
#include <QString>

class QAction;
class QWidget;

namespace nextpilot::plotscope::workbench {
class MenuRegistry;
}
namespace nextpilot::plotscope::commands {
class CommandsRegistry;
}

namespace nextpilot::plotscope::workbench {

// 视图面板（VSCode `src/vs/workbench/browser/parts/views/viewPane.ts`）。
//
// 持某视图的标题栏动作（VSCode `MenuId.ViewTitle`，条目来自 MenuRegistry 既有登记）
// 与已建动作表。dock 本体归 ADS，本类只回答"这个视图标题栏上有哪些动作"。
class ViewPane
{
public:
    ~ViewPane();

    // 菜单注册表借用（VSCode MenuRegistry）；命令注册表借用（标题/图标/执行路径）。
    void setMenuRegistry(workbench::MenuRegistry *registry) { m_menus = registry; }
    void setCommandsRegistry(commands::CommandsRegistry *commands) { m_commands = commands; }

    // 为某视图建标题栏动作；parent 是该视图的 dock。重复调用会重建（与旧口径一致）。
    QList<QAction *> titleActions(QWidget *parent, const QString &viewId);
    int titleActionCount(const QString &viewId) const { return m_titleActions.value(viewId).size(); }

    // 视图自报的标题栏动作（VSCode 里是 `viewPane.menuActions` 直接 push，不经过
    // contributes.menus）。与 MenuRegistry 的 view/title 条目合并，排在声明条目之后（更靠右）。
    void addViewTitleAction(const QString &viewId, QAction *action);

private:
    workbench::MenuRegistry *m_menus = nullptr;
    commands::CommandsRegistry *m_commands = nullptr;
    // 对位基准 ViewPane 的标题栏动作栏（MenuId.ViewTitle）：有状态 ActionBar 持有本视图
    // 的 QAction 账本；按 viewId 分栏，重复 titleActions(viewId) 时先 dispose 该栏再重建。
    QHash<QString, base::ActionBar *> m_titleActionBars;
    QHash<QString, QList<QAction *>> m_titleActions;
    QHash<QString, QList<QAction *>> m_viewTitleActions;
};

} // namespace nextpilot::plotscope::workbench
