#include "parts/notifications/notificationsStatus.h"

#include "workbench/browser/parts/statusbar/statusbarPart.h"
#include "workbench/common/notifications.h"
#include "workbench/services/notification/common/notificationService.h"
#include "workbench/services/statusbar/browser/statusbar.h"
#include "workbench/common/contributions.h" // WorkbenchPhase 归位基准 contributions.ts
#include "platform/instantiation/common/instantiation.h"

#include <climits>

#include <memory>

namespace nextpilot::plotscope::workbench {

// NotificationService 实现在 notification 命名空间（workbench 下无同名子命名空间）。
using ConcreteNotificationService = ::nextpilot::plotscope::notification::NotificationService;

namespace {

const QLatin1String kNotificationsName("Notifications");

// 基准命令 id（vs/workbench/browser/parts/notifications/notificationsCommands.ts:28-30）：
// bell 未开时 SHOW、已开时 HIDE；宿主按通知中心可见性切换（见 Workbench 的 shell action）。
const QLatin1String kCmdShow("notifications.showList");
const QLatin1String kCmdHide("notifications.hideList");

// 对位 vs/workbench/browser/parts/notifications/notificationsStatus.ts:88：
// `text: '$(bell-dot)' : '$(bell)'`——图标按基准内嵌在 text 的 codicon 语法里（不再有自创 icon
// 字段）。渲染层把 `$(id)` 解析成 :/icons/<id>.svg（Qt 无 codicon 字体的平台特例）。
// 初始为通知中心未开：command=showList、showBeak=false（基准同上文件:90,92）；可见性变化由
// 宿主经 StatusbarService::updateEntryProperties 刷新这两个字段。未读数如基准放进 tooltip。
workbench::IStatusbarEntry makeBellEntry(const QString &codiconId, const QString &tooltip)
{
    workbench::IStatusbarEntry e;
    e.name = kNotificationsName;
    e.text = QStringLiteral("$(%1)").arg(codiconId);
    e.ariaLabel = kNotificationsName;
    e.tooltip = tooltip;
    e.command = kCmdShow;
    e.showBeak = false;
    return e;
}

} // namespace

NotificationsStatus::NotificationsStatus(const instantiation::ServicesAccessor &accessor)
    : m_statusbar(accessor.get(Extensions::StatusbarSpecs)),
      m_notificationService(accessor.get(Extensions::NotificationService))
{
    if (!m_statusbar || !m_notificationService)
        return;

    // 对位基准 addEntry(statusProperties, 'status.notifications', alignment, priority)：
    // RIGHT，priority = Number.NEGATIVE_INFINITY → 本仓 INT_MIN（最右）。
    m_item = m_statusbar->addEntry(makeBellEntry(QStringLiteral("bell"), kNotificationsName),
                                   QStringLiteral("status.notifications"), StatusbarAlignment::RIGHT, INT_MIN);

    // 通知变更订阅（对位基准 registerListeners）。具体实现持有 NotificationsModel。
    if (auto *concrete = dynamic_cast<ConcreteNotificationService *>(m_notificationService))
    {
        auto &model = concrete->model();
        m_notificationSub = model.onDidChangeNotification([this](const NotificationChangeEvent &) { refresh(); });
        m_filterSub = model.onDidChangeFilter([this]() { refresh(); });
    }
    refresh();
}

NotificationsStatus::~NotificationsStatus() { dispose(); }

void NotificationsStatus::refresh()
{
    if (!m_item)
        return;

    int unread = 0;
    int inProgress = 0;
    if (auto *concrete = dynamic_cast<ConcreteNotificationService *>(m_notificationService))
    {
        for (NotificationViewItem *n : concrete->model().notifications())
        {
            if (n && n->progress().active())
                ++inProgress;
            if (n && n->visible())
                ++unread;
        }
    }

    // 基准：有未读或进度中 → bell-dot（高亮），否则 bell。
    const QString codiconId = (unread > 0 || inProgress > 0) ? QStringLiteral("bell-dot") : QStringLiteral("bell");
    QString tooltip = kNotificationsName;
    if (unread > 0)
        tooltip += QStringLiteral(" (%1)").arg(unread);
    // 保留宿主随通知中心可见性刷新的 command/showBeak（见 Workbench shell action），只更新
    // codicon text/tooltip——对位基准 update() 只按未读/进度重算这两项。从 service 的
    // resolvedEntry 读回（宿主 updateEntryProperties 改的是 spec 表，不是 item.content）。
    workbench::IStatusbarEntry entry = makeBellEntry(codiconId, tooltip);
    const workbench::IStatusbarEntry current = m_statusbar->resolvedEntry(QStringLiteral("status.notifications"));
    entry.command = current.command;
    entry.showBeak = current.showBeak;
    m_item->update(entry);
}

void NotificationsStatus::dispose()
{
    // 撤销动作在 dispose() 里，unique_ptr 析构只 delete 不退订；通知模型（service 持有）
    // 比本 contribution 长寿，误留捕获裸 this 的 listener 会 UAF。
    if (m_notificationSub)
        m_notificationSub->dispose();
    if (m_filterSub)
        m_filterSub->dispose();
    m_filterSub.reset();
    m_notificationSub.reset();
    if (m_item)
    {
        m_item->dispose();
        m_item = nullptr;
    }
}

namespace {
struct NotificationsStatusRegistration
{
    NotificationsStatusRegistration() noexcept
    {
        registerWorkbenchContribution2(
            QStringLiteral("workbench.contrib.notificationsStatus"),
            [](const instantiation::ServicesAccessor &a) { return std::make_unique<NotificationsStatus>(a).release(); },
            WorkbenchPhase::AfterRestored);
    }
};
[[maybe_unused]] const NotificationsStatusRegistration g_notificationsStatusRegistration;
} // namespace

} // namespace nextpilot::plotscope::workbench
