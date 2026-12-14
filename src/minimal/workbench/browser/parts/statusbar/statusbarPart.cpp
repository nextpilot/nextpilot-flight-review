#include "parts/statusbar/statusbarPart.h"

#include "editor/browser/services/contribution.h"

#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPolygon>
#include <QStatusBar>
#include <QTimer>
#include <QWidget>
#include <Qt>

#include <algorithm>
#include <functional>
#include <QStringList>
#include <QRegularExpression>

namespace nextpilot::plotscope::workbench {

namespace {
// 基准把图标内嵌在 text 的 codicon 语法 `$(id)` 里（vs/workbench/services/statusbar/browser/statusbar.ts:147）。Qt 无 codicon 字体，
// 渲染层按已批准的平台特例（base/browser/ui/themeIcon/themeIconRenderer.h）把 `$(id)` 解析成
// :/icons/<id>.svg。纯图标条目（如 bell）为单个 `$(bell)`，混合文案按首段 codicon 取图标。
// 返回第一个 codicon id；无 codicon 时返回空串，调用方回落为纯文本。
QString firstCodiconId(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("\\$\\(([A-Za-z0-9_-]+)\\)"));
    const QRegularExpressionMatch m = re.match(text);
    return m.hasMatch() ? m.captured(1) : QString();
}
} // namespace

StatusbarEntryLabel::StatusbarEntryLabel(QWidget *parent) : QLabel(parent) {}

void StatusbarEntryLabel::mouseReleaseEvent(QMouseEvent *event)
{
    // 对位 vs/workbench/browser/parts/statusbar/statusbarItem.ts:167-175 的 CLICK 监听：仅左键、仅 command 非空时激活。
    QLabel::mouseReleaseEvent(event);
    if (event->button() == Qt::LeftButton && m_activation)
        m_activation();
}

void StatusbarEntryLabel::paintEvent(QPaintEvent *event)
{
    QLabel::paintEvent(event);
    // 对位 vs/workbench/browser/parts/statusbar/media/statusbarpart.css:70-84 的 has-beak：
    // showBeak 时在条目顶部中央画一个 10x5 的向上实心三角（基准 ::before 的 border 三角）。
    if (!m_showBeak)
        return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(palette().color(foregroundRole()));
    const int cx = width() / 2;
    QPolygon triangle;
    triangle << QPoint(cx - 5, 5) << QPoint(cx + 5, 5) << QPoint(cx, 0);
    painter.drawPolygon(triangle);
}

StatusbarPart::StatusbarPart() : Part(QStringLiteral("workbench.statusbar")) {}

void StatusbarPart::attach(QStatusBar *bar)
{
    if (!bar)
        return;
    m_bar = bar;
    // 消息条目：基准 statusbar 把临时消息当成一个 LEFT 条目（status.message）参与排布。
    // QStatusBar::showMessage 不参与 item 布局，会直接盖在常驻项上，所以这里自建条目。
    if (!m_messageLabel)
    {
        m_messageLabel = new StatusbarEntryLabel(m_bar);
        m_messageLabel->setObjectName(QStringLiteral("status.message"));
        m_messageLabel->hide();
    }
}

void StatusbarPart::watch(statusbar::StatusbarService *service)
{
    if (!service || !m_bar)
        return;
    m_service = service;
    service->setPart(this); // focus 家族委托本部件（对位基准 StatusbarPart 自持容器）
    // 连接以状态栏为上下文：窗口销毁时随它断开，不留悬空 lambda。
    QObject::connect(service, &statusbar::StatusbarService::statusSpecDeclared, m_bar,
                     [this](const workbench::ContributedStatus &spec) { declareItem(spec); });
    QObject::connect(service, &statusbar::StatusbarService::statusSpecRemoved, m_bar,
                     [this](const QString &id) { removeItem(id); });
    QObject::connect(service, &statusbar::StatusbarService::statusChanged, m_bar,
                     [this](const QString &id, const QString &) { syncItem(id); });
    QObject::connect(service, &statusbar::StatusbarService::statusFlashed, m_bar,
                     [this](const QString &text) { showMessage(text); });
    // overrideEntry/overrideStyle 变化触发内容/样式重取（statusbarPart.ts:377/723）。
    QObject::connect(service, &statusbar::StatusbarService::entryOverrideChanged, m_bar,
                     [this](const QString &id) { syncItem(id); });
    QObject::connect(service, &statusbar::StatusbarService::styleOverrideChanged, m_bar, [this]() { relayout(); });
    // 装配前模块可能已声明（取决于 activate 顺序），补建一次。
    for (const workbench::ContributedStatus &spec : service->specs())
        declareItem(spec);
    relayout();
}

