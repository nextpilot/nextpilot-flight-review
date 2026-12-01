#include "notification/NotificationService.h"

#include <QDateTime>

namespace nextpilot::plotscope::notification {

NotificationService::NotificationService(int capacity, QObject *parent)
    : QObject(parent), m_capacity(capacity > 0 ? capacity : 1)
{
}

void NotificationService::notify(Severity severity, const QString &message, const QString &source)
{
    Notification item;
    item.severity = severity;
    item.message = message;
    item.source = source;
    item.timestampMs = QDateTime::currentMSecsSinceEpoch();

    m_history.append(item);
    while (m_history.size() > m_capacity)
        m_history.removeFirst();
    Q_EMIT didNotify(item);
}

QList<Notification> NotificationService::history() const { return m_history; }

void NotificationService::clearHistory() { m_history.clear(); }

} // namespace nextpilot::plotscope::notification
