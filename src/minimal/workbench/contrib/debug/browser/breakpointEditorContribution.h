#pragma once

#include <QMetaObject>
#include <QObject>

#include "editor/common/editorCommon.h"

namespace nextpilot::plotscope::workbench {
class IDebugService;
class DebugModel;
} // namespace nextpilot::plotscope::workbench
namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::workbench {

// Scintilla marker 槽位：与折叠槽位（SC_MARKNUM_FOLDER* = 25..31）分离，用低编号。
// 对位基准 BreakpointEditorContribution 的 glyph decoration 承载（本仓走 Scintilla marker）。
inline constexpr int kBreakpointMarker = 0; // SC_MARK_CIRCLE
inline constexpr int kDebugLineMarker = 1;  // SC_MARK_ARROW / SC_MARK_BACKGROUND
inline constexpr int kBreakpointMargin = 2; // 行号(0) / 折叠(1) 之后

// 断点编辑器贡献：对位 VSCode
// `workbench/contrib/debug/browser/breakpointEditorContribution.ts` 的 BreakpointEditorContribution
// （1.148.0 :1184）。
//
// 断点状态唯一源是 DebugModel（对位基准）；本控制器只做三件事：
//   1. didChangeBreakpoints/didChangeDebugLine → 重画 marker（对位 setDecorations）；
//   2. glyph margin 点击 → 增删断点（对位 onMouseDown，Scintilla 给 0 基行、DebugModel 1 基）；
//   3. 暂停行 current-line decoration（对位 DebugEditorContribution 聚合于此统一承载）。
class BreakpointEditorContribution final : public QObject, public editor::IEditorContribution
{
    Q_OBJECT

public:
    explicit BreakpointEditorContribution(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);
    ~BreakpointEditorContribution() override;
    // 对位 IEditorContribution.dispose（editorCommon.ts:587）：断开模型监听、清空 marker。
    void dispose() override;

    // 注入 IDebugService（对位基准依赖注入）；切换时重挂监听并立即重画。
    void attach(IDebugService *debug);

    // 对位 setDecorations()：从 DebugModel 取本 uri 断点画 marker。
    void refreshBreakpoints();

    // 对位 current-line decoration：按本 uri 取暂停行画 marker。
    void refreshDebugLine();

    // glyph margin 点击（对位 onMouseDown）：margin 为断点栏时增删断点，返回是否已消费。
    bool handleMarginClick(int margin, int line0);

private:
    scintillaeditor::ScintillaEditorWidget *m_editor;
    IDebugService *m_debug = nullptr;
    QMetaObject::Connection m_breakpointsConnection;
    QMetaObject::Connection m_debugLineConnection;
};

} // namespace nextpilot::plotscope::workbench
