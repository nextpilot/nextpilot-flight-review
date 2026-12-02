#include "StatusbarService.h"

#include <QStringList>

#include <algorithm>

namespace nextpilot::plotscope::statusbar {

StatusBarItem::StatusBarItem(const QString &itemId, StatusbarService *service)
    : QObject(service), id(itemId), m_service(service)
{
}

StatusbarService::StatusbarService(QObject *parent) : QObject(parent) {}

void StatusbarService::registerSpec(const workbench::StatusbarEntry &spec)
{
    if (spec.id.isEmpty())
        return;
    if (m_specs.contains(spec.id))
        return; // 先声明者优先

    workbench::StatusbarEntry s = spec;
    if (s.provider.isEmpty())
        s.provider = QStringLiteral("module");
    m_specs.insert(s.id, s);
    // 声明里给的 text 只作**初始文案**；此后运行态文案归本类，不再回写 spec。
    m_text.insert(s.id, s.text);
    Q_EMIT statusSpecDeclared(s);
}

QList<workbench::StatusbarEntry> StatusbarService::specs() const
{
    QList<workbench::StatusbarEntry> all;
    all.reserve(m_specs.size());
    for (auto it = m_specs.constBegin(); it != m_specs.constEnd(); ++it)
        all.append(it.value());
    // 同侧小 priority 靠前；同权重按 id 字典序，保证装配顺序不影响视觉。
    std::sort(all.begin(), all.end(), [](const workbench::StatusbarEntry &a, const workbench::StatusbarEntry &b) {
        if (a.side != b.side)
            return static_cast<int>(a.side) < static_cast<int>(b.side);
        if (a.priority != b.priority)
            return a.priority < b.priority;
        return a.id < b.id;
    });
    return all;
}

QList<workbench::StatusbarEntry> StatusbarService::specsOf(workbench::StatusSide side) const
{
    QList<workbench::StatusbarEntry> out;
    for (const workbench::StatusbarEntry &s : specs())
        if (s.side == side)
            out.append(s);
    return out;
}

const workbench::StatusbarEntry *StatusbarService::spec(const QString &id) const
{
    const auto it = m_specs.constFind(id);
    return it == m_specs.constEnd() ? nullptr : &it.value();
}

int StatusbarService::unregisterSpecsByProvider(const QString &provider)
{
    QStringList removedIds;
    for (auto it = m_specs.begin(); it != m_specs.end();)
    {
        if (it.value().provider != provider)
        {
            ++it;
            continue;
        }
        removedIds.append(it.key());
        m_text.remove(it.key());
        it = m_specs.erase(it);
    }
    for (const QString &id : removedIds)
        Q_EMIT statusSpecRemoved(id);
    return static_cast<int>(removedIds.size());
}

void StatusbarService::updateStatus(const QString &id, const QString &text)
{
    const auto sit = m_specs.constFind(id);
    if (sit == m_specs.constEnd())
        return; // 未声明忽略
    if (m_text.value(id) == text)
        return; // 未变不刷新
    m_text.insert(id, text);
    Q_EMIT statusChanged(id, text);
}

QString StatusbarService::text(const QString &id) const { return m_text.value(id); }

void StatusbarService::flash(const QString &text, int durationMs)
{
    if (text.isEmpty() || durationMs <= 0)
        return;
    Q_EMIT statusFlashed(text); // 时长交给工作台（QStatusBar 的 timeout 语义）
}

void StatusbarService::clear()
{
    QStringList removedIds;
    for (auto it = m_specs.constBegin(); it != m_specs.constEnd(); ++it)
        removedIds.append(it.key());
    m_specs.clear();
    m_text.clear();
    for (const QString &id : removedIds)
        Q_EMIT statusSpecRemoved(id);
    // 动态条目显示态同步复位（声明表已清）；句柄仍可再 show。
    for (auto *item : m_dynamicItems)
        item->m_visible = false;
}

StatusBarItem *StatusbarService::createStatusBarItem(workbench::StatusSide alignment, int priority)
{
    // id 自动生成（"dynamic.N"）：调用方不挑 id，避免动态条目撞声明键。
    const auto item = new StatusBarItem(QStringLiteral("dynamic.%1").arg(++m_dynamicCounter), this);
    item->alignment = alignment;
    item->priority = priority;
    m_dynamicItems.append(item);
    return item;
}

void StatusbarService::unregisterSpec(const QString &id)
{
    if (!m_specs.contains(id))
        return;
    m_specs.remove(id);
    m_text.remove(id);
    Q_EMIT statusSpecRemoved(id);
}

// ---- StatusBarItem 行为（vscode.StatusBarItem 对位，语义见头注释）----

void StatusBarItem::show()
{
    if (m_disposed || m_visible || !m_service)
        return;
    workbench::StatusbarEntry spec;
    spec.id = id;
    spec.text = text;
    spec.tooltip = tooltip;
    spec.side = alignment;
    spec.priority = priority;
    if (!command.isEmpty())
        spec.commandId = command;
    m_service->registerSpec(spec); // 声明 + statusSpecDeclared + 初始文案入表
    m_visible = true;
}

void StatusBarItem::hide()
{
    if (m_disposed || !m_visible || !m_service)
        return;
    m_service->unregisterSpec(id);
    m_visible = false;
}

void StatusBarItem::dispose()
{
    if (m_disposed)
        return; // 幂等
    if (m_visible)
        hide();
    m_disposed = true;
    deleteLater(); // service 不再留句柄；QObject 父（service）保证析构顺序
}

void StatusBarItem::setText(const QString &t)
{
    text = t;
    if (m_visible && m_service)
        m_service->updateStatus(id, text);
}

void StatusBarItem::setTooltip(const QString &tip)
{
    tooltip = tip; // 声明期字段：show 后变更需 hide/show 生效（headless 无渲染面）
}

void StatusBarItem::setCommand(const QString &cmd)
{
    command = cmd; // 同上
}

} // namespace nextpilot::plotscope::statusbar
