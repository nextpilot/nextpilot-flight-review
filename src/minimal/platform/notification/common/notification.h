#pragma once

// VSCode `INotificationService`（platform/notification/common/notification.ts）的 C++ 对位。
//
// 基准 1.148.0 notification.ts 的类型逐项对位：
//   Severity（= BaseSeverity）/ NotificationPriority / NotificationsFilter
//   INotificationSource / INotificationProperties / INotification / INotificationActions
//   INotificationProgress / INotificationHandle / IStatusHandle
//   IPromptChoice / IPromptChoiceWithMenu / IPromptOptions / IStatusMessageOptions
//   INotificationProperties（neverShowAgain）/ NeverShowAgainScope / INeverShowAgainOptions
//   INotificationSourceFilter / INotificationService
//   NoOpNotification / NoOpProgress / NoOpStatusHandle
//
// C++ 承载差异（合法例外）：
//   - NotificationMessage(string|Error|NotificationText) → QString（富文本降级纯文本）。
//   - Event<T> → 回调 + IDisposable 撤销句柄（本仓统一事件承载；headless 不依赖 QObject）。
//   - IAction[] → INotificationChoice（label/run/isSecondary/keepOpen），对位 IPromptChoice。
//   - NotificationTelemetry / LegacyExtensionLinkParsing / NotificationText → 本仓无遥测/富文本宿主，不引入。
//   - 进度/历史/中心的 UI 呈现属 workbench 层（NotificationsModel / NotificationsCenter），不在 platform。
//   - 默认实现 NotificationService 在 workbench/services/notification（基准分两文件）。

#include "platform/instantiation/common/instantiation.h"
#include "base/common/lifecycle.h" // IDisposable（状态/事件撤销句柄）
#include "base/common/severity.h"

#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>
#include <optional>
#include <utility>

namespace nextpilot::plotscope::notification {

using nextpilot::plotscope::foundation::Severity;

// 对位基准 notification.ts:20 NotificationPriority。
enum class NotificationPriority
{
    Default = 0, // 默认：除非免打扰，否则可见
    Optional,    // 可选：可能只在通知中心可见
    Silent,      // 静默：只在通知中心可见
    Urgent,      // 紧急：免打扰下也可见
};

// 对位基准 notification.ts:366 NotificationsFilter。
enum class NotificationsFilter
{
    Off = 0, // 无过滤
    Error,   // 仅错误通知可见（其余静默）
};

// 对位基准 notification.ts:76 NeverShowAgainScope。
// 决定 "Don't Show Again" 的选择持久化到哪个 StorageScope。
enum class NeverShowAgainScope
{
    Workspace = 0, // 当前工作区（WORKSPACE）
    Profile,       // 同一 profile 的所有工作区（PROFILE）
    Application,   // 跨所有 profile（APPLICATION，基准默认）
};

// 对位基准 notification.ts:96 INeverShowAgainOptions。
struct INeverShowAgainOptions
{
    QString id;               // 持久化 key（必填）
    bool isSecondary = false; // true → 放入 secondary 动作
    NeverShowAgainScope scope = NeverShowAgainScope::Application;
};

// 对位基准 notification.ts:117 INotificationSource。
struct INotificationSource
{
    QString id;
    QString label;
};

// 对位基准 notification.ts:186 INotificationActions 的行为项（对位 IPromptChoice）。
// 基准 primary/secondary 为 IAction[]；C++ 用轻量 choice（label + run + 标志）。
struct INotificationChoice
{
    QString label;
    std::function<void()> run;
    bool isSecondary = false;
    bool keepOpen = false; // 对位 IPromptChoice.keepOpen：点击后是否保持通知打开

    // 对位 IPromptChoiceWithMenu：子菜单项（C++ 承载为扁平列表，UI 层渲染为下拉）。
    QList<INotificationChoice> menu;
};

// 对位基准 notification.ts:186 INotificationActions。
struct INotificationActions
{
    QList<INotificationChoice> primary;
    QList<INotificationChoice> secondary;
};

// 对位基准 notification.ts:140 INotification（extends INotificationProperties）。
struct INotification
{
    QString id; // 对位 INotification.id（去重标识，可选）
    Severity severity = Severity::Info;
    QString message;
    QString source;         // 产生方标识（可选，对位 source label）
    QString sourceId;       // 对位 source.id（filter 归属）
    qint64 timestampMs = 0; // C++ 承载附加：毫秒 epoch（0 = 未填）
    bool sticky = false;    // sticky 通知不自动移除
    NotificationPriority priority = NotificationPriority::Default;
    INotificationActions actions;
    // 对位基准 INotificationProperties.neverShowAgain：非空时通知服务加 "Don't Show Again"
    // 动作并持久化选择（见 notificationService.notify）。
    std::optional<INeverShowAgainOptions> neverShowAgain;
};

// 对位基准 notification.ts:222 INotificationProgress。
struct INotificationProgress
{
    virtual ~INotificationProgress() = default;
    virtual void infinite() {}
    virtual void total(int) {}
    virtual void worked(int) {}
    virtual void done() {}
};

// 对位基准 notification.ts:245 INotificationHandle。
// C++ 承载：Event<void> → 回调 + IDisposable；Event<boolean> → 回调(bool) + IDisposable。
class INotificationHandle
{
public:
    virtual ~INotificationHandle() = default;
    virtual INotificationProgress &progress() = 0;
    virtual void updateSeverity(Severity) {}
    virtual void updateMessage(const QString &) {}
    virtual void updateActions(const INotificationActions &) {}
    virtual void close() {}