void StatusbarPart::declareItem(const workbench::ContributedStatus &spec)
{
    if (m_labels.contains(spec.id) || !m_bar || !specVisible(spec))
        return;
    auto *label = new StatusbarEntryLabel(m_bar);
    label->setObjectName(QStringLiteral("status.item.%1").arg(spec.id));
    label->setFocusPolicy(Qt::StrongFocus); // focus* 家族要求条目可聚焦（statusbarPart.ts:90-105）
    m_labels.insert(spec.id, label);
    syncItem(spec.id);
    relayout();
}

void StatusbarPart::syncItem(const QString &id)
{
    StatusbarEntryLabel *label = m_labels.value(id, nullptr);
    if (!label || !m_service)
        return;
    // 文案/图标变化会改变 sizeHint，而 QStatusBar 只在 item 增删时重算条目几何
    // （QStatusBarPrivate::reformat），不重排就会让变长的条目盖住相邻条目（W57）。
    const QSize before = label->sizeHint();
    // 内容按 overrideEntry 解析后呈现（vs/workbench/browser/parts/statusbar/statusbarPart.ts:271）。
    const workbench::IStatusbarEntry resolved = m_service->resolvedEntry(id);
    // 图标按基准内嵌在 text 的 `$(id)` 中（vs/workbench/services/statusbar/browser/statusbar.ts:147）；解析成 SVG（Qt 平台特例），
    // 无 codicon 时按纯文本呈现。二者互斥，与基准一致。
    const QString codicon = firstCodiconId(resolved.text);
    if (!codicon.isEmpty())
        label->setPixmap(QIcon(QStringLiteral(":/icons/%1.svg").arg(codicon)).pixmap(16, 16));
    else
        label->setText(m_service->text(id));
    if (!resolved.tooltip.isEmpty())
        label->setToolTip(resolved.tooltip);
    if (!resolved.ariaLabel.isEmpty())
        label->setAccessibleName(resolved.ariaLabel);
    // 对位 vs/workbench/browser/parts/statusbar/statusbarItem.ts:199-204：showBeak 变化时切换 beak。
    label->setBeak(resolved.showBeak);

    // 点击执行命令（vs/workbench/browser/parts/statusbar/statusbarItem.ts:167-175）：仅 command 非空时装激活回调，手型光标随之切换。
    if (!resolved.command.isEmpty() && m_commandExecutor)
    {
        const QString command = resolved.command;
        label->setActivation([this, command]() { m_commandExecutor(command); });
    }
    else
    {
        label->setActivation(nullptr);
    }

    // 尺寸变了就让 QStatusBar 重算一次条目几何（对位基准：条目内容变化即重新布局）。
    if (label->sizeHint() != before)
        relayout();
}

bool StatusbarPart::specVisible(const workbench::ContributedStatus &spec) const
{
    // 两段可见性：updateEntryVisibility 的显式隐藏 + contributes.when 求值。
    if (m_service && !m_service->isEntryVisible(spec.id))
        return false;
    return spec.when.isEmpty() || !m_whenEvaluator || m_whenEvaluator(spec.when);
}

void StatusbarPart::refreshVisibility()
{
    if (!m_service || !m_bar)
        return;
    for (const workbench::ContributedStatus &spec : m_service->specs())
    {
        if (specVisible(spec))
            declareItem(spec);
        else
            removeItem(spec.id);
    }
    relayout();
}

void StatusbarPart::removeItem(const QString &id)
{
    QLabel *label = m_labels.take(id);
    if (!label)
        return;
    if (m_bar)
        m_bar->removeWidget(label);
    label->deleteLater();
    relayout();
}

