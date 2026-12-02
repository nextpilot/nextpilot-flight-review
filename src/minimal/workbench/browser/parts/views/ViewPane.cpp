#include "parts/views/ViewPane.h"

#include "platform/actions/common/MenuId.h"
#include "platform/actions/common/MenuRegistry.h"
#include "ActionBar.h"
#include "platform/commands/common/CommandsRegistry.h"

#include <QAction>
#include <QHash>
#include <QIcon>
#include <QStyle>
#include <QVariant>
#include <QWidget>

namespace nextpilot::plotscope::workbench {

QList<QAction *> ViewPane::titleActions(QWidget *parent, const QString &viewId)
{
    m_titleActions.remove(viewId);
    if (!m_menus || !m_commands || viewId.isEmpty())
        return {};

    QList<QAction *> actions;
    const QList<workbench::IMenuItem> items = m_menus->getMenuItems(workbench::MenuId::viewTitle());
    for (const workbench::IMenuItem &item : items)
    {
        const auto *meta = m_commands ? m_commands->getCommandMetadata(item.command) : nullptr;
        if (!meta)
            continue;
        const QString when = item.when.isEmpty() ? meta->when : item.when;

        // VSCode 视图作用域：when 必须显式命中本视图（`view` 键 = 当前 viewId，由本部件
        // 注入求值上下文）；空 when 的条目不挂到任何视图。
        if (when.isEmpty())
            continue;
        const QHash<QString, QVariant> overlay{{QStringLiteral("view"), viewId}};
        if (!m_commands->whenExpr(when).evaluate(m_commands->contextKeyService().createOverlay(overlay)))
            continue;

        auto *action = base::ActionBar::create(parent, base::IAction{});
        const QString text = item.label.isEmpty() ? meta->title : item.label;
        const QString iconName = item.icon.isEmpty() ? meta->icon : item.icon;
        action->setText(text);
        action->setToolTip(text);
        if (!iconName.isEmpty())
            action->setIcon(QIcon(QStringLiteral(":/icons/%1.svg").arg(iconName)));
        else
            action->setIcon(parent ? parent->style()->standardIcon(QStyle::SP_BrowserReload) : QIcon());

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
    return actions;
}

} // namespace nextpilot::plotscope::workbench