    virtual bool visible() const { return false; }
    virtual std::unique_ptr<base::IDisposable> onDidClose(std::function<void()>) { return nullptr; }
    virtual std::unique_ptr<base::IDisposable> onDidChangeVisibility(std::function<void(bool)>) { return nullptr; }
};

// 对位基准 notification.ts:290 IStatusHandle（仅 close():void）。
class IStatusHandle
{
public:
    virtual ~IStatusHandle() = default;
    virtual void close() = 0;
};

// 对位基准 notification.ts:388 INotificationService 的 prompt/status 便捷选项。
struct IPromptOptions
{
    std::function<void()> onCancel; // 未选任何 choice 而关闭时回调（对位基准 IPromptOptions.onCancel）
    // 对位基准 IPromptOptions extends INotificationProperties.neverShowAgain。
    std::optional<INeverShowAgainOptions> neverShowAgain;
};

struct IStatusMessageOptions
{
    int showAfter = 0; // ms，0 = 立即
    int hideAfter = 0; // ms，0 = 不自动隐藏
};

// 对位基准 notification.ts:378 INotificationSourceFilter。
struct INotificationSourceFilter
{
    INotificationSource source;
    NotificationsFilter filter = NotificationsFilter::Off;
};

// 对位基准 notification.ts:473 NoOpNotification / 487 NoOpProgress。
class NoOpProgress final : public INotificationProgress
{
public:
    void infinite() override {}
    void total(int) override {}
    void worked(int) override {}
    void done() override {}
};

class NoOpNotification final : public INotificationHandle
{
public:
    INotificationProgress &progress() override { return m_progress; }
    void updateSeverity(Severity) override {}
    void updateMessage(const QString &) override {}
    void updateActions(const INotificationActions &) override {}
    void close() override {}

private:
    NoOpProgress m_progress;
};

// 对位基准 NoOpNotification 在 status 场景的空实现：close 无副作用。
class NoOpStatusHandle final : public IStatusHandle
{
public:
    void close() override {}
};

// 对位基准 notification.ts:388 INotificationService。
class INotificationService
{
public:
    virtual ~INotificationService() = default;

    // 对位基准 setFilter/getFilter/getFilters/removeFilter/onDidChangeFilter。
    virtual void setFilter(NotificationsFilter filter) = 0;
    virtual void setFilter(const INotificationSourceFilter &filter) = 0;
    virtual NotificationsFilter getFilter(const INotificationSource *source = nullptr) const = 0;
    virtual QList<INotificationSourceFilter> getFilters() const = 0;
    virtual void removeFilter(const QString &sourceId) = 0;
    virtual std::unique_ptr<base::IDisposable> onDidChangeFilter(std::function<void()> listener) = 0;

    // 对位基准 notify(notification): INotificationHandle。
    virtual std::unique_ptr<INotificationHandle> notify(const INotification &notification) = 0;

    // 便捷方法（对位基准 info/warn/error(message)，source 为本仓承载附加）。
    void info(const QString &message, const QString &source = QString())
    {
        INotification n;
        n.severity = Severity::Info;
        n.message = message;
        n.source = source;
        notify(n);
    }
    void warn(const QString &message, const QString &source = QString())
    {
        INotification n;
        n.severity = Severity::Warning;
        n.message = message;
        n.source = source;
        notify(n);
    }
    void error(const QString &message, const QString &source = QString())
    {
        INotification n;
        n.severity = Severity::Error;
        n.message = message;
        n.source = source;
        notify(n);
    }

    // 对位基准 prompt(severity, message, choices, options?): INotificationHandle。
    using PromptChoice = INotificationChoice;
    virtual std::unique_ptr<INotificationHandle> prompt(Severity severity, const QString &message,
                                                        const QList<PromptChoice> &choices,
                                                        const IPromptOptions &options = {}) = 0;

    // 对位基准 status(message, options?): IStatusHandle。
    virtual std::unique_ptr<IStatusHandle> status(const QString &message,
                                                  const IStatusMessageOptions &options = {}) = 0;
};

} // namespace nextpilot::plotscope::notification

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<notification::INotificationService>
{
    static QString value() { return QStringLiteral("notificationService"); }
};
} // namespace nextpilot::plotscope::instantiation

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<
    ::nextpilot::plotscope::notification::INotificationService>
    NotificationService{"notificationService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
