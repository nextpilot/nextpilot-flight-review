#include "platform/quickinput/browser/quickInputController.h"

#include "platform/quickinput/browser/quickInput.h"

#include <QApplication>
#include <QColor>
#include <QEvent>
#include <QFile>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHash>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QRect>
#include <QSignalBlocker>
#include <QListWidget>
#include <QListWidgetItem>
#include <QScreen>
#include <QSvgRenderer>
#include <QToolButton>
#include <cstdio>
#include <QVBoxLayout>
#include <QWidget>

namespace nextpilot::plotscope::quickinput {

namespace {

// ---- codicon 渲染（对位基准 $() 标记：label 里的 $(id) 由 codicon 字体渲染成内联图标；
// 本仓用 :/icons/<id>.svg（@vscode/codicons 0.0.36 原始 SVG，fill currentColor）按主题
// 前景色重着色后渲染为位图，QSS 的 <img> 通道吃不到 palette，故走手工段落拼接）----

struct LabelSeg
{
    bool isIcon = false;
    QString text; // 文本段（原样）或图标 id
};

std::vector<LabelSeg> parseCodiconLabel(const QString &label)
{
    std::vector<LabelSeg> segs;
    qsizetype pos = 0;
    while (pos < label.size())
    {
        const qsizetype start = label.indexOf(QStringLiteral("$("), pos);
        if (start < 0)
        {
            if (pos < label.size())
                segs.push_back({false, label.mid(pos)});
            break;
        }
        if (start > pos)
            segs.push_back({false, label.mid(pos, start - pos)});
        const qsizetype end = label.indexOf(QLatin1Char(')'), start + 2);
        if (end < 0)
        {
            segs.push_back({false, label.mid(pos)});
            break;
        }
        segs.push_back({true, label.mid(start + 2, end - start - 2)});
        pos = end + 1;
    }
    return segs;
}

// codicon id -> 按色缓存的 QIcon；资源缺失时返回空 QIcon（行内静默不渲染，与外壳口径一致）。
QIcon codiconIcon(const QString &id, const QColor &color)
{
    static QHash<QString, QIcon> cache;
    const QString key = id + QLatin1Char('/') + color.name(QColor::HexRgb);
    const auto it = cache.constFind(key);
    if (it != cache.constEnd())
        return it.value();
    QFile file(QStringLiteral(":/icons/%1.svg").arg(id));
    if (!file.open(QIODevice::ReadOnly))
        return QIcon();
    QByteArray data = file.readAll();
    data.replace("currentColor", color.name(QColor::HexRgb).toLatin1());
    QSvgRenderer renderer(data);
    QPixmap pm(16 * 2, 16 * 2); // 2x 供高 DPI 显示，图标 QLabel 以 16px 呈现
    pm.setDevicePixelRatio(2.0);
    pm.fill(Qt::transparent);
    QPainter painter(&pm);
    // 显式给目标矩形：DPR pixmap 的 painter 视口按设备像素另乘一次 DPI 会把图放大裁掉
    // （仅剩左上角），按逻辑 16x16 指定后 QSvgRenderer 精确缩放到 32x32 设备像素。
    renderer.render(&painter, QRectF(0, 0, 16, 16));
    const QIcon icon(pm);
    cache.insert(key, icon);
    return icon;
}

// 拼一行的段落控件：文本 QLabel + 内联图标 QLabel（间距对位基准 label 部分的 gap）。
// description 非空时追加为灰色尾注（对位基准 quick-input-list-label-description，opacity 0.7）。
QWidget *buildLabelWidget(const QString &label, const QString &description, const QColor &fg, QWidget *parent)
{
    QWidget *w = new QWidget(parent);
    w->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto *lay = new QHBoxLayout(w);
    lay->setContentsMargins(2, 0, 2, 0);
    lay->setSpacing(5);
    for (const LabelSeg &seg : parseCodiconLabel(label))
    {
        if (seg.isIcon)
        {
            auto *icon = new QLabel(w);
            icon->setPixmap(codiconIcon(seg.text, fg).pixmap(16, 16));
            icon->setFixedSize(16, 16);
            lay->addWidget(icon);
        }
        else
        {
            if (seg.text.isEmpty())
                continue;
            auto *text = new QLabel(seg.text, w);
            text->setTextInteractionFlags(Qt::NoTextInteraction);
            lay->addWidget(text);
        }
    }
    if (!description.isEmpty())
    {
        auto *desc = new QLabel(description, w);
        desc->setTextInteractionFlags(Qt::NoTextInteraction);
        desc->setStyleSheet(QStringLiteral("color: palette(placeholder-text);"));
        lay->addWidget(desc);
    }
    lay->addStretch(1);
    return w;
}

} // namespace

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
    const auto acc = input.onDidAccept()([&input, &result, &options](const IQuickPickDidAcceptEvent &) {
        if (options.canPickMany)
        {
            result = input.selectedItems();
            return;
        }
        // 对位基准：接受项取当前活动项，无活动项时退回选中项。
        const auto active = input.activeItems();
        result = active.empty() ? input.selectedItems() : active;
    });