void StatusbarPart::relayout()
{
    // 按 side 分组、priority 升序：左项普通部件（左侧），右项永久部件（右侧）。
    // 先移除全部再按序加回，项数很少（≈4），重建成本可忽略。
    if (!m_bar || !m_service)
        return;
    // 全量重建会摘除并隐藏全部条目，聚焦中的条目随之丢焦点（Qt 把焦点退回窗口），
    // 光标行列等条目刷新就会打断状态栏内的键盘导航。按 objectName 记下原焦点，末尾还原。
    const QWidget *focused = m_bar->focusWidget();
    const QString focusedName = focused ? focused->objectName() : QString();
    for (QLabel *label : m_labels)
        m_bar->removeWidget(label);
    if (m_messageLabel)
        m_bar->removeWidget(m_messageLabel);
    QList<QLabel *> left;
    QList<QLabel *> right;
    for (const workbench::ContributedStatus &spec : m_service->specs())
    {
        QLabel *label = m_labels.value(spec.id, nullptr);
        if (!label)
            continue;
        // 可见性（updateEntryVisibility / contributes.when）关掉的条目必须显式隐藏：
        // removeWidget 对从未登记过 item 的部件不生效，部件会停在 (0,0) 可见并盖住相邻条目。
        if (!specVisible(spec))
        {
            label->hide();
            continue;
        }
        // 空文案且无图标的条目不占位：进度类条目空闲时按空文本表达「无内容」
        // （VSCode 同语义；statusbarItem.ts update() 空 text 即 hide(labelContainer)）。
        // 铃铛这类纯图标项 text 为空但必须有位，不能一起跳过。同上，跳过前显式 hide。
        if (label->text().isEmpty() && label->pixmap(Qt::ReturnByValue).isNull())
        {
            label->hide();
            continue;
        }
        (spec.alignment == workbench::StatusbarAlignment::LEFT ? left : right).append(label);
    }
    auto priorityOf = [this](const QLabel *label) {
        for (const workbench::ContributedStatus &s : m_service->specs())
            if (s.id == label->objectName().mid(QStringLiteral("status.item.").size()))
                return s.priority;
        return 0;
    };
    // priority 语义对位基准（statusbar.ts 的两段排序）：LEFT 侧升序，priority 越大越靠右；
    // RIGHT 侧降序，priority 越大越靠左。notificationsStatus.ts 的铃铛声明
    // RIGHT + NEGATIVE_INFINITY，靠降序自然落到最右；用升序则排到右组最左。
    auto lessLeft = [&](QLabel *a, QLabel *b) { return priorityOf(a) < priorityOf(b); };
    auto lessRight = [&](QLabel *a, QLabel *b) { return priorityOf(b) < priorityOf(a); };
    std::sort(left.begin(), left.end(), lessLeft);
    std::sort(right.begin(), right.end(), lessRight);
    // 声明可发生在状态栏尚未显示时（Ready 阶段 build 之前）：QStatusBar::removeWidget 会 hide
    // 部件，而 addWidget/addPermanentWidget 在 bar 隐藏时不会重新 show，导致窗口显示后条目仍
    // 隐形（状态栏空白）。显式 show 一次，让条目随 bar 一并可见（对位基准 addEntry 即登记显示）。
    // 消息条目排最左（基准 status.message 在 LEFT 首位），有内容才占位。
    // 左组一律 stretch=0：条目按自身宽度紧排在最左，剩余空间留在中间——
    // 同 VSCode；stretch=1 会让几个左项平分整条栏，「就绪」被推到栏中间。
    if (m_messageLabel && !m_messageLabel->text().isEmpty())
    {
        m_bar->addWidget(m_messageLabel, 0);
        m_messageLabel->show();
    }
    else if (m_messageLabel)
    {
        m_messageLabel->hide(); // 同上：无消息时不留占位部件
    }
    for (QLabel *label : left)
    {
        m_bar->addWidget(label, 0);
        label->show();
    }
    for (QLabel *label : right)
    {
        m_bar->addPermanentWidget(label, 0);
        label->show();
    }
    // 还原重建前的条目焦点；条目本轮不可见时不抢焦点（焦点留在原处由 Qt 处理）。
    if (!focusedName.isEmpty())
    {
        auto *label = m_bar->findChild<QLabel *>(focusedName);
        if (label && label->isVisible() && m_bar->isVisible())
            label->setFocus(Qt::OtherFocusReason);
    }
}

