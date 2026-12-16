#pragma once

// VSCode `workbench/common/notifications.ts` 的 C++ 对位：NotificationsModel + NotificationViewItem。
//
// 基准职责（本文件全部落地）：
//   NotificationsModel  —— 通知历史列表 + 变更事件(ADD/CHANGE/EXPAND_COLLAPSE/REMOVE)
//                          + status 消息 + filter 状态(global + per-source)。
//   NotificationViewItem—— 单条通知：severity/message/source/actions + progress + 展开/可见
//                          + update*/close + 内容变更事件。
//   NotificationHandle  —— INotificationHandle 的真实实现（委托 ViewItem）。
//
// C++ 承载差异：Event<T> → 回调 + IDisposable；Promise/IAction → 同步值/IPromptChoice；
// NotificationMessage → QString。UI 呈现（toast / 中心列表）在 browser/parts/notifications。

#include "platform/notification/common/notification.h"
#include "base/common/lifecycle.h"

#include <QList>
#include <QString>

#include <functional>
#include <memory>
#include <utility>

namespace nextpilot::plotscope::workbench {

// 对位基准 NotificationChangeType（const enum）。
enum class NotificationChangeType
{
    Add,
    Change,
    ExpandCollapse,
    Remove,
};

// 对位基准 NotificationViewItemContentChangeKind。
enum class NotificationViewItemContentChangeKind
{
    Severity,
    Message,
    Actions,
    Progress,
};

struct NotificationChangeEvent
{
    int index = 0;
    NotificationChangeType kind = NotificationChangeType::Add;
    NotificationViewItemContentChangeKind detail = NotificationViewItemContentChangeKind::Message;
    class NotificationViewItem *item = nullptr;
    bool activeProgressChanged = false;
};

// 对位基准 NotificationViewItemProgress：真实进度状态（可 worked/total/infinite/done）。
class NotificationViewItemProgress final : public notification::INotificationProgress
{
public:
    void infinite() override;
    void total(int value) override;
    void worked(int value) override;
    void done() override;

    bool active() const { return m_active; }
    bool infiniteMode() const { return m_infinite; }
    int totalValue() const { return m_total; }
    int workedValue() const { return m_worked; }

    using ProgressListener = std::function<void()>;
    std::unique_ptr<base::IDisposable> onChange(ProgressListener listener);

private:
    void fire();
    bool m_active = false;
    bool m_infinite = false;
    int m_total = 0;
    int m_worked = 0;
    int m_token = 1;
    QList<std::pair<int, ProgressListener>> m_listeners;
};

// 对位基准 NotificationViewItem（workbench/common/notifications.ts:465）。
class NotificationViewItem
{
public:
    explicit NotificationViewItem(const notification::INotification &notification);

    const QString &id() const { return m_data.id; }
    notification::Severity severity() const { return m_data.severity; }
    const QString &message() const { return m_data.message; }
    const QString &source() const { return m_data.source; }
    bool sticky() const { return m_data.sticky; }
    notification::NotificationPriority priority() const { return m_data.priority; }
    const notification::INotificationActions &actions() const { return m_data.actions; }
    notification::INotification &data() { return m_data; }

    bool expanded() const { return m_expanded; }
    bool visible() const { return m_visible; }
    bool hasProgress() const { return m_hasProgress; }
    void expand();
    void collapse();
    void toggle();
    void updateVisibility(bool visible);

    // 对位基准 updateSeverity/updateMessage/updateActions。
    void updateSeverity(notification::Severity severity);
    void updateMessage(const QString &message);
    void updateActions(const notification::INotificationActions &actions);

    NotificationViewItemProgress &progress() { return m_progress; }

    // 事件（回调 + 撤销句柄）。
    using Listener = std::function<void()>;
    std::unique_ptr<base::IDisposable> onDidChangeExpansion(Listener l);
    std::unique_ptr<base::IDisposable> onDidChangeVisibility(std::function<void(bool)> l);
    std::unique_ptr<base::IDisposable> onDidChangeContent(std::function<void(NotificationViewItemContentChangeKind)> l);
    std::unique_ptr<base::IDisposable> onDidClose(Listener l);

