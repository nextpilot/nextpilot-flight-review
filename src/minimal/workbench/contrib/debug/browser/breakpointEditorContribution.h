#pragma once

#include <QMetaObject>
#include <QObject>
#include <QStringList>

#include <memory>

#include "base/common/lifecycle.h"
#include "editor/common/editorCommon.h"

namespace nextpilot::plotscope::workbench {
class IDebugService;
class DebugModel;
} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::editor {
class ICodeEditor;
class IEditorMouseEvent;
} // namespace nextpilot::plotscope::editor

namespace nextpilot::plotscope::workbench {

// 断点/暂停行一律经 ICodeEditor 契约装饰面投放（deltaDecorations），不直连承载内核消息。

// 断点编辑器贡献：对位 VSCode
// `workbench/contrib/debug/browser/breakpointEditorContribution.ts` 的 BreakpointEditorContribution
// （1.148.0 :1184）。
//
// 断点状态唯一源是 DebugModel（对位基准）；本控制器只做三件事：
//   1. didChangeBreakpoints/didChangeDebugLine → 重画装饰（对位 setDecorations）；
//   2. 鼠标按下（订阅 ICodeEditor.onMouseDown）→ glyph margin 处增删断点（对位 onMouseDown，
//      契约事件给 1 基行号，与 DebugModel 一致）；
//   3. 暂停行 current-line decoration（对位 DebugEditorContribution 聚合于此统一承载）。
class BreakpointEditorContribution final : public QObject, public editor::IEditorContribution
{
    Q_OBJECT

public:
    explicit BreakpointEditorContribution(editor::ICodeEditor *editor, QObject *parent = nullptr);
    ~BreakpointEditorContribution() override;
    // 对位 IEditorContribution.dispose（editorCommon.ts:587）：断开模型监听、清空两个装饰集合。
    void dispose() override;

    // 注入 IDebugService（对位基准依赖注入）；切换时重挂监听并立即重画。
    void attach(IDebugService *debug);

    // 对位 setDecorations()：从 DebugModel 取本 uri 断点投放 glyph 装饰。
    void refreshBreakpoints();

    // 对位 current-line decoration：按本 uri 取暂停行投放整行 + glyph 装饰。
    void refreshDebugLine();

    // 鼠标按下（对位 onMouseDown）：target 为 glyph margin 时增删断点，返回是否已消费。
    bool handleMouseDown(const editor::IEditorMouseEvent &event);

private:
    // 对位 _breakpointDecorations / DebugEditorContribution.oldDecorations：
    // 维护契约装饰 id，经 ICodeEditor.deltaDecorations 投放（不依赖具体编辑器）。
    QStringList m_breakpointDecorationIds;
    QStringList m_currentLineDecorationIds;
    editor::ICodeEditor *m_editor = nullptr;
    IDebugService *m_debug = nullptr;
    base::DisposableStore m_disposables; // onMouseDown 订阅生命周期
    QMetaObject::Connection m_breakpointsConnection;
    QMetaObject::Connection m_debugLineConnection;
};

} // namespace nextpilot::plotscope::workbench
