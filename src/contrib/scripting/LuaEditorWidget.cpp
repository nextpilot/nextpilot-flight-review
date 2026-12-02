#include "LuaEditorWidget.h"

#include "platform/commands/common/ICommandService.h"

#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextCursor>
#include <QVBoxLayout>

namespace nextpilot::plotscope::script {

LuaEditorWidget::LuaEditorWidget(nextpilot::plotscope::commands::ICommandService &commands,
                                 const nextpilot::plotscope::workbench::ResourceRef &ref, QWidget *parent)
    : QWidget(parent), m_ref(ref), m_engine(commands)
{
    auto *layout = new QVBoxLayout(this);
    m_source = new QPlainTextEdit(this);
    m_output = new QLabel(this);
    m_run = new QPushButton(QStringLiteral("运行"), this);
    m_debug = new QPushButton(QStringLiteral("调试"), this);
    m_continue = new QPushButton(QStringLiteral("继续"), this);
    m_step = new QPushButton(QStringLiteral("单步"), this);
    m_stop = new QPushButton(QStringLiteral("停止"), this);
    m_breakpoint = new QPushButton(QStringLiteral("断点"), this);
    auto *actions = new QHBoxLayout();
    actions->addWidget(m_run);
    actions->addWidget(m_debug);
    actions->addWidget(m_continue);
    actions->addWidget(m_step);
    actions->addWidget(m_stop);
    actions->addWidget(m_breakpoint);
    actions->addStretch(1);
    layout->addWidget(m_source, 1);
    layout->addLayout(actions);
    layout->addWidget(m_output);
    setDebugButtons(false);

    // print / app.log 输出到编辑器面板；运行期间追加而不是覆盖。
    m_engine.setOutputSink([this](const QString &text) { appendOutput(text); });

    QFile file(m_ref.uri);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        m_source->setPlainText(QString::fromUtf8(file.readAll()));

    connect(m_source, &QPlainTextEdit::textChanged, this, [this]() {
        if (!m_dirty)
        {
            m_dirty = true;
            if (m_dirtyCallback)
                m_dirtyCallback(true);
        }
    });
    connect(m_run, &QPushButton::clicked, this, [this]() { run(); });
    connect(m_debug, &QPushButton::clicked, this, [this]() { runDebug(); });
    connect(m_continue, &QPushButton::clicked, this, [this]() { m_engine.debugContinue(); });
    connect(m_step, &QPushButton::clicked, this, [this]() { m_engine.debugStepOver(); });
    connect(m_stop, &QPushButton::clicked, this, [this]() { m_engine.debugStop(); });
    connect(m_breakpoint, &QPushButton::clicked, this, [this]() { toggleBreakpoint(); });
}

bool LuaEditorWidget::save()
{
    QFile file(m_ref.uri);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    file.write(m_source->toPlainText().toUtf8());
    m_dirty = false;
    if (m_dirtyCallback)
        m_dirtyCallback(false);
    return true;
}

bool LuaEditorWidget::dirty() const { return m_dirty; }

void LuaEditorWidget::run()
{
    if (m_engine.debugPaused())
        return;
    m_output->clear();
    setDebugButtons(false);
    const auto result = m_engine.runString(m_source->toPlainText().toUtf8(), QStringLiteral("=%1").arg(m_ref.title));
    if (!result)
        appendOutput(QStringLiteral("%1: %2").arg(result.error().code, result.error().message));
    else
        appendOutput(QStringLiteral("ok"));
}

void LuaEditorWidget::runDebug()
{
    if (m_engine.debugPaused())
        return;
    m_output->clear();
    setDebugButtons(false);
    const auto result = m_engine.runStringDebug(
        m_source->toPlainText().toUtf8(), QStringLiteral("=%1").arg(m_ref.title), m_breakpoints,
        [this](const LuaEngine::DebugPause &pause) {
            appendOutput(QStringLiteral("暂停 line=%1 reason=%2").arg(pause.line).arg(pause.reason));
            for (auto it = pause.locals.begin(); it != pause.locals.end(); ++it)
                appendOutput(QStringLiteral("  %1 = %2").arg(it.key(), it.value().toString()));
            setDebugButtons(true);
        },
        true);
    setDebugButtons(false);
    if (!result)
        appendOutput(QStringLiteral("%1: %2").arg(result.error().code, result.error().message));
}

void LuaEditorWidget::toggleBreakpoint()
{
    const int line = m_source->textCursor().blockNumber() + 1;
    if (m_breakpoints.contains(line))
        m_breakpoints.remove(line);
    else
        m_breakpoints.insert(line);
    m_output->setText(QStringLiteral("断点行: %1").arg(line));
}

void LuaEditorWidget::appendOutput(const QString &text)
{
    const QString current = m_output->text();
    m_output->setText(current.isEmpty() ? text : current + QStringLiteral("\n") + text);
}

void LuaEditorWidget::setDebugButtons(bool paused)
{
    m_run->setEnabled(!paused);
    m_debug->setEnabled(!paused);
    m_continue->setEnabled(paused);
    m_step->setEnabled(paused);
    m_stop->setEnabled(paused);
}

} // namespace nextpilot::plotscope::script