    input.show();
    // 基准 pick 走 onDidAccept 事件回路结算（C++ 承载：Promise→同步，见 dialogs.h）。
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

    // 对位基准 ui.title（quickInputController.ts:200）：标题行 + 行尾窗口级按钮区。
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
    m_list->setUniformItemSizes(false); // 行高不一（分隔符矮、条目带图标），禁统一行高
    m_list->setMouseTracking(true);     // 悬停显行内按钮（对位基准 row:hover）
    lay->addWidget(m_list);

    connect(m_input, &QLineEdit::textChanged, this, &QuickInputController::onTextChanged);
    connect(m_list, &QListWidget::currentRowChanged, this, &QuickInputController::onCurrentRowChanged);
    connect(m_list, &QListWidget::itemActivated, this, &QuickInputController::onItemActivated);

    m_overlay->installEventFilter(this);
    // 缓存 viewport（QPointer）：析构 m_overlay 时子对象先亡，期间投递的事件仍会进
    // eventFilter——若此处现调 m_list->viewport() 会撞悬空指针（macOS 稳定 SIGSEGV）。
    m_listViewport = m_list->viewport();
    m_listViewport->installEventFilter(this); // 悬停跟踪
    // 对位基准 media/quickInput.css 口径（调色板 token 化）：容器底/边框、标题小字加粗、
    // 列表无边框高亮行、分组分隔线。
    m_overlay->setStyleSheet(QStringLiteral(
        "QWidget#quickInput.overlay { background: palette(window); border: 1px solid palette(mid); }"
        "QLabel#quickInput.title { color: palette(text); font-size: 12px; font-weight: bold; padding: 2px 4px; }"
        "QWidget#quickInput.buttonRow { padding: 0 2px; }"
        "QListWidget#quickInput.list { border: 0; background: palette(base); color: palette(text);"
        " font-size: 12px; outline: 0; }"
        "QListWidget#quickInput.list::item:selected { background: palette(highlight);"
        " color: palette(highlighted-text); }"
        "QFrame#quickInput.separatorLine { border: 0; border-top: 1px solid palette(mid); background: transparent; }"));
    m_overlay->hide();
}
QuickInputController::~QuickInputController()
{
    // delete m_overlay 会级联销毁 m_list：模型销毁中途可能发 currentRowChanged(-1)，
    // 槽里会回查列表内部状态（updateRowButtons 的 currentRow()/findChildren），析构中
    // 途不可靠——macOS 上稳定 SIGSEGV（Linux 时序侥幸幸存）。析构期静默所有列表信号。
    if (m_list)
        m_list->blockSignals(true);
    if (m_overlay)
        delete m_overlay;
}

