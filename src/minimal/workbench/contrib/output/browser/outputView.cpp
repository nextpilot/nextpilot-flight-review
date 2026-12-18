#include "outputView.h"

#include "workbench.h"
#include "log/common/logService.h"
#include "workbench/services/output/common/output.h"
#include "workbenchThemeService.h"

#include <QAction>
#include <QDateTime>
#include <QFont>
#include <QPlainTextEdit>
#include <QVBoxLayout>

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::log::Message;
using nextpilot::plotscope::workbench::Workbench;

namespace {

// 级别 → 语义 token。颜色一律走 WorkbenchThemeService（视图不认色值）。
QString levelColor(const WorkbenchThemeService &theme, const QString &level)
{
    if (level == QStringLiteral("error"))
        return theme.color(QStringLiteral("errorForeground")).name();
    if (level == QStringLiteral("warn"))
        return theme.color(QStringLiteral("editorWarning.foreground")).name();
    if (level == QStringLiteral("debug"))
        return theme.color(QStringLiteral("disabledForeground")).name();
    return theme.color(QStringLiteral("descriptionForeground")).name();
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
        .arg(theme.color(QStringLiteral("disabledForeground")).name(), stamp, color, source.toHtmlEscaped(), body,
             tail);
}

} // namespace

// 视图工厂（导出，见 OutputViewPane.h）：工作台装配经它注册进 ViewProviderService
// （registerViewProvider，owner core.workbench，见 WorkbenchViewContributions.cpp）。
QWidget *createOutputPanel(Workbench &workbench, commands::ICommandService &, QWidget *parent)
{
    return new OutputViewPane(workbench, parent);
}

OutputViewPane::OutputViewPane(Workbench &workbench, QWidget *parent) : QWidget(parent), m_workbench(workbench)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 4, 6, 4);
    layout->setSpacing(4);

    // 清空对位 VSCode `workbench.action.output.clearOutput`：挂视图标题栏右侧
    // （view/title），内容区不再单独占一条工具条。
    auto *clearAction =
        new QAction(WorkbenchThemeService::iconFor({QStringLiteral("trash")}), QStringLiteral("清空输出"), this);
    clearAction->setToolTip(QStringLiteral("清空输出（消息流同步清空，问题面板一并清掉）"));
    connect(clearAction, &QAction::triggered, this, &OutputViewPane::clearLog);
    workbench.addViewTitleAction(QStringLiteral("workbench.panel.output"), clearAction);

    m_view = new QPlainTextEdit(this);
    m_view->setReadOnly(true);
    m_view->setUndoRedoEnabled(false);
    m_view->setMaximumBlockCount(log::LogService::kMaxMessages);
    QFont mono(QStringLiteral("monospace"));
    mono.setStyleHint(QFont::TypeWriter);
    m_view->setFont(mono);
    layout->addWidget(m_view, 1);

    // 对位基准 OutputViewPane：数据源走 IOutputService 的 active channel（经
    // IOutputChannel.onDidChangeContent 刷新），而非直接读 LogService。服务缺失（bare）
    // 时回退到共享 messageAppended 信号——保持兼容，不造第二套数据源。
    if (auto *outputService = m_workbench.outputService())
    {
        m_outputService = outputService;
        const auto refresh = [this]() { reloadFromChannel(); };
        m_contentSub = outputService->onDidChangeContent(outputService->getActiveChannel())(refresh);
        m_activeSub = outputService->onActiveOutputChannel()([this, refresh](const QString &id) {
            if (m_contentSub)
                m_contentSub->dispose();
            m_contentSub = m_outputService->onDidChangeContent(id)(refresh);
            refresh();
        });
    }
    else
    {
        connect(&m_workbench, &Workbench::messageAppended, this,
                [this](const QString &level, const QString &source, const QString &text, const QString &locator) {
                    appendMessage(level, source, text, locator);
                });
        reloadFromLog();
    }
}

OutputViewPane::~OutputViewPane()
{
    // 退订句柄的撤销动作在 dispose() 里（LambdaDisposable），unique_ptr 析构只 delete 不退订。
    // 事件源 outputService 是本 pane 的长寿命外部服务，误留捕获裸 this 的 listener 会 UAF。
    if (m_contentSub)
        m_contentSub->dispose();
    if (m_activeSub)
        m_activeSub->dispose();
}

void OutputViewPane::reloadFromChannel()
{
    if (!m_outputService)
        return;
    const QString active = m_outputService->getActiveChannel();
    const auto content = m_outputService->getChannel(active);
    const WorkbenchThemeService *theme = m_workbench.themeManager();
    if (!theme || !content)
        return;
    m_view->clear();
    // 通道行格式 "[level] text"（OutputService.appendToChannel 写入）；解析 level 着色。
    for (const QString &line : content->split(QLatin1Char('\n'), Qt::SkipEmptyParts))
    {
        int close = line.indexOf(QStringLiteral("] "));
        if (close > 0 && line.startsWith(QLatin1Char('[')))
        {
            const QString level = line.mid(1, close - 1);
            const QString text = line.mid(close + 2);
            m_view->appendHtml(
                renderLine(*theme, level, QString(), text, QString(), QDateTime::currentMSecsSinceEpoch()));
        }
        else
        {
            m_view->appendHtml(renderLine(*theme, QStringLiteral("info"), QString(), line, QString(),
                                          QDateTime::currentMSecsSinceEpoch()));
        }
    }
}

void OutputViewPane::reloadFromLog()
{
    const WorkbenchThemeService *theme = m_workbench.themeManager();
    if (!theme)
        return;
    m_view->clear();
    for (const Message &m : m_workbench.log().all())
        m_view->appendHtml(renderLine(*theme, m.level, m.source, m.text, m.locator, m.ts));
}

void OutputViewPane::appendMessage(const QString &level, const QString &source, const QString &text,
                                   const QString &locator)
{
    const WorkbenchThemeService *theme = m_workbench.themeManager();
    if (!theme)
        return;
    m_view->appendHtml(renderLine(*theme, level, source, text, locator, QDateTime::currentMSecsSinceEpoch()));
}

void OutputViewPane::clearLog()
{
    // 清的是**共享消息流**，不是本视图的副本：问题/调试控制台看到的是同一份数据，
    // 各自留一份副本就会出现"输出清空了、问题里还挂着旧错误"的错位。
    m_workbench.log().clear();
    if (m_outputService)
        m_outputService->clearChannel(m_outputService->getActiveChannel());
    m_view->clear();
}

} // namespace nextpilot::plotscope::workbench
