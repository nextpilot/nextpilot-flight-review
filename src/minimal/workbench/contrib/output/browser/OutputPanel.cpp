#include "OutputPanel.h"

#include "Workbench.h"
#include "log/common/LogService.h"
#include "WorkbenchThemeService.h"

#include <QDateTime>
#include <QFont>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::log::Message;
using nextpilot::plotscope::workbench::Workbench;

namespace {

// 级别 → 语义 token。颜色一律走 WorkbenchThemeService（§12.1：视图不认色值）。
QString levelColor(const WorkbenchThemeService &theme, const QString &level)
{
    if (level == QStringLiteral("error"))
        return theme.color(QStringLiteral("stateError")).name();
    if (level == QStringLiteral("warn"))
        return theme.color(QStringLiteral("stateWarn")).name();
    if (level == QStringLiteral("debug"))
        return theme.color(QStringLiteral("textMuted")).name();
    return theme.color(QStringLiteral("textDim")).name();
}

QString renderLine(const WorkbenchThemeService &theme, const QString &level, const QString &source, const QString &text,
                   const QString &locator, qint64 ts)
{
    const QString stamp = QDateTime::fromMSecsSinceEpoch(ts).toString(QStringLiteral("HH:mm:ss"));
    const QString color = levelColor(theme, level);
    // 正文可能多行：换行转 <br>，否则整段会挤成一行。
    QString body = text.toHtmlEscaped();
    body.replace(QLatin1Char('\n'), QStringLiteral("<br>"));
    const QString tail =
        locator.isEmpty() ? QString()
                          : QStringLiteral(" <span style=\"color:%1\">[%2]</span>").arg(color, locator.toHtmlEscaped());
    return QStringLiteral("<span style=\"color:%1\">[%2]</span> "
                          "<span style=\"color:%3\">%4</span> "
                          "<span style=\"color:%1\">%5</span>%6")
        .arg(theme.color(QStringLiteral("textMuted")).name(), stamp, color, source.toHtmlEscaped(), body, tail);
}

} // namespace

// 视图工厂（导出，见 OutputPanel.h）：装配层（BuiltinWorkbenchViews）经它注册进
// ViewRegistry（registerViewProvider，owner core.workbench）；旧工厂表注册已删。
QWidget *createOutputPanel(Workbench &workbench, nextpilot::plotscope::workbench::ICommands &, QWidget *parent)
{
    return new OutputPanel(workbench, parent);
}

OutputPanel::OutputPanel(Workbench &workbench, QWidget *parent) : QWidget(parent), m_workbench(workbench)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 4, 6, 4);
    layout->setSpacing(4);

    auto *bar = new QHBoxLayout();
    bar->setSpacing(6);
    auto *clearBtn = new QPushButton(QStringLiteral("清空"), this);
    clearBtn->setToolTip(QStringLiteral("清空输出（消息流同步清空，问题面板一并清掉）"));
    connect(clearBtn, &QPushButton::clicked, this, &OutputPanel::clearLog);
    bar->addStretch(1);
    bar->addWidget(clearBtn);
    layout->addLayout(bar);

    m_view = new QPlainTextEdit(this);
    m_view->setReadOnly(true);
    m_view->setUndoRedoEnabled(false);
    m_view->setMaximumBlockCount(log::LogService::kMaxMessages);
    QFont mono(QStringLiteral("monospace"));
    mono.setStyleHint(QFont::TypeWriter);
    m_view->setFont(mono);
    layout->addWidget(m_view, 1);

    // 增量渲染：谁 append 都走同一条信号，面板不轮询、不持有别人的 widget。
    connect(&m_workbench, &Workbench::messageAppended, this,
            [this](const QString &level, const QString &source, const QString &text, const QString &locator) {
                appendMessage(level, source, text, locator);
            });

    reloadFromLog();
}

void OutputPanel::reloadFromLog()
{
    const WorkbenchThemeService *theme = m_workbench.themeManager();
    if (!theme)
        return;
    m_view->clear();
    for (const Message &m : m_workbench.log().all())
        m_view->appendHtml(renderLine(*theme, m.level, m.source, m.text, m.locator, m.ts));
}

void OutputPanel::appendMessage(const QString &level, const QString &source, const QString &text,
                                const QString &locator)
{
    const WorkbenchThemeService *theme = m_workbench.themeManager();
    if (!theme)
        return;
    m_view->appendHtml(renderLine(*theme, level, source, text, locator, QDateTime::currentMSecsSinceEpoch()));
}

void OutputPanel::clearLog()
{
    // 清的是**共享消息流**，不是本视图的副本：问题/调试控制台看到的是同一份数据，
    // 各自留一份副本就会出现"输出清空了、问题里还挂着旧错误"的错位。
    m_workbench.log().clear();
    m_view->clear();
}

} // namespace nextpilot::plotscope::workbench
