#pragma once

#include "LuaEngine.h"
#include "workbench/common/editor/ResourceRef.h"

#include <QSet>
#include <QWidget>

class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace nextpilot::plotscope::commands {
class ICommandService;
}

namespace nextpilot::plotscope::script {

class LuaEditorWidget final : public QWidget
{
public:
    LuaEditorWidget(nextpilot::plotscope::commands::ICommandService &commands,
                    const nextpilot::plotscope::workbench::ResourceRef &ref, QWidget *parent = nullptr);

    bool save();
    bool dirty() const;
    void setDirtyCallback(std::function<void(bool)> callback) { m_dirtyCallback = std::move(callback); }
    const nextpilot::plotscope::workbench::ResourceRef &resource() const { return m_ref; }

private:
    void run();
    void runDebug();
    void toggleBreakpoint();
    void appendOutput(const QString &text);
    void setDebugButtons(bool paused);

    nextpilot::plotscope::workbench::ResourceRef m_ref;
    LuaEngine m_engine;
    QPlainTextEdit *m_source = nullptr;
    QLabel *m_output = nullptr;
    QPushButton *m_run = nullptr;
    QPushButton *m_debug = nullptr;
    QPushButton *m_continue = nullptr;
    QPushButton *m_step = nullptr;
    QPushButton *m_stop = nullptr;
    QPushButton *m_breakpoint = nullptr;
    QSet<int> m_breakpoints;
    bool m_dirty = false;
    std::function<void(bool)> m_dirtyCallback;
};

} // namespace nextpilot::plotscope::script
