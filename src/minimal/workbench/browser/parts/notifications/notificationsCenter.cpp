#include "workbench/browser/parts/notifications/notificationsCenter.h"

#include "workbench/services/notification/common/notificationService.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

namespace nextpilot::plotscope::workbench {

// 对位基准 notificationsActions.ts ConfigureDoNotDisturbAction / ToggleDoNotDisturbAction：
// 工具栏「免打扰」切换 + 「通知设置」入口。免打扰命令 id 为
// notifications.toggleDoNotDisturbMode（notificationsCommands.ts:47，在 workbench.contribution 声明）。

// ---------------- NotificationCard ----------------

NotificationCard::NotificationCard(NotificationViewItem *item, QWidget *parent) : QFrame(parent), m_item(item)
{
    setObjectName(QStringLiteral("notificationCard"));
    setFrameShape(QFrame::StyledPanel);
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(8, 6, 8, 6);

    m_icon = new QLabel(this);
    m_icon->setFixedWidth(18);
    root->addWidget(m_icon, 0, Qt::AlignTop);

    auto *body = new QWidget(this);
    auto *bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    m_message = new QLabel(body);
    m_message->setWordWrap(true);
    bodyLayout->addWidget(m_message);

    m_details = new QWidget(body);
    m_detailsLayout = new QVBoxLayout(m_details);
    m_detailsLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->addWidget(m_details);

    root->addWidget(body, 1);

    auto *closeBtn = new QPushButton(QStringLiteral("✕"), this);
    closeBtn->setToolTip(QStringLiteral("关闭"));
    closeBtn->setFlat(true);
    closeBtn->setFixedWidth(24);
    root->addWidget(closeBtn, 0, Qt::AlignTop);

    QObject::connect(closeBtn, &QPushButton::clicked, this, &NotificationCard::onClose);

    if (m_item)
        m_progressSub = m_item->progress().onChange([this]() { refresh(); });
    refresh();
}

NotificationCard::~NotificationCard()
{
    if (m_progressSub)
        m_progressSub->dispose();
}

void NotificationCard::refresh()
{
    if (!m_item)
        return;
    using notification::Severity;
    const QString icon = m_item->severity() == Severity::Error     ? QStringLiteral("✖")
                         : m_item->severity() == Severity::Warning ? QStringLiteral("⚠")
                                                                   : QStringLiteral("ℹ");
    m_icon->setText(icon);
    m_message->setText(m_item->message());

    // 清空旧 detail 控件，避免重复订阅按钮 lambda（进度订阅是一次性的，见构造）。
    while (QLayoutItem *child = m_detailsLayout->takeAt(0))
    {
        if (child->widget())
            delete child->widget();
        delete child;
    }

    if (m_item->hasProgress())
    {
        auto *bar = new QProgressBar(m_details);
        if (m_item->progress().infiniteMode())
            bar->setRange(0, 0);
        else
        {
            bar->setRange(0, m_item->progress().totalValue());
            bar->setValue(m_item->progress().workedValue());
        }
        m_detailsLayout->addWidget(bar);
    }

    auto addChoices = [this](const QList<notification::INotificationChoice> &choices) {
        for (const auto &choice : choices)
        {
            auto *button = new QPushButton(choice.label, m_details);
            button->setFlat(true);
            m_detailsLayout->addWidget(button);
            const bool keepOpen = choice.keepOpen;
            const auto run = choice.run;
            QObject::connect(button, &QPushButton::clicked, this, [this, run, keepOpen]() {
                if (run)
                    run();
                if (!keepOpen && m_item)
                    m_item->close();
            });
        }
    };
    addChoices(m_item->actions().primary);
    addChoices(m_item->actions().secondary);

    if (!m_item->actions().primary.isEmpty() || !m_item->actions().secondary.isEmpty() || m_item->hasProgress())
    {
        auto *toggle = new QPushButton(m_item->expanded() ? QStringLiteral("收起") : QStringLiteral("详情"), m_details);
        toggle->setFlat(true);
        m_detailsLayout->addWidget(toggle);
        QObject::connect(toggle, &QPushButton::clicked, this, &NotificationCard::onExpandToggled);
    }
    m_details->setVisible(m_item->expanded());
}

void NotificationCard::onExpandToggled()
{
    if (m_item)
        m_item->toggle();
    // 展开/折叠触发 view item 的 expansion 事件；这里直接 refresh（视图态已在 item 内更新）。
    refresh();
}

void NotificationCard::onClose()
{
    if (m_item)
        m_item->close();
}

// ---------------- NotificationsCenter ----------------

NotificationsCenter::NotificationsCenter(NotificationsModel *model, QWidget *parent,
                                         notification::NotificationService *notifyService,
                                         std::function<void()> openSettings)
    : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint), m_model(model), m_notifyService(notifyService),
      m_openSettings(std::move(openSettings))
{
    setObjectName(QStringLiteral("notificationsCenter"));
    setMinimumWidth(360);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(4, 4, 4, 4);
    m_layout = new QVBoxLayout();
    m_layout->setContentsMargins(0, 0, 0, 0);
    root->addLayout(m_layout);

    // 对位基准 notificationsCenter.ts:221 Header Toolbar：清空全部 + 免打扰 + 通知设置 + 关闭。
    auto *toolbar = new QHBoxLayout();
    auto *clearBtn = new QPushButton(QStringLiteral("清空全部"), this);
    clearBtn->setFlat(true);
    toolbar->addWidget(clearBtn);
    m_doNotDisturbBtn = new QPushButton(this);
    m_doNotDisturbBtn->setFlat(true);
    m_doNotDisturbBtn->setObjectName(QStringLiteral("notificationDndButton"));
    toolbar->addWidget(m_doNotDisturbBtn);
    auto *settingsBtn = new QPushButton(QStringLiteral("通知设置"), this);
    settingsBtn->setFlat(true);
    settingsBtn->setObjectName(QStringLiteral("notificationSettingsButton"));
    toolbar->addWidget(settingsBtn);
    toolbar->addStretch();
    auto *closeBtn = new QPushButton(QStringLiteral("关闭"), this);
    closeBtn->setFlat(true);
    toolbar->addWidget(closeBtn);
    root->addLayout(toolbar);

    QObject::connect(clearBtn, &QPushButton::clicked, this, &NotificationsCenter::clearAllNotifications);
    QObject::connect(closeBtn, &QPushButton::clicked, this, &NotificationsCenter::hide);

    // 免打扰切换：对位基准 ToggleDoNotDisturbAction.run → 命令 notifications.toggleDoNotDisturbMode。
    // 直接走 service.setFilter（与命令 handler 同一语义，落库持久化），不造假状态。
    QObject::connect(m_doNotDisturbBtn, &QPushButton::clicked, this, [this]() {
        if (!m_notifyService)
            return;
        const bool dnd = m_notifyService->getFilter() == notification::NotificationsFilter::Error;
        m_notifyService->setFilter(dnd ? notification::NotificationsFilter::Off
                                       : notification::NotificationsFilter::Error);
    });
    // 通知设置入口：对位基准 ConfigureDoNotDisturbAction 打开设置页 notifications 段。
    QObject::connect(settingsBtn, &QPushButton::clicked, this, [this]() {
        if (m_openSettings)
            m_openSettings();
    });

    if (m_model)
        m_changeSub = m_model->onDidChangeNotification(
            [this](const NotificationChangeEvent &event) { onNotificationChanged(event); });
    if (m_notifyService)
        m_filterSub = m_notifyService->model().onDidChangeFilter([this]() { refreshToolbar(); });
    refreshToolbar();
    rebuild();
}

