#pragma once

#include "INotificationService.h"

#include <QObject>

namespace nextpilot::plotscope::notification {

// 默认通知服务：有界环形历史（默认 100 条）+ didNotify 信号。
// 实例归组合根，非全局单例；history() 返回拷值，调用方改动不影响内部状态。
class NotificationService final : public QObject, public INotificationService
{
    Q_OBJECT
public:
    explicit NotificationService(int capacity = 100, QObject *parent = nullptr);

    void notify(Severity severity, const QString &message, const QString &source = QString()) override;
    QList<Notification> history() const override;
    void clearHistory() override;

    int capacity() const { return m_capacity; }

Q_SIGNALS:
    void didNotify(const Notification &notification);

private:
    int m_capacity;
    QList<Notification> m_history;
};

} // namespace nextpilot::plotscope::notification
