#pragma once

// VSCode `INotificationService`（platform/notification/common）的最小对位。
//
// 四个严重级别的通知推送；实现保留最近 N 条有界历史并发信号，UI 层订阅渲染。
// 载荷是纯数据（无 QWidget / 无 QString 之外的 UI 类型），platform 层 headless 可测。
//
// 不负责：显示时长、进度条、操作按钮的 UI 呈现——那是 workbench 层的职责。

#include "ServiceIdentifier.h"

#include <QDateTime>
#include <QList>
#include <QString>

namespace nextpilot::plotscope::notification {

enum class Severity
{
    Info,
    Warning,
    Error,
    Status
};

struct Notification
{
    Severity severity = Severity::Info;
    QString message;
    QString source;         // 产生方标识（可选）
    qint64 timestampMs = 0; // 毫秒 epoch（0 = 未填）
};

class INotificationService
{
public:
    virtual ~INotificationService() = default;

    virtual void notify(Severity severity, const QString &message, const QString &source = QString()) = 0;
    void notifyInfo(const QString &message, const QString &source = QString())
    {
        notify(Severity::Info, message, source);
    }
    void notifyWarn(const QString &message, const QString &source = QString())
    {
        notify(Severity::Warning, message, source);
    }
    void notifyError(const QString &message, const QString &source = QString())
    {
        notify(Severity::Error, message, source);
    }
    void notifyStatus(const QString &message, const QString &source = QString())
    {
        notify(Severity::Status, message, source);
    }

    virtual QList<Notification> history() const = 0;
    virtual void clearHistory() = 0;
};

} // namespace nextpilot::plotscope::notification

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<notification::INotificationService>
{
    static QString value() { return QStringLiteral("vscode.notification"); }
};
} // namespace nextpilot::plotscope::instantiation
