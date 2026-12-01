#pragma once

// VSCode `INotificationService`（platform/notification/common/notification.ts）的最小对位。
//
// 官方 Severity 只有 Info/Warning/Error，status 是独立方法而非一个等级；本接口对齐该口径。
// 实现通过 didNotify 信号推送（对位官方 onDidAddNotification 事件），UI 层订阅渲染。
// 载荷是纯数据（无 QWidget），platform 层 headless 可测。不负责显示时长/进度条/按钮的 UI
// 呈现，也不在 platform 层保留通知历史——那属 workbench 层职责（官方 NotificationsModel）。

#include "ServiceIdentifier.h"

#include <QDateTime>
#include <QString>

namespace nextpilot::plotscope::notification {

enum class Severity
{
    Info,
    Warning,
    Error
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
    void info(const QString &message, const QString &source = QString()) { notify(Severity::Info, message, source); }
    void warn(const QString &message, const QString &source = QString()) { notify(Severity::Warning, message, source); }
    void error(const QString &message, const QString &source = QString()) { notify(Severity::Error, message, source); }

    // 状态栏消息：官方独立方法，不走 Severity 等级；本实现以 Info 级别 + source="status"
    // 经 didNotify 信号推送，不保留历史。
    void status(const QString &message, const QString &source = QStringLiteral("status"))
    {
        notify(Severity::Info, message, source);
    }
};

} // namespace nextpilot::plotscope::notification

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<notification::INotificationService>
{
    static QString value() { return QStringLiteral("vscode.notification"); }
};
} // namespace nextpilot::plotscope::instantiation
