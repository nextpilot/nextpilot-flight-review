#include "repl.h"

#include "workbench.h"
#include "log/common/logService.h"
#include "workbenchThemeService.h"

#include <QAction>
#include <QDateTime>
#include <QFont>
#include <QPlainTextEdit>
#include <QVBoxLayout>

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::log::Message;
using nextpilot::plotscope::workbench::Workbench;

// 视图工厂（导出）：工作台装配经 registerViewProvider 注册（owner core.workbench）。
QWidget *createReplView(Workbench &workbench, commands::ICommandService &, QWidget *parent)
{
    return new Repl(workbench, parent);
}

Repl::Repl(Workbench &workbench, QWidget *parent) : QWidget(parent), m_workbench(workbench)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 4, 6, 4);
    layout->setSpacing(4);

    // 清空对位 VSCode `workbench.debug.console.clearConsole`：挂视图标题栏右侧
    // （view/title），内容区不再单独占一条工具条。
    auto *clearAction =
        new QAction(WorkbenchThemeService::iconFor({QStringLiteral("trash")}), QStringLiteral("清空调试控制台"), this);
    clearAction->setToolTip(QStringLiteral("清空调试事件（共享消息流同步清空）"));
    connect(clearAction, &QAction::triggered, this, &Repl::clearConsole);
    workbench.addViewTitleAction(QStringLiteral("workbench.panel.repl"), clearAction);

    m_view = new QPlainTextEdit(this);
    m_view->setReadOnly(true);
    m_view->setUndoRedoEnabled(false);
    m_view->setMaximumBlockCount(log::LogService::kMaxMessages);
    QFont mono(QStringLiteral("monospace"));
    mono.setStyleHint(QFont::TypeWriter);
    m_view->setFont(mono);
    layout->addWidget(m_view, 1);

    // 对位 VSCode ReplView：视图订阅 ReplModel.onDidChangeElements 重绘，
    // 模型是元素状态唯一源，视图不自行持有文本副本。
    connect(&m_model, &ReplModel::onDidChangeElements, this, [this](int) { renderModel(); });

    // 增量渲染：与输出/问题面板订阅同一条 messageAppended 信号，debug 级进模型。
    connect(&m_workbench, &Workbench::messageAppended, this,
            [this](const QString &level, const QString &source, const QString &text, const QString &locator) {
                appendMessage(level, source, text, locator);
            });

    reloadFromLog();
    if (m_view->document()->isEmpty())
        m_view->setPlainText(QStringLiteral("-- 调试控制台：显示断点暂停/单步/结束事件；"
                                            "表达式求值由宿主扩展提供。"));
}

void Repl::reloadFromLog()
{
    m_model.removeReplExpressions();
    for (const Message &m : m_workbench.log().all())
    {
        if (m.level != QStringLiteral("debug"))
            continue;
        INewReplElementData data;
        data.output = m.text;
        data.sev = foundation::severityFromValue(m.level);
        if (!m.locator.isEmpty())
        {
            IReplElementSource source;
            source.uri = m.locator;
            data.source = source;
        }
        m_model.appendToRepl(data);
    }
}

void Repl::appendMessage(const QString &level, const QString &source, const QString &text, const QString &locator)
{
    Q_UNUSED(source);
    if (level != QStringLiteral("debug"))
        return;
    INewReplElementData data;
    data.output = text;
    data.sev = foundation::severityFromValue(level);
    if (!locator.isEmpty())
    {
        IReplElementSource src;
        src.uri = locator;
        data.source = src;
    }
    m_model.appendToRepl(data); // 触发 onDidChangeElements → renderModel
}

void Repl::renderModel()
{
    m_view->clear();
    const WorkbenchThemeService *theme = m_workbench.themeManager();
    const QString color = theme ? theme->color(QStringLiteral("disabledForeground")).name() : QStringLiteral("#888888");
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    for (const IReplElement &element : m_model.getReplElements())
    {
        if (element.kind != ReplElementKind::Output && element.kind != ReplElementKind::Variable)
            continue; // 输入/结果占位元素不渲染（本仓无求值后端）
        QString line =
            QStringLiteral("<span style=\"color:%1\">[%2]</span> %3").arg(color, stamp, element.value.toHtmlEscaped());
        if (element.count > 1)
            line += QStringLiteral(" (x%1)").arg(element.count); // 对位折叠计数 badge
        m_view->appendHtml(line);
        if (element.source && !element.source->uri.isEmpty())
            m_view->appendPlainText(QStringLiteral("    %1").arg(element.source->uri));
    }
}

void Repl::clearConsole()
{
    m_workbench.log().clear();
    m_model.removeReplExpressions();
    m_view->clear();
}

} // namespace nextpilot::plotscope::workbench
