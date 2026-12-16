#include "parts/views/viewPane.h"

#include "platform/actions/common/actions.h"
#include "platform/actions/common/actions.h"
#include "base/browser/ui/actionbar/actionbar.h"
#include "platform/commands/common/commands.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "workbench/services/themes/browser/workbenchThemeService.h"

#include <QAction>
#include <QHash>
#include <QIcon>
#include <QStyle>
#include <QVariant>
#include <QWidget>

namespace nextpilot::plotscope::workbench {

ViewPane::~ViewPane()
{
    // ActionBar 是纯账本 QObject（parent 为空），随本部件销毁；其登记的 QAction parent 是 dock，
    // 由 dock 父子树释放，这里只销毁账本本身。
    qDeleteAll(m_titleActionBars);
    m_titleActionBars.clear();
}

QList<QAction *> ViewPane::titleActions(QWidget *parent, const QString &viewId)
{
    m_titleActions.remove(viewId);
    // 对位基准：重建该视图标题栏前先 clear 旧动作栏账本（QAction parent = dock，随 dock 销毁）。
    if (base::ActionBar *old = m_titleActionBars.take(viewId))
        delete old;
    if (!m_menus || !m_commands || viewId.isEmpty())
        return {};

    auto *bar = new base::ActionBar(parent);
    m_titleActionBars.insert(viewId, bar);

    QList<QAction *> actions;
    const QList<workbench::RibbonMenuItem> items = m_menus->getMenuItems(workbench::MenuId::viewTitle());
    for (const workbench::RibbonMenuItem &item : items)
    {
        const auto *meta = m_commands ? m_commands->getCommandPresentation(item.command) : nullptr;
        if (!meta)
            continue;
        const QString when = item.when.isEmpty() ? meta->when : item.when;

        // VSCode 视图作用域：when 必须显式命中本视图（`view` 键 = 当前 viewId，由本部件
        // 注入求值上下文）；空 when 的条目不挂到任何视图。
        if (when.isEmpty())
            continue;
        const QHash<QString, QVariant> overlay{{QStringLiteral("view"), viewId}};
        if (!commands::contextKeyService().whenExpr(when).evaluate(
                commands::contextKeyService().createOverlay(overlay)))
            continue;

        const QString text = item.label.isEmpty() ? meta->title : item.label;
        const QString iconName = item.icon.isEmpty() ? meta->icon : item.icon;
        QIcon icon = iconName.isEmpty() ? (parent ? parent->style()->standardIcon(QStyle::SP_BrowserReload) : QIcon())
                                        : WorkbenchThemeService::iconFor({iconName});

        // 对位基准 ActionBar.push()：登记视图标题栏动作视图项（QAction parent = dock 宿主）。
        base::IAction spec;
        spec.label = text;
        spec.tooltip = text;
        spec.icon = icon;
        QAction *action = bar->push(spec);

        // 点击走同一个命令执行路径（与按钮/快捷键同一条）。
        const QString commandId = item.command;
        if (m_commands)
            QObject::connect(action, &QAction::triggered, parent, [this, commandId]() {
                QString error;
                m_commands->execute(commandId, &error);
            });
        actions << action;
    }

    if (!actions.isEmpty())
        m_titleActions.insert(viewId, actions);
    // 视图自报的动作（contrib 侧 addViewTitleAction 登记）排在声明条目之后：VSCode 里
    // 这类 `menuActions.push()` 的动作在标题栏右侧，与 contributes.menus 的条目同栏。
    for (QAction *extra : m_viewTitleActions.value(viewId))
    {
        if (extra && !actions.contains(extra))
            actions << extra;
    }
    if (!actions.isEmpty())
        m_titleActions.insert(viewId, actions);
    return actions;
}

void ViewPane::addViewTitleAction(const QString &viewId, QAction *action)
{
    if (viewId.isEmpty() || !action)
        return;
    m_viewTitleActions[viewId].append(action);
}

} // namespace nextpilot::plotscope::workbench
