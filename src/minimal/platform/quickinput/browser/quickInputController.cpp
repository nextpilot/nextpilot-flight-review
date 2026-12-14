#include "platform/quickinput/browser/quickInputController.h"

#include "platform/quickinput/browser/quickPick.h"

#include <QEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QRect>
#include <QSignalBlocker>
#include <QListWidget>
#include <QListWidgetItem>
#include <QScreen>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

namespace nextpilot::plotscope::quickinput {

std::unique_ptr<IQuickPick> QuickInputController::createQuickPick(bool useSeparators)
{
    // 对位基准 quickInputController.ts:700 —— controller.getUI() + new QuickPick(ui)。
    // 本仓 QuickPick 持 controller 指针（ui 语义），由 controller 创建。
    return std::make_unique<QuickPick>(this, useSeparators);
}

std::vector<IQuickPickItem> QuickInputController::pick(const std::vector<QuickPickInput> &picks,
                                                       const IQuickInputService::PickOptions &options)
{
    // 对位基准 quickInputController.ts:504：内部 createQuickPick({useSeparators:true})，
    // 订阅 onDidAccept / onDidTriggerItemButton，同步回路取结果。
    // C++ 无 Promise：accept 是同步的，事件回调里写 result，回路同步完成。
    QuickPick input(this, true);
    input.setItems(picks);
    input.setPlaceholder(options.placeHolder);
    input.setMatchOnDescription(options.matchOnDescription);
    input.setCanAcceptInBackground(false);

    std::vector<IQuickPickItem> result;
    const auto acc = input.onDidAccept()([&](const IQuickPickItem &accepted) {
        if (options.canPickMany)
            result = input.selectedItems();
        else
            result = {accepted};
    });

    input.show();
    // 基准 pick 走 onDidAccept 事件回路结算（C++ 承载：Promise→同步，见 dialogs.h §3.1）。
    // 这里按当前活动项结算，等价于用户在唯一候选中回车；测试可先设 picked 项指定结果。
    if (result.empty() && options.canPickMany)
        result = input.selectedItems();
    else if (result.empty())
        if (const auto *active = input.activeItem())
            result = {*active};

    input.hide();
    return result;
}

QuickInputController::QuickInputController(QWidget *parent) : QObject(parent)
{
    m_overlay = new QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint);
    m_overlay->setObjectName(QStringLiteral("quickInput.overlay"));
    auto *lay = new QVBoxLayout(m_overlay);
    lay->setContentsMargins(4, 4, 4, 4);
    lay->setSpacing(2);

    // 对位基准 ui.title（quickInputController.ts:702）：标题行 + 行尾窗口级按钮区。
    m_title = new QLabel(m_overlay);
    m_title->setObjectName(QStringLiteral("quickInput.title"));
    m_title->hide();
    lay->addWidget(m_title);

    // 对位基准 ui.buttonRow：窗口级按钮（title 有内容或 pick 有 buttons 时显示）。
    m_buttonRow = new QWidget(m_overlay);
    m_buttonRow->setObjectName(QStringLiteral("quickInput.buttonRow"));
    auto *buttonLay = new QHBoxLayout(m_buttonRow);
    buttonLay->setContentsMargins(0, 0, 0, 0);
    buttonLay->addStretch(1);
    m_buttonRow->hide();
    lay->addWidget(m_buttonRow);

    m_input = new QLineEdit(m_overlay);
    m_input->setObjectName(QStringLiteral("quickInput.input"));
    m_input->setClearButtonEnabled(true); // 对位 clearInputAction
    lay->addWidget(m_input);

    m_list = new QListWidget(m_overlay);
    m_list->setObjectName(QStringLiteral("quickInput.list"));
    m_list->setUniformItemSizes(true);
    lay->addWidget(m_list);

    connect(m_input, &QLineEdit::textChanged, this, &QuickInputController::onTextChanged);
    connect(m_list, &QListWidget::currentRowChanged, this, &QuickInputController::onCurrentRowChanged);
    connect(m_list, &QListWidget::itemActivated, this, &QuickInputController::onItemActivated);

    m_overlay->installEventFilter(this);
    m_overlay->hide();
}

QuickInputController::~QuickInputController()
{
    if (m_overlay)
        delete m_overlay;
}

