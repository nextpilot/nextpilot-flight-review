#pragma once

#include "INotificationService.h"

#include <QObject>

namespace nextpilot::plotscope::notification {

// 默认通知服务：只发布 didNotify 信号（对位官方 onDidAddNotification），不保留历史。
// 实例归组合根，非全局单例；UI/测试订阅信号消费通知。
class NotificationService final : public QObject, public INotificationService
{
    Q_OBJECT
public:
    explicit NotificationService(QObject *parent = nullptr);

    void notify(Severity severity, const QString &message, const QString &source = QString()) override;

Q_SIGNALS:
    void didNotify(const Notification &notification);
};

} // namespace nextpilot::plotscope::notification
