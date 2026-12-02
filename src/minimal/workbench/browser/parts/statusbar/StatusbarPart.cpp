#include "parts/statusbar/StatusbarPart.h"

#include "workbench/common/contributions/Contribution.h"
#include "StatusbarService.h"

#include <QLabel>
#include <QStatusBar>
#include <QWidget>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

StatusbarPart::StatusbarPart() : Part(QStringLiteral("workbench.statusbar")) {}

void StatusbarPart::attach(QStatusBar *bar)
{
    if (bar)
        m_bar = bar;
}

void StatusbarPart::watch(statusbar::StatusbarService *service)
{
    if (!service || !m_bar)
        return;
    m_service = service;
    // 连接以状态栏为上下文：窗口销毁时随它断开，不留悬空 lambda。
    QObject::connect(service, &statusbar::StatusbarService::statusSpecDeclared, m_bar,
                     [this](const workbench::StatusbarEntry &spec) { declareItem(spec); });
    QObject::connect(service, &statusbar::StatusbarService::statusSpecRemoved, m_bar,
                     [this](const QString &id) { removeItem(id); });
    QObject::connect(service, &statusbar::StatusbarService::statusChanged, m_bar,
                     [this](const QString &id, const QString &text) {
                         if (QLabel *label = m_labels.value(id, nullptr))
                             label->setText(text);
                     });
    QObject::connect(service, &statusbar::StatusbarService::statusFlashed, m_bar,
                     [this](const QString &text) { showMessage(text); });
    // 装配前模块可能已声明（取决于 activate 顺序），补建一次。
    for (const workbench::StatusbarEntry &spec : service->specs())
        declareItem(spec);
    relayout();
}

void StatusbarPart::declareItem(const workbench::StatusbarEntry &spec)
{
    if (m_labels.contains(spec.id) || !m_bar || !specVisible(spec))
        return;
    QLabel *label = new QLabel(m_bar);
    label->setObjectName(QStringLiteral("status.item.%1").arg(spec.id));
    if (!spec.tooltip.isEmpty())
        label->setToolTip(spec.tooltip);
    label->setText(m_service ? m_service->text(spec.id) : QString());
    m_labels.insert(spec.id, label);
    relayout();
}

bool StatusbarPart::specVisible(const workbench::StatusbarEntry &spec) const
{
    return spec.when.isEmpty() || !m_whenEvaluator || m_whenEvaluator(spec.when);
}

void StatusbarPart::refreshVisibility()
{
    if (!m_service || !m_bar)
        return;
    for (const workbench::StatusbarEntry &spec : m_service->specs())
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
    for (QLabel *label : m_labels)
        m_bar->removeWidget(label);
    QList<QLabel *> left;
    QList<QLabel *> right;
    for (const workbench::StatusbarEntry &spec : m_service->specs())
    {
        if (!specVisible(spec))
            continue;
        QLabel *label = m_labels.value(spec.id, nullptr);
        if (!label)
            continue;
        (spec.side == workbench::StatusSide::Left ? left : right).append(label);
    }
    auto priorityOf = [this](const QLabel *label) {
        for (const workbench::StatusbarEntry &s : m_service->specs())
            if (s.id == label->objectName().mid(QStringLiteral("status.item.").size()))
                return s.priority;
        return 0;
    };
    auto less = [&](QLabel *a, QLabel *b) { return priorityOf(a) < priorityOf(b); };
    std::sort(left.begin(), left.end(), less);
    std::sort(right.begin(), right.end(), less);
    for (QLabel *label : left)
        m_bar->addWidget(label, 1);
    for (QLabel *label : right)
        m_bar->addPermanentWidget(label, 0);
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
    if (m_bar)
        m_bar->showMessage(text, timeoutMs);
}

void StatusbarPart::clearMessage()
{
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

} // namespace nextpilot::plotscope::workbench
