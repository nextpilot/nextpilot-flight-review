#include "base/browser/ui/actionbar/actionbar.h"

#include <QAction>
#include <QIcon>
#include <QKeySequence>
#include <QObject>

namespace nextpilot::plotscope::base {

ActionBar::ActionBar(QObject *container, QObject *parent) : QObject(parent), m_container(container) {}

ActionBar::~ActionBar()
{
    // 对位基准 dispose()：析构即放弃全部视图项账本。QAction 生命周期归宿主 QObject 父子树，
    // 这里只摘除 + 断开，避免与宿主重复 delete。
    clear();
}

void ActionBar::update(QAction *action, const IAction &item)
{
    if (!action)
        return;
    action->setText(item.label);
    action->setToolTip(item.tooltip.isEmpty() ? item.label : item.tooltip);
    if (!item.icon.isNull())
        action->setIcon(item.icon);
    // 对位 ActionViewItem.render：checked 有值才把 QAction 置为可勾选（基准 `checked !== undefined`）。
    action->setCheckable(item.checked.has_value());
    if (item.checked.has_value())
        action->setChecked(*item.checked);
    action->setShortcut(item.shortcut.isEmpty() ? QKeySequence() : QKeySequence(item.shortcut));
    if (!item.id.isEmpty())
        action->setData(item.id);
    // 对位 ActionViewItem.render 的重绑：trigger 变化时重建连接（保持原语义：仅 trigger 非空时动）。
    if (item.run)
    {
        QObject::disconnect(action, &QAction::triggered, nullptr, nullptr);
        QObject::connect(action, &QAction::triggered, action, [fn = item.run]() {
            if (fn)
                fn();
        });
    }
}

QAction *ActionBar::push(const IAction &item, const ActionBarOptions &options)
{
    // QAction parent 归宿主容器（对位基准 viewItem 挂在 domNode 下，生命周期随宿主）；
    // 无宿主时归本 ActionBar，由 clear()/析构统一释放。
    auto *action = new QAction(m_container ? m_container : this);
    update(action, item);

    // 基准 ActionBar 作为 IActionRunner 在 run 前后发 willRun/didRun（actionbar.ts:610-616）。
    // Qt 承载：QAction::triggered 时按序发射。
    QObject::connect(action, &QAction::triggered, this, [this, action]() {
        Q_EMIT willRun(action);
        Q_EMIT didRun(action);
    });

    int index = options.index;
    if (index < 0 || index >= m_viewItems.size())
        m_viewItems.append(action);
    else
        m_viewItems.insert(index, action);
    return action;
}

QList<QAction *> ActionBar::push(const QList<IAction> &items, const ActionBarOptions &options)
{
    QList<QAction *> created;
    created.reserve(items.size());
    int index = options.index;
    for (const IAction &item : items)
    {
        ActionBarOptions one;
        one.index = index;
        created << push(item, one);
        if (index >= 0)
            ++index; // 批量插入逐个后移（对位基准 push 内 index++）
    }
    return created;
}

QList<QAction *> ActionBar::viewItems() const
{
    QList<QAction *> out;
    out.reserve(m_viewItems.size());
    for (const QPointer<QAction> &action : m_viewItems)
        if (action)
            out << action.data();
    return out;
}

QAction *ActionBar::getAction(int index) const
{
    if (index < 0 || index >= m_viewItems.size())
        return nullptr;
    return m_viewItems.at(index).data();
}

bool ActionBar::hasAction(const QString &actionId) const
{
    for (const QPointer<QAction> &action : m_viewItems)
        if (action && action->data().toString() == actionId)
            return true;
    return false;
}

void ActionBar::pull(int index)
{
    if (index < 0 || index >= m_viewItems.size())
        return;
    QPointer<QAction> action = m_viewItems.takeAt(index);
    if (!action)
        return; // 宿主已销毁，账本项为空
    QObject::disconnect(action.data(), nullptr, this, nullptr);
    // parent 是宿主容器时，QAction 生命周期归宿主，这里只从账本摘除；
    // 无宿主（parent = this）时由 QObject 父子树统一销毁。
    if (action->parent() == this)
        delete action.data();
}

void ActionBar::clear()
{
    if (m_viewItems.isEmpty())
        return;
    const QList<QPointer<QAction>> items = m_viewItems;
    m_viewItems.clear();
    for (const QPointer<QAction> &action : items)
    {
        if (!action)
            continue;
        QObject::disconnect(action.data(), nullptr, this, nullptr);
        if (action->parent() == this)
            delete action.data();
    }
}

} // namespace nextpilot::plotscope::base