bool StatusbarPart::visible() const { return m_bar && m_bar->isVisible(); }

QRect StatusbarPart::rectIn(QWidget *window) const
{
    if (!m_bar || !window)
        return QRect();
    return QRect(m_bar->mapTo(window, QPoint(0, 0)), m_bar->size());
}

QWidget *StatusbarPart::createContent(QWidget *parent)
{
    Q_UNUSED(parent);
    return m_bar;
}

void StatusbarPart::showMessage(const QString &text, int timeoutMs)
{
    if (!m_bar)
        return;
    if (!m_messageLabel)
    {
        m_bar->showMessage(text, timeoutMs);
        return;
    }
    // 走条目而不是 QStatusBar::showMessage：后者把文本画在 item 之上，会与常驻项重叠。
    m_messageLabel->setText(text);
    relayout();
    if (timeoutMs > 0)
        QTimer::singleShot(timeoutMs, m_messageLabel, [this]() { clearMessage(); });
}

void StatusbarPart::clearMessage()
{
    if (m_messageLabel)
    {
        m_messageLabel->clear();
        relayout();
        return;
    }
    if (m_bar)
        m_bar->clearMessage();
}

void StatusbarPart::addWidget(QWidget *widget, int stretch)
{
    if (m_bar && widget)
        m_bar->addWidget(widget, stretch);
}

void StatusbarPart::addPermanentWidget(QWidget *widget, int stretch)
{
    if (m_bar && widget)
        m_bar->addPermanentWidget(widget, stretch);
}

void StatusbarPart::removeWidget(QWidget *widget)
{
    if (m_bar && widget)
        m_bar->removeWidget(widget);
}

// focus 家族（statusbarPart.ts:438-456）：本仓单 QStatusBar，委托给栏本体与其条目。
void StatusbarPart::focusStatusBar(bool preserveEntryFocus)
{
    if (!m_bar)
        return;
    m_bar->setFocus();
    if (preserveEntryFocus && !m_labels.isEmpty())
        m_labels.values().first()->setFocus();
}

void StatusbarPart::focusNextEntry()
{
    if (!m_bar || m_labels.isEmpty())
        return;
    const QList<StatusbarEntryLabel *> labels = m_labels.values();
    for (int i = 0; i < labels.size(); ++i)
        if (labels.at(i)->hasFocus())
        {
            labels.at((i + 1) % labels.size())->setFocus();
            return;
        }
    labels.first()->setFocus();
}

void StatusbarPart::focusPreviousEntry()
{
    if (!m_bar || m_labels.isEmpty())
        return;
    const QList<StatusbarEntryLabel *> labels = m_labels.values();
    for (int i = 0; i < labels.size(); ++i)
        if (labels.at(i)->hasFocus())
        {
            labels.at((i - 1 + labels.size()) % labels.size())->setFocus();
            return;
        }
    labels.last()->setFocus();
}

