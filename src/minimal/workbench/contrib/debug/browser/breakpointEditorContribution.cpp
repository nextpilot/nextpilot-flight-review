#include "breakpointEditorContribution.h"

#include "ScintillaEditorWidget.h"

#include "workbench/contrib/debug/common/debugModel.h"

#include "Scintilla.h"

namespace nextpilot::plotscope::workbench {

BreakpointEditorContribution::BreakpointEditorContribution(scintillaeditor::ScintillaEditorWidget *editor,
                                                           QObject *parent)
    : QObject(parent), m_editor(editor)
{
    // 断点栏点击由编辑器广播信号，本贡献订阅后增删断点（对位基准 onMouseDown 的挂载方向：
    // 编辑器不认识断点，贡献侧接线）。
    if (m_editor)
    {
        m_marginClickConnection =
            QObject::connect(m_editor, &scintillaeditor::ScintillaEditorWidget::marginClickedAt, this,
                             [this](int margin, int line0) { handleMarginClick(margin, line0); });
    }
}

BreakpointEditorContribution::~BreakpointEditorContribution()
{
    // 对位 Disposable：析构兜底走显式清理。
    dispose();
}

void BreakpointEditorContribution::dispose()
{
    // 对位 IEditorContribution.dispose（editorCommon.ts:587）：断开模型监听、清空
    // 断点/暂停行 marker（幂等）。
    QObject::disconnect(m_marginClickConnection);
    QObject::disconnect(m_breakpointsConnection);
    QObject::disconnect(m_debugLineConnection);
    if (m_editor)
    {
        m_editor->send(SCI_MARKERDELETEALL,
                       static_cast<unsigned int>(scintillaeditor::ScintillaEditorWidget::kBreakpointMarker), 0);
        m_editor->send(SCI_MARKERDELETEALL,
                       static_cast<unsigned int>(scintillaeditor::ScintillaEditorWidget::kDebugLineMarker), 0);
        m_editor = nullptr; // 置空宿主引用：二次调用（析构兜底）不触碰半析构编辑器
    }
    m_debug = nullptr;
}

void BreakpointEditorContribution::attach(IDebugService *debug)
{
    if (m_debug)
    {
        QObject::disconnect(m_breakpointsConnection);
        QObject::disconnect(m_debugLineConnection);
    }
    m_debug = debug;
    if (m_debug)
    {
        m_breakpointsConnection = QObject::connect(&m_debug->getModel(), &DebugModel::didChangeBreakpoints, this,
                                                   &BreakpointEditorContribution::refreshBreakpoints);
        m_debugLineConnection = QObject::connect(&m_debug->getModel(), &DebugModel::didChangeDebugLine, this,
                                                 &BreakpointEditorContribution::refreshDebugLine);
    }
    refreshBreakpoints();
    refreshDebugLine();
}

void BreakpointEditorContribution::refreshBreakpoints()
{
    // 对位 BreakpointEditorContribution.setDecorations()：从 DebugModel 取本 uri 断点画 marker。
    if (!m_editor)
        return;
    m_editor->send(SCI_MARKERDELETEALL,
                   static_cast<unsigned int>(scintillaeditor::ScintillaEditorWidget::kBreakpointMarker), 0);
    if (!m_debug)
        return;
    const auto bps = m_debug->getModel().getBreakpoints({m_editor->modelUri()});
    for (const auto &bp : bps)
    {
        const int scLine = bp.lineNumber - 1; // DebugModel 1 基 → Scintilla 0 基
        if (scLine >= 0)
            m_editor->send(SCI_MARKERADD, static_cast<unsigned int>(scLine),
                           static_cast<sptr_t>(scintillaeditor::ScintillaEditorWidget::kBreakpointMarker));
    }
}

void BreakpointEditorContribution::refreshDebugLine()
{
    // 对位 DebugEditorContribution 的 current-line decoration：
    // 暂停行状态在 DebugModel，按本 uri 取；Scintilla marker 用 0 基。
    if (!m_editor)
        return;
    m_editor->send(SCI_MARKERDELETEALL,
                   static_cast<unsigned int>(scintillaeditor::ScintillaEditorWidget::kDebugLineMarker), 0);
    if (!m_debug)
        return;
    const int line = m_debug->getModel().debugLine(m_editor->modelUri());
    if (line > 0)
        m_editor->send(SCI_MARKERADD, static_cast<unsigned int>(line - 1),
                       static_cast<sptr_t>(scintillaeditor::ScintillaEditorWidget::kDebugLineMarker));
}

bool BreakpointEditorContribution::handleMarginClick(int margin, int line0)
{
    if (margin != scintillaeditor::ScintillaEditorWidget::kBreakpointMargin)
        return false;
    // 对位 VSCode BreakpointEditorContribution.onMouseDown：点击 glyph margin 增删断点。
    // 断点状态归 DebugModel；Scintilla 给 0 基行，DebugModel 断点用 1 基。
    if (!m_debug || !m_editor)
        return true;
    const QString uri = m_editor->modelUri();
    const int line1 = line0 + 1;
    const auto existing = m_debug->getModel().getBreakpoints({uri, line1});
    if (!existing.isEmpty())
    {
        for (const Breakpoint &bp : existing)
            m_debug->removeBreakpoints(bp.id);
    }
    else if (m_debug->canSetBreakpointsIn(m_editor->hasModel()))
    {
        m_debug->addBreakpoints(uri, {line1});
    }
    return true;
}

} // namespace nextpilot::plotscope::workbench
