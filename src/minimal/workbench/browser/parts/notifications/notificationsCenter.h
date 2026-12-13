#pragma once

// VSCode `workbench/browser/parts/notifications/notificationsCenter.ts` 的 C++ 对位。
// NotificationsCenter：通知中心的浮层 UI（toast + 中心列表 + 展开折叠 + 进度 + 行为按钮 +
// 清空 + 显示/隐藏）。基准是 absolute 定位浮层，Qt 用 QWidget 浮层挂在主窗口右上角。
//
// 数据源是 workbench::NotificationsModel：订阅 onDidChangeNotification 增删/刷新卡片；
// 每条卡片的 severity/message/actions/progress 从 NotificationViewItem 读。
// C++ 承载差异：Event<T> → 回调+IDisposable；toast 与中心列表合并为一个可切换浮层
// （基准分 Toast + Center 两套呈现，本仓单浮层承载两者，功能一致）。

#include "workbench/common/notifications.h"

#include <QFrame>
#include <QList>
#include <QWidget>

#include <functional>
#include <memory>

class QVBoxLayout;
class QLabel;
class QPushButton;

namespace nextpilot::plotscope::notification {
class NotificationService;
}

namespace nextpilot::plotscope::workbench {

class NotificationCard;

class NotificationsCenter : public QWidget
{
    Q_OBJECT
public:
    // notifyService 可空（headless/无服务时按钮降级为只读展示，不造假状态）。
    // openSettings 为「通知设置」入口回调（对位基准 ConfigureDoNotDisturbAction 打开设置）。
    explicit NotificationsCenter(NotificationsModel *model, QWidget *parent = nullptr,
                                 notification::NotificationService *notifyService = nullptr,
                                 std::function<void()> openSettings = {});
    ~NotificationsCenter() override;

    // 对位基准 NotificationsCenter.show() / hide() / toggleVisibility()。
    void show();
    void hide();
    bool toggleVisibility();
    bool isShown() const;

    // 对位基准 clearAllNotifications()：清空全部通知。
    void clearAllNotifications();

public Q_SLOTS:
    void onNotificationChanged(const NotificationChangeEvent &event);

private:
    void rebuild();
    void addCard(NotificationViewItem *item);
    NotificationCard *findCard(NotificationViewItem *item) const;
    void refreshToolbar(); // 免打扰按钮文案随 filter 变化（对位基准 onDidChangeFilter）

    NotificationsModel *m_model = nullptr;
    notification::NotificationService *m_notifyService = nullptr;
    std::function<void()> m_openSettings;
    QVBoxLayout *m_layout = nullptr;
    QPushButton *m_doNotDisturbBtn = nullptr;
    QList<NotificationCard *> m_cards;
    std::unique_ptr<base::IDisposable> m_changeSub;
    std::unique_ptr<base::IDisposable> m_filterSub;
    bool m_shown = false;
};

// 单条通知卡片（对位基准 NotificationsCenter 内的 NotificationViewItem 渲染）。
class NotificationCard : public QFrame
{
    Q_OBJECT
public:
    NotificationCard(NotificationViewItem *item, QWidget *parent = nullptr);
    ~NotificationCard() override;

    NotificationViewItem *item() const { return m_item; }
    void refresh();

private:
    void onExpandToggled();
    void onClose();

    NotificationViewItem *m_item = nullptr; // 借用，生命周期归 model
    QLabel *m_icon = nullptr;
    QLabel *m_message = nullptr;
    QWidget *m_details = nullptr; // 展开区（actions + 进度）
    QVBoxLayout *m_detailsLayout = nullptr;
    std::unique_ptr<base::IDisposable> m_progressSub;
};

} // namespace nextpilot::plotscope::workbench