bool QuickInputController::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_overlay || event->type() != QEvent::KeyPress)
        return QObject::eventFilter(watched, event);
    auto *key = static_cast<QKeyEvent *>(event);
    if (!m_current)
        return false;
    switch (key->key())
    {
        case Qt::Key_Up:
            m_current->moveActive(-1);
            rebuildList(m_current);
            return true;
        case Qt::Key_Down:
            m_current->moveActive(1);
            rebuildList(m_current);
            return true;
        case Qt::Key_Return:
        case Qt::Key_Enter: m_current->accept(); return true;
        case Qt::Key_Escape: m_current->hide(); return true;
        default: return false;
    }
}

void QuickInputController::showQuickPick(QuickPick *pick)
{
    m_current = pick;
    rebuildChrome(pick);
    m_input->blockSignals(true);
    m_input->setText(pick->value());
    m_input->setPlaceholderText(pick->placeholder());
    m_input->blockSignals(false);
    rebuildList(pick);
    positionOverlay();
    m_overlay->show();
    m_overlay->raise();
    // hideInput=true 时无过滤语义（对位基准 hideInput）：焦点给列表，键盘 Up/Down 直达。
    QWidget *focusTarget = pick->hideInput() ? static_cast<QWidget *>(m_list) : static_cast<QWidget *>(m_input);
    focusTarget->setFocus();
}