bool QuickInputController::eventFilter(QObject *watched, QEvent *event)
{
    // 列表视口悬停跟踪：MouseMove/Enter 换算行号，Leave 清除——驱动行内按钮显隐
    // （对位基准 quickInputList row:hover 的 always-visible 分支）。
    // 用构造时缓存的 QPointer 比较：销毁链上 m_list 已悬空，禁止现调 viewport()。
    if (m_listViewport && watched == m_listViewport.data())
    {
        if (event->type() == QEvent::MouseMove || event->type() == QEvent::Enter)
        {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            const QListWidgetItem *item = m_list->itemAt(mouse->position().toPoint());
            const int row = item ? m_list->row(item) : -1;
            if (row != m_hoverRow)
            {
                m_hoverRow = row;
                updateRowButtons();
            }
        }
        else if (event->type() == QEvent::Leave)
        {
            if (m_hoverRow != -1)
            {
                m_hoverRow = -1;
                updateRowButtons();
            }
        }
        return QObject::eventFilter(watched, event);
    }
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
        // 对位基准窗口级按钮渲染（quickPick buttons → title 行右侧 action）：icon-only
        // codicon + tooltip，无文字。
        if (!button.iconClass.isEmpty())
        {
            btn->setIcon(codiconIcon(button.iconClass, m_overlay->palette().color(QPalette::WindowText)));
            btn->setToolTip(button.tooltip.isEmpty() ? button.iconClass : button.tooltip);
        }
        else if (!button.label.isEmpty())
        {
            btn->setText(button.label);
        }
        btn->setAutoRaise(true);
        connect(btn, &QToolButton::clicked, this, [this, button]() {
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
    m_hoverRow = -1;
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
            // 对位基准 quick-input-list-separator-as-item（quickInput.css:470）：分组标签
            // 12px 半粗灰字；组间 1px 上分隔线（首行无线，同 CSS data-index="0" 分支）。
            QWidget *sepWidget = new QWidget(m_list);
            sepWidget->setAttribute(Qt::WA_TransparentForMouseEvents);
            auto *sepLay = new QVBoxLayout(sepWidget);
            sepLay->setContentsMargins(0, 0, 0, 0);
            sepLay->setSpacing(0);
            if (row != 0)
            {
                auto *line = new QFrame(sepWidget);
                line->setFrameShape(QFrame::HLine);
                line->setObjectName(QStringLiteral("quickInput.separatorLine"));
                sepLay->addWidget(line);
            }
            auto *labelWidget = buildLabelWidget(sep->label, QString(),
                                                 m_overlay->palette().color(QPalette::PlaceholderText), sepWidget);
            labelWidget->setStyleSheet(QStringLiteral("font-size:12px;font-weight:600;"));
            sepLay->addWidget(labelWidget);
            item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
            item->setSizeHint(QSize(m_list->viewport()->width(), row == 0 ? 20 : 22));
            m_list->setItemWidget(item, sepWidget);
            ++row;
            continue;
        }
        const auto &pickItem = std::get<IQuickPickItem>(entry);
        item->setData(Qt::UserRole + 1, row); // 行号 → visibleItems 索引，供键盘/激活路径回查
        // 对位基准 toQuickPickItem：label 里 $(icon) 段落渲染 + 行内按钮（hover 显示）。
        QWidget *rowWidget = new QWidget(m_list);
        auto *rowLay = new QHBoxLayout(rowWidget);
        rowLay->setContentsMargins(4, 0, 2, 0);
        rowLay->setSpacing(0);
        rowLay->addWidget(buildLabelWidget(pickItem.label, pickItem.description,
                                           m_overlay->palette().color(QPalette::WindowText), rowWidget),
                          1);
        if (!pickItem.buttons.empty())
        {
            for (int b = 0; b < int(pickItem.buttons.size()); ++b)
            {
                const IQuickInputButton &qb = pickItem.buttons[b];
                auto *btn = new QToolButton(rowWidget);
                btn->setObjectName(QStringLiteral("quickInput.itemButton.%1").arg(qb.iconClass));
                if (!qb.iconClass.isEmpty())
                {
                    btn->setIcon(codiconIcon(qb.iconClass, m_overlay->palette().color(QPalette::WindowText)));
                    btn->setToolTip(qb.tooltip.isEmpty() ? qb.iconClass : qb.tooltip);
                }
                if (!qb.label.isEmpty())
                    btn->setText(qb.label);
                btn->setAutoRaise(true);
                btn->setToolButtonStyle(qb.iconClass.isEmpty() ? Qt::ToolButtonTextOnly : Qt::ToolButtonIconOnly);
                // 对位基准 always-visible 分支：非 alwaysVisible 的按钮仅悬停/当前行显示。
                btn->setProperty("psRow", row);
                btn->setProperty("psAlways", qb.alwaysVisible);
                connect(btn, &QToolButton::clicked, this, [this, row, b]() { onItemButtonClicked(row, b); });
                rowLay->addWidget(btn);
            }
            rowWidget->setAutoFillBackground(true);
        }
        item->setSizeHint(QSize(m_list->viewport()->width(), qMax(24, rowWidget->sizeHint().height())));
        m_list->setItemWidget(item, rowWidget);
        if (active && pickItem.id == active->id)
            activeRow = row;
        ++row;
    }
    if (activeRow >= 0)
        m_list->setCurrentRow(activeRow);
    updateRowButtons();
}