bool StatusbarPart::isEntryFocused() const
{
    if (!m_bar)
        return false;
    for (QLabel *label : m_labels)
        if (label->hasFocus())
            return true;
    return false;
}

} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::statusbar {

StatusBarItem::StatusBarItem(const QString &itemId, StatusbarService *service)
    : QObject(service), id(itemId), name(content.name), text(content.text), tooltip(content.tooltip),
      command(content.command), m_service(service)
{
}

// 函数式撤销句柄（toDisposable 对位）：dispose 幂等。
class LambdaDisposable : public nextpilot::plotscope::base::IDisposable
{
public:
    explicit LambdaDisposable(std::function<void()> fn) : m_fn(std::move(fn)) {}
    void dispose() override
    {
        if (!m_disposed)
        {
            m_disposed = true;
            if (m_fn)
                m_fn();
        }
    }
    ~LambdaDisposable() override { dispose(); }

private:
    std::function<void()> m_fn;
    bool m_disposed = false;
};

StatusbarService::StatusbarService(QObject *parent) : QObject(parent) {}
StatusbarService::~StatusbarService() = default;

bool StatusbarService::isEntryVisible(const QString &id) const
{
    // statusbarPart.ts:426 isEntryVisible：未被 updateEntryVisibility(false) 隐藏。
    return !m_hidden.contains(id);
}

void StatusbarService::updateEntryVisibility(const QString &id, bool visible)
{
    // statusbarPart.ts:430 updateEntryVisibility。
    if (visible)
        m_hidden.remove(id);
    else
        m_hidden.insert(id);
    if (m_part)
        m_part->refreshVisibility();
}

nextpilot::plotscope::base::IDisposable *StatusbarService::overrideEntry(const QString &id,
                                                                         const workbench::IStatusbarEntry &override)
{
    // statusbarPart.ts:258 overrideEntry：同 id 覆盖，返回撤销句柄；幂等。
    m_overrides.insert(id, override);
    Q_EMIT entryOverrideChanged(id);
    return new LambdaDisposable([this, id, override]() {
        if (m_overrides.value(id).name == override.name && m_overrides.value(id).text == override.text &&
            m_overrides.value(id).command == override.command)
        {
            m_overrides.remove(id);
            Q_EMIT entryOverrideChanged(id);
        }
    });
}

nextpilot::plotscope::base::IDisposable *
StatusbarService::overrideStyle(const workbench::IStatusbarStyleOverride &style)
{
    // statusbarPart.ts:789 overrideStyle：入栈，撤销时按指针/值移除。
    m_styleOverrides.append(style);
    Q_EMIT styleOverrideChanged();
    return new LambdaDisposable([this, style]() {
        for (auto it = m_styleOverrides.begin(); it != m_styleOverrides.end(); ++it)
            if (it->priority == style.priority && it->foreground == style.foreground &&
                it->background == style.background && it->border == style.border)
            {
                m_styleOverrides.erase(it);
                break;
            }
        Q_EMIT styleOverrideChanged();
    });
}

workbench::IStatusbarEntry StatusbarService::resolvedEntry(const QString &id) const
{
    // statusbarPart.ts:271 withEntryOverride：条目内容叠加 override（本仓用字段逐项覆盖）。
    const auto specIt = m_specs.constFind(id);
    workbench::IStatusbarEntry base =
        specIt == m_specs.constEnd() ? workbench::IStatusbarEntry{} : specIt.value().entry;
    // 运行态文案（accessor.update / updateEntry 推入）优先于声明初值，覆盖 base.text。
    const auto textIt = m_text.constFind(id);
    if (textIt != m_text.constEnd())
        base.text = textIt.value();
    const auto ovrIt = m_overrides.constFind(id);
    if (ovrIt == m_overrides.constEnd())
        return base;
    const workbench::IStatusbarEntry &o = ovrIt.value();
    if (!o.name.isEmpty())
        base.name = o.name;
    if (!o.text.isEmpty())
        base.text = o.text;
    if (!o.ariaLabel.isEmpty())
        base.ariaLabel = o.ariaLabel;
    if (!o.role.isEmpty())
        base.role = o.role;
    if (!o.tooltip.isEmpty())
        base.tooltip = o.tooltip;
    if (!o.color.isEmpty())
        base.color = o.color;
    if (!o.backgroundColor.isEmpty())
        base.backgroundColor = o.backgroundColor;
    if (!o.command.isEmpty())
        base.command = o.command;
    if (o.kind != workbench::StatusbarEntryKind::Standard)
        base.kind = o.kind;
    if (o.showBeak)
        base.showBeak = true;
    if (o.showProgress)
        base.showProgress = true;
    if (!o.extensionId.isEmpty())
        base.extensionId = o.extensionId;
    return base;
}

workbench::IStatusbarStyleOverride StatusbarService::resolvedStyle() const
{
    // statusbarPart.ts:723 [..styleOverrides].sort(priority)[0]。
    workbench::IStatusbarStyleOverride best;
    bool found = false;
    for (const auto &s : m_styleOverrides)
        if (!found || s.priority < best.priority)
        {
            best = s;
            found = true;
        }
    return best;
}

void StatusbarService::focus(bool preserveEntryFocus)
{
    if (m_part)
        m_part->focusStatusBar(preserveEntryFocus);
}

void StatusbarService::focusNextEntry()
{
    if (m_part)
        m_part->focusNextEntry();
}

void StatusbarService::focusPreviousEntry()
{
    if (m_part)
        m_part->focusPreviousEntry();
}

bool StatusbarService::isEntryFocused() const { return m_part && m_part->isEntryFocused(); }

void StatusbarService::dispose()
{
    clear();
    m_overrides.clear();
    m_styleOverrides.clear();
    m_hidden.clear();
    m_part = nullptr;
}

void StatusbarService::registerSpec(const workbench::ContributedStatus &spec)
{
    if (spec.id.isEmpty())
        return;
    if (m_specs.contains(spec.id))
        return; // 先声明者优先

    workbench::ContributedStatus s = spec;
    if (s.entry.extensionId.isEmpty())
        s.entry.extensionId = QStringLiteral("module");
    m_specs.insert(s.id, s);
    // 声明里给的 text 只作**初始文案**；此后运行态文案归本类，不再回写 spec。
    m_text.insert(s.id, s.entry.text);
    Q_EMIT statusSpecDeclared(s);
}

StatusBarItem *StatusbarService::addEntry(const workbench::IStatusbarEntry &entry, const QString &id,
                                          workbench::StatusbarAlignment alignment, int priority)
{
    // 基准 addEntry(entry, id, alignment, priority) 对位：显式 id（空则动态生成），
    // 内容取 IStatusbarEntry。返回本仓 StatusBarItem 句柄（update/dispose 语义）。
    // 基准 `addEntry` 即登记显示（editorStatus.ts 拿 accessor 后直接 update，无显式 show）；
    // 本仓旧行为需再调 show() 才落声明表，是对基准的偏差——此处回归 1:1，addEntry 即 show。
    // show() 幂等，既有显式 show 的调用者不受影响。
    const QString itemId = id.isEmpty() ? QStringLiteral("dynamic.%1").arg(++m_dynamicCounter) : id;
    const auto item = new StatusBarItem(itemId, this);
    item->content = entry; // 基准 IStatusbarEntry 全字段一次落位（name/text/ariaLabel/kind/...）
    item->alignment = alignment;
    item->priority = priority;
    m_dynamicItems.append(item);
    item->show();
    return item;
}

QList<workbench::ContributedStatus> StatusbarService::specs() const
{
    QList<workbench::ContributedStatus> all;
    all.reserve(m_specs.size());
    for (auto it = m_specs.constBegin(); it != m_specs.constEnd(); ++it)
        all.append(it.value());
    // 同侧小 priority 靠前；同权重按 id 字典序，保证装配顺序不影响视觉。
    std::sort(all.begin(), all.end(), [](const workbench::ContributedStatus &a, const workbench::ContributedStatus &b) {
        if (a.alignment != b.alignment)
            return static_cast<int>(a.alignment) < static_cast<int>(b.alignment);
        if (a.priority != b.priority)
            return a.priority < b.priority;
        return a.id < b.id;
    });
    return all;
}

QList<workbench::ContributedStatus> StatusbarService::specsOf(workbench::StatusbarAlignment alignment) const
{
    QList<workbench::ContributedStatus> out;
    for (const workbench::ContributedStatus &s : specs())
        if (s.alignment == alignment)
            out.append(s);
    return out;
}

const workbench::ContributedStatus *StatusbarService::spec(const QString &id) const
{
    const auto it = m_specs.constFind(id);
    return it == m_specs.constEnd() ? nullptr : &it.value();
}

int StatusbarService::unregisterSpecsByExtensionId(const QString &extensionId)
{
    QStringList removedIds;
    for (auto it = m_specs.begin(); it != m_specs.end();)
    {
        if (it.value().entry.extensionId != extensionId)
        {
            ++it;
            continue;
        }
        removedIds.append(it.key());
        m_text.remove(it.key());
        it = m_specs.erase(it);
    }
    for (const QString &id : removedIds)
        Q_EMIT statusSpecRemoved(id);
    return static_cast<int>(removedIds.size());
}

void StatusbarService::updateStatus(const QString &id, const QString &text)
{
    const auto sit = m_specs.constFind(id);
    if (sit == m_specs.constEnd())
        return; // 未声明忽略
    if (m_text.value(id) == text)
        return; // 未变不刷新
    m_text.insert(id, text);
    Q_EMIT statusChanged(id, text);
}

void StatusbarService::updateEntryProperties(const QString &id, const workbench::IStatusbarEntry &entry)
{
    const auto sit = m_specs.find(id);
    if (sit == m_specs.end())
        return;                           // 未声明忽略
    sit->entry = entry;                   // text/tooltip/command/name 全字段落声明表
    m_text.insert(id, entry.text);        // 运行态文案同步
    Q_EMIT statusChanged(id, entry.text); // 触发渲染层 syncItem 重取 codicon/点击回调
    Q_EMIT entryOverrideChanged(id);
}

QString StatusbarService::text(const QString &id) const { return m_text.value(id); }

void StatusbarService::flash(const QString &text, int durationMs)
{
    if (text.isEmpty() || durationMs <= 0)
        return;
    Q_EMIT statusFlashed(text); // 时长交给工作台（QStatusBar 的 timeout 语义）
}

void StatusbarService::clear()
{
    QStringList removedIds;
    for (auto it = m_specs.constBegin(); it != m_specs.constEnd(); ++it)
        removedIds.append(it.key());
    m_specs.clear();
    m_text.clear();
    for (const QString &id : removedIds)
        Q_EMIT statusSpecRemoved(id);
    // 动态条目显示态同步复位（声明表已清）；句柄仍可再 show。
    for (auto *item : m_dynamicItems)
        item->m_visible = false;
}

void StatusbarService::unregisterSpec(const QString &id)
{
    if (!m_specs.contains(id))
        return;
    m_specs.remove(id);
    m_text.remove(id);
    Q_EMIT statusSpecRemoved(id);
}

// ---- StatusBarItem 行为（vscode.StatusBarItem 对位，语义见头注释）----

void StatusBarItem::show()
{
    if (m_disposed || m_visible || !m_service)
        return;
    workbench::ContributedStatus spec;
    spec.id = id;
    spec.alignment = alignment;
    spec.priority = priority;
    spec.entry = content;          // 基准 IStatusbarEntry 全字段落入声明表
    m_service->registerSpec(spec); // 声明 + statusSpecDeclared + 初始文案入表
    m_visible = true;
}

void StatusBarItem::hide()
{
    if (m_disposed || !m_visible || !m_service)
        return;
    m_service->unregisterSpec(id);
    m_visible = false;
}

void StatusBarItem::dispose()
{
    if (m_disposed)
        return; // 幂等
    if (m_visible)
        hide();
    m_disposed = true;
    deleteLater(); // service 不再留句柄；QObject 父（service）保证析构顺序
}

void StatusBarItem::setText(const QString &t)
{
    text = t;
    if (m_visible && m_service)
        m_service->updateStatus(id, text);
}

void StatusBarItem::setTooltip(const QString &tip)
{
    tooltip = tip; // 声明期字段：show 后变更需 hide/show 生效（headless 无渲染面）
}

void StatusBarItem::setCommand(const QString &cmd)
{
    command = cmd; // 同上
}

void StatusBarItem::update(const workbench::IStatusbarEntry &properties)
{
    // IStatusbarEntryAccessor.update(properties) 对位：内容整体替换（含 text/ariaLabel/kind 全字段）。
    content = properties; // name/text/tooltip/command 是 content 的引用，自动同步
    if (m_visible && m_service)
        m_service->updateEntryProperties(id, content);
}

} // namespace nextpilot::plotscope::statusbar