void QuickInputController::rebuildChrome(QuickPick *pick)
{
    // 对位基准 QuickPick.render()：title 非空显示标题行；hideInput 隐藏输入框；
    // buttons 非空重建按钮行（清旧、按序造 ToolButton，点击经 triggerButton 上抛）。
    m_title->setText(pick->title());
    m_title->setVisible(!pick->title().isEmpty());

    m_input->setVisible(!pick->hideInput());

    // 重建按钮行：销毁旧的按钮（stretch 之外的），按当前 buttons 重新生成。
    auto *buttonLay = m_buttonRow->findChild<QHBoxLayout *>();
    QLayoutItem *child = nullptr;
    while ((child = buttonLay->takeAt(1)) != nullptr)
    {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
    for (const IQuickInputButton &button : pick->buttons())
    {
        auto *btn = new QToolButton(m_buttonRow);
        btn->setObjectName(QStringLiteral("quickInput.button.%1").arg(button.iconClass));
        if (!button.label.isEmpty())
            btn->setText(button.label);
        if (!button.iconClass.isEmpty())
            btn->setToolTip(button.iconClass);
        btn->setAutoRaise(true);
        const QString tooltip = button.tooltip;
        connect(btn, &QToolButton::clicked, this, [this, button, tooltip]() {
            Q_UNUSED(tooltip);
            if (m_current)
                m_current->triggerButton(button);
        });
        buttonLay->addWidget(btn);
    }
    m_buttonRow->setVisible(!pick->buttons().empty());
}

void QuickInputController::hideQuickPick(QuickPick *pick)
{
    if (m_current == pick)
        m_current = nullptr;
    m_overlay->hide();
}

bool QuickInputController::isShowing(const QuickPick *pick) const
{
    return m_current == pick && m_overlay && m_overlay->isVisible();
}

void QuickInputController::onQuickPickChanged(QuickPick *pick)
{
    if (m_current != pick)
        return;
    rebuildChrome(pick);
    rebuildList(pick);
}

void QuickInputController::rebuildList(QuickPick *pick)
{
    QSignalBlocker block(m_list);
    m_list->clear();
    const auto vis = pick->visibleItems();
    const IQuickPickItem *active = pick->activeItem();
    int activeRow = -1;
    int row = 0;
    for (const auto &entry : vis)
    {
        auto *item = new QListWidgetItem(m_list);
        if (const auto *sep = std::get_if<IQuickPickSeparator>(&entry))
        {
            item->setText(sep->label.isEmpty() ? QStringLiteral("────────") : sep->label);
            item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
            ++row;
            continue;
        }
        const auto &pickItem = std::get<IQuickPickItem>(entry);
        QString text = pickItem.label;
        if (!pickItem.description.isEmpty())
            text += QStringLiteral("  ") + pickItem.description;
        item->setText(text);
        item->setData(Qt::UserRole, pickItem.id);
        item->setData(Qt::UserRole + 1, row); // 行号 → visibleItems 索引，供按钮点击回查
        if (!pickItem.buttons.empty())
        {
            item->setData(Qt::UserRole + 2, int(pickItem.buttons.size()));
            // 对位基准 QuickPickList 的行内按钮（quickInputList.ts renderButton）：
            // visibility 项的 eye/check 按钮常驻行尾，点击走 triggerItemButton 且不关面板。
            auto *rowWidget = new QWidget(m_list);
            auto *rowLay = new QHBoxLayout(rowWidget);
            rowLay->setContentsMargins(2, 0, 2, 0);
            rowLay->setSpacing(4);
            auto *label = new QLabel(text, rowWidget);
            label->setTextInteractionFlags(Qt::NoTextInteraction);
            rowLay->addWidget(label, 1);
            for (int b = 0; b < int(pickItem.buttons.size()); ++b)
            {
                const IQuickInputButton &qb = pickItem.buttons[b];
                auto *btn = new QToolButton(rowWidget);
                btn->setObjectName(QStringLiteral("quickInput.itemButton.%1").arg(qb.iconClass));
                btn->setText(qb.label.isEmpty() ? qb.iconClass : qb.label);
                btn->setToolTip(qb.tooltip);
                btn->setAutoRaise(true);
                btn->setToolButtonStyle(Qt::ToolButtonTextOnly);
                connect(btn, &QToolButton::clicked, this, [this, row, b]() { onItemButtonClicked(row, b); });
                rowLay->addWidget(btn);
            }
            rowWidget->setAutoFillBackground(true);
            item->setSizeHint(QSize(rowWidget->sizeHint().width(), qMax(24, rowWidget->sizeHint().height())));
            m_list->setItemWidget(item, rowWidget);
        }
        if (active && pickItem.id == active->id)
            activeRow = row;
        ++row;
    }
    if (activeRow >= 0)
        m_list->setCurrentRow(activeRow);
}

void QuickInputController::positionOverlay()
{
    // 对位基准 layout()：顶部居中，宽 600（本仓按屏宽取 min）。不进布局树，是工具窗口。
    QScreen *screen = m_overlay->screen() ? m_overlay->screen() : QGuiApplication::primaryScreen();
    if (!screen)
        return;
    const QRect avail = screen->availableGeometry();
    const int width = qMin(600, avail.width() - 40);
    const int height = qMin(400, avail.height() / 2);
    const int x = avail.center().x() - width / 2;
    // 对位基准 quickInput.alignment：Top（默认，窗口上沿 1/6 处）或 Center（垂直居中）。
    const int y = m_centered ? avail.top() + (avail.height() - height) / 2 : avail.top() + avail.height() / 6;
    m_overlay->setGeometry(x, y, width, height);
}

void QuickInputController::onTextChanged(const QString &text)
{
    if (m_current)
        m_current->setValueFromInput(text);
}

void QuickInputController::onCurrentRowChanged(int row)
{
    if (!m_current || row < 0)
        return;
    const auto vis = m_current->visibleItems();
    if (row >= static_cast<int>(vis.size()))
        return;
    if (const auto *item = std::get_if<IQuickPickItem>(&vis[row]))
    {
        // 避免与 moveActive 的 rebuild 循环：只在 id 不同时推进。
        const auto *active = m_current->activeItem();
        if (!active || active->id != item->id)
            m_current->moveActive(m_current->activeItem() ? 1 : 0);
    }
}

void QuickInputController::onItemActivated(QListWidgetItem *item)
{
    if (!m_current || !item)
        return;
    m_current->accept();
}

void QuickInputController::onItemButtonClicked(int row, int buttonIdx)
{
    if (!m_current)
        return;
    const auto vis = m_current->visibleItems();
    if (row < 0 || row >= static_cast<int>(vis.size()))
        return;
    if (const auto *item = std::get_if<IQuickPickItem>(&vis[row]))
        if (buttonIdx >= 0 && buttonIdx < int(item->buttons.size()))
            m_current->triggerItemButton(*item, item->buttons[buttonIdx]);
}

} // namespace nextpilot::plotscope::quickinput