NotificationsCenter::~NotificationsCenter()
{
    if (m_changeSub)
        m_changeSub->dispose();
    if (m_filterSub)
        m_filterSub->dispose();
}

void NotificationsCenter::refreshToolbar()
{
    if (!m_doNotDisturbBtn)
        return;
    const bool dnd = m_notifyService && m_notifyService->getFilter() == notification::NotificationsFilter::Error;
    // 基准 bellSlash 图标表意"已静音"；本仓纯文本按钮用文案表达同一状态（Qt 无 codicon 字体形态差异）。
    m_doNotDisturbBtn->setText(dnd ? QStringLiteral("免打扰：开") : QStringLiteral("免打扰：关"));
    m_doNotDisturbBtn->setToolTip(dnd ? QStringLiteral("点击关闭免打扰，恢复全部通知")
                                      : QStringLiteral("点击开启免打扰，仅显示错误通知"));
}

void NotificationsCenter::onNotificationChanged(const NotificationChangeEvent &event)
{
    if (event.kind == NotificationChangeType::Add)
        addCard(event.item);
    else
        rebuild(); // CHANGE/REMOVE/EXPAND_COLLAPSE：整体重建保证顺序与状态一致
}

void NotificationsCenter::addCard(NotificationViewItem *item)
{
    if (!item || findCard(item))
        return;
    auto *card = new NotificationCard(item, this);
    m_cards.append(card);
    m_layout->addWidget(card);
}

NotificationCard *NotificationsCenter::findCard(NotificationViewItem *item) const
{
    for (auto *card : m_cards)
        if (card && card->item() == item)
            return card;
    return nullptr;
}

void NotificationsCenter::rebuild()
{
    while (m_layout->count() > 0)
    {
        QLayoutItem *child = m_layout->takeAt(0);
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
    m_cards.clear();
    if (!m_model)
        return;
    for (auto *item : m_model->notifications())
        addCard(item);
}

void NotificationsCenter::show()
{
    if (parentWidget())
    {
        // 锚定主窗口右上角（对位基准 notifications-center 浮层定位）。
        const QPoint topRight = parentWidget()->rect().topRight();
        move(topRight.x() - width() - 8, topRight.y() + 8);
    }
    QWidget::show();
    m_shown = true;
}

void NotificationsCenter::hide()
{
    QWidget::hide();
    m_shown = false;
}

bool NotificationsCenter::toggleVisibility()
{
    if (m_shown)
        hide();
    else
        show();
    return m_shown;
}

bool NotificationsCenter::isShown() const { return m_shown; }

void NotificationsCenter::clearAllNotifications()
{
    if (!m_model)
        return;
    const auto snapshot = m_model->notifications();
    for (auto *item : snapshot)
        item->close();
}

} // namespace nextpilot::plotscope::workbench
