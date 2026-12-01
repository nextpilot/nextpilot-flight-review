#include "notification/NotificationService.h"

#include <QDateTime>

namespace nextpilot::plotscope::notification {

NotificationService::NotificationService(QObject *parent) : QObject(parent) {}

void NotificationService::notify(Severity severity, const QString &message, const QString &source)
{
    Notification item;
    item.severity = severity;
    item.message = message;
    item.source = source;
    item.timestampMs = QDateTime::currentMSecsSinceEpoch();
    Q_EMIT didNotify(item);
}

} // namespace nextpilot::plotscope::notification
