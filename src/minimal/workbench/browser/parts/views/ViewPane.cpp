#include "parts/views/ViewPane.h"

#include "platform/actions/common/MenuId.h"
#include "platform/actions/common/MenuRegistry.h"
#include "ActionBar.h"
#include "commands/CommandsRegistry.h"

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
        const workbench::UiAction &ua = item.action;
        if (ua.id.isEmpty())
            continue;

        // VSCode 视图作用域：when 必须显式命中本视图（`view` 键 = 当前 viewId，由本部件
        // 注入求值上下文）；空 when 的条目不挂到任何视图。
        if (ua.when.isEmpty())
            continue;
        if (!m_commands)
            continue;
        const QHash<QString, QVariant> overlay{{QStringLiteral("view"), viewId}};
        if (!m_commands->whenExpr(ua.when).evaluate(m_commands->contextKeyService().createOverlay(overlay)))
            continue;

        // 标题栏动作用动作声明本身的文案/图标；命令元数据只服务菜单与命令面板。
        auto *action = base::ActionBar::create(parent, base::IAction{});
        const QString text = ua.label;
        action->setText(text);
        action->setToolTip(text);
        if (!ua.icon.isEmpty())
            action->setIcon(QIcon(QStringLiteral(":/icons/%1.svg").arg(ua.icon)));
        else
            action->setIcon(parent ? parent->style()->standardIcon(QStyle::SP_BrowserReload) : QIcon());

        // 点击走同一个命令执行路径（与按钮/快捷键同一条）。
        const QString commandId = ua.id;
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