void QuickInputController::updateRowButtons()
{
    // 对位基准 quickInputUtils.quickInputButtonToAction 的 always-visible 分支：
    // alwaysVisible=false 的行内按钮仅悬停行/当前行显示，其余隐藏。
    const int current = m_list->currentRow();
    for (auto *btn : m_list->findChildren<QToolButton *>())
    {
        const QVariant rowVar = btn->property("psRow");
        if (!rowVar.isValid())
            continue;
        const bool always = btn->property("psAlways").toBool();
        const int row = rowVar.toInt();
        btn->setVisible(always || row == m_hoverRow || row == current);
    }
}

void QuickInputController::positionOverlay()
{
    // 对位基准 quickInputController.updateLayout()（无 anchor 分支）：
    // 宽 = min(工作台宽 * 0.62 golden cut, 600)；Top 模式 top = titleBarOffset（顶栏正下方，
    // 本仓顶栏是 SARibbon，取主窗口 centralWidget 顶沿），水平居中；Center 模式在内容区垂直居中。
    QScreen *screen = m_overlay->screen() ? m_overlay->screen() : QGuiApplication::primaryScreen();
    if (!screen)
        return;
    const QRect avail = screen->availableGeometry();

    // 主窗口宿主：overlay 是独立 Qt::Tool 窗口，无父；对位基准的 dimension=工作台容器。
    QMainWindow *host = nullptr;
    for (QWidget *w : QApplication::topLevelWidgets())
        if (auto *mw = qobject_cast<QMainWindow *>(w); mw && mw->isVisible())
        {
            host = mw;
            break;
        }

    const int width = host ? qMin(int(host->width() * 0.62), 600) : qMin(600, avail.width() - 40);
    // 高度按列表内容自适应（对位基准 listHeight 估计：行高合计封顶 400，chrome 另计；
    // +2 冗余抵消取整偏差，避免 AsNeeded 滚动条在内容恰好放下时仍出现）。
    int listH = 0;
    for (int i = 0; i < m_list->count(); ++i)
        listH += m_list->item(i)->sizeHint().height();
    listH = qMin(listH + 2, 400);
    int chrome = m_overlay->contentsMargins().top() + m_overlay->contentsMargins().bottom();
    // 首次显示前 isVisible() 全为 false，按 pick 数据判断 chrome 各行是否在场。
    if (m_current && !m_current->title().isEmpty())
        chrome += m_title->sizeHint().height() + 2;
    if (m_current && !m_current->buttons().empty())
        chrome += m_buttonRow->sizeHint().height() + 2;
    if (m_current && !m_current->hideInput())
        chrome += m_input->sizeHint().height() + 2;
    // 布局 spacing：在场的行间距（最多 title/buttonRow/input/list 四行三隙）。
    chrome += 2 * 3;
    const int height = listH + chrome;
    if (!host)
    {
        // 无宿主（单测/headless）：退回屏幕口径。
        const int x = avail.center().x() - width / 2;
        const int y = m_centered ? avail.top() + (avail.height() - height) / 2 : avail.top() + avail.height() / 6;
        m_overlay->setGeometry(x, y, width, height);
        return;
    }

    // 顶栏正下沿（对位基准 top = titleBarOffset）与内容区矩形。
    const QWidget *content = host->centralWidget() ? host->centralWidget() : host;
    const QRect contentGlobal(content->mapToGlobal(QPoint(0, 0)), content->size());
    const int x = host->frameGeometry().left() + (host->frameGeometry().width() - width) / 2;
    const int y =
        m_centered ? contentGlobal.top() + qMax(0, (contentGlobal.height() - height) / 2) : contentGlobal.top();
    m_overlay->setGeometry(x, y, width, height);
}

void QuickInputController::onTextChanged(const QString &text)
{
    if (m_current)
        m_current->setValueFromInput(text);
}

void QuickInputController::onCurrentRowChanged(int row)
{
    // row<0 是 clear/模型重置语义：不联动行内按钮（此时列表内部状态可能正在变更）。
    if (row >= 0)
        updateRowButtons();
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