    // 对位基准 close：触发 onDidClose（实际移除由 model 完成）。
    void close();
    bool closed() const { return m_closed; }

private:
    notification::INotification m_data;
    bool m_expanded = false;
    bool m_visible = true;
    bool m_hasProgress = false;
    bool m_closed = false;
    NotificationViewItemProgress m_progress;
    int m_token = 1;
    QList<std::pair<int, Listener>> m_expansionListeners;
    QList<std::pair<int, std::function<void(bool)>>> m_visibilityListeners;
    QList<std::pair<int, std::function<void(NotificationViewItemContentChangeKind)>>> m_contentListeners;
    QList<std::pair<int, Listener>> m_closeListeners;
};

// 对位基准 NotificationHandle：INotificationHandle 的真实实现，委托 ViewItem。
class NotificationHandle final : public notification::INotificationHandle
{
public:
    explicit NotificationHandle(NotificationViewItem *item);

    notification::INotificationProgress &progress() override;
    void updateSeverity(notification::Severity severity) override;
    void updateMessage(const QString &message) override;
    void updateActions(const notification::INotificationActions &actions) override;
    void close() override;
    bool visible() const override;
    std::unique_ptr<base::IDisposable> onDidClose(std::function<void()> listener) override;
    std::unique_ptr<base::IDisposable> onDidChangeVisibility(std::function<void(bool)> listener) override;

private:
    NotificationViewItem *m_item = nullptr; // 借用，生命周期归 model
};

// 对位基准 IStatusMessageViewItem。
struct StatusMessageViewItem
{
    QString message;
    notification::IStatusMessageOptions options;
};

// 对位基准 IStatusHandle：close() 清除当前 status 消息。C++ 用闭包承载 close。
class StatusMessageHandle final : public notification::IStatusHandle
{
public:
    explicit StatusMessageHandle(std::function<void()> onClose) : m_onClose(std::move(onClose)) {}
    void close() override
    {
        if (m_onClose)
        {
            auto fn = std::move(m_onClose);
            m_onClose = nullptr;
            fn();
        }
    }

private:
    std::function<void()> m_onClose;
};

// 对位基准 INotificationsModel。
class NotificationsModel
{
public:
    using ChangeListener = std::function<void(const NotificationChangeEvent &)>;
    using FilterListener = std::function<void()>;

    // 对位基准 onDidChangeNotification / onDidChangeFilter / onDidChangeStatusMessage。
    std::unique_ptr<base::IDisposable> onDidChangeNotification(ChangeListener listener);
    std::unique_ptr<base::IDisposable> onDidChangeFilter(FilterListener listener);
    std::unique_ptr<base::IDisposable> onDidChangeStatusMessage(std::function<void()> listener);

    const QList<NotificationViewItem *> &notifications() const { return m_notifications; }
    const StatusMessageViewItem *statusMessage() const { return m_statusMessage ? &*m_statusMessage : nullptr; }

    // 对位基准 addNotification(notification): INotificationHandle。
    std::unique_ptr<notification::INotificationHandle> addNotification(const notification::INotification &notification);

    // 对位基准 showStatusMessage(message, options): IStatusHandle。
    std::unique_ptr<notification::IStatusHandle>
    showStatusMessage(const QString &message, const notification::IStatusMessageOptions &options = {});

    // 对位基准 setFilter / removeFilter（global + per-source）。
    void setFilter(notification::NotificationsFilter global);
    void setFilter(const notification::INotificationSourceFilter &sourceFilter);
    void removeFilter(const QString &sourceId);
    notification::NotificationsFilter globalFilter() const { return m_globalFilter; }
    notification::NotificationsFilter filterFor(const QString &sourceId) const;
    QList<notification::INotificationSourceFilter> sourceFilters() const { return m_sourceFilters; }

    ~NotificationsModel();

private:
    void removeNotification(NotificationViewItem *item);
    void fireChange(const NotificationChangeEvent &event);

    QList<NotificationViewItem *> m_notifications;
    std::unique_ptr<StatusMessageViewItem> m_statusMessage;
    notification::NotificationsFilter m_globalFilter = notification::NotificationsFilter::Off;
    QList<notification::INotificationSourceFilter> m_sourceFilters;
    QList<std::pair<int, ChangeListener>> m_changeListeners;
    QList<std::pair<int, FilterListener>> m_filterListeners;
    QList<std::pair<int, std::function<void()>>> m_statusListeners;
    int m_token = 1;
};

} // namespace nextpilot::plotscope::workbench
