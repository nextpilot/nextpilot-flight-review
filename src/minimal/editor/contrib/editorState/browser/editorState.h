#pragma once

// editorState.h —— 对位 VSCode `editor/contrib/editorState/browser/editorState.ts`
// + `keybindingCancellation.ts`（1.148.0）。
//
// 基准出处：editorState.ts :16 CodeEditorStateFlag（Value/Selection/Position/Scroll）、
// :29 EditorState（构造按 flag 捕获、:92 _equals、:120 validate）、:130
// EditorStateCancellationTokenSource；keybindingCancellation.ts :31 IEditorCancellationTokens、
// :43 服务实现（WeakMap<editor,{key,tokens}> 记账）、:104
// EditorKeybindingCancellationTokenSource、:117 editor.cancelOperation EditorCommand。
//
// 载体差异（登记）：
//   1. 基准 EditorStateCancellationTokenSource 订阅编辑器四类事件即时取消；本仓 editor
//      事件面仅有 selectionChanged/contentChanged 挂点（ScintillaEditorWidget 回调注入），
//      订阅面不齐——取消语义收敛为 EditorCancellationTokens.cancel(editor) 显式调用
//      （对位 editor.cancelOperation ESC 命令路径）+ validate() 轮询等价。
//   2. ctxCancellableOperation context key → EditorCancellationTokens 内部 bool 记账
//      （cancellableOperation()），呈现面由状态栏承载（workbench 装配，载体差异）。
//   3. modelVersionId：基准 `uri#versionId` 字符串；本仓编辑器无直读版本面——以
//      `uri#len:lines:modify` 指纹承载（内容变化必改其一，validate 语义等价）。

#include "base/common/cancellation.h"

#include <QHash>
#include <QPair>
#include <QString>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

class QObject;

namespace nextpilot::plotscope::editor {

// 对位 editorState.ts :16 CodeEditorStateFlag（位标志，值域逐字）。
enum CodeEditorStateFlag
{
    Value = 1,
    Selection = 2,
    Position = 4,
    Scroll = 8,
};

// 对位 editorState.ts :29 EditorState：按 flags 捕获编辑器状态，validate 校验是否漂移。
class EditorState
{
public:
    explicit EditorState(scintillaeditor::ScintillaEditorWidget *editor, int flags);

    // 对位 :120 validate(editor)：与当前状态按 flags 逐项比对。
    bool validate(scintillaeditor::ScintillaEditorWidget *editor) const;

    // 对位私有 _equals（:92）：同类比对。
    bool equals(const EditorState &other) const;

private:
    int m_flags = 0;
    QString m_modelVersionId; // 对位 modelVersionId（`uri#versionId`，载体差异 3）
    bool m_hasPosition = false;
    int m_positionLine1 = 0;
    int m_positionColumn1 = 0;
    bool m_hasSelection = false;
    int m_selStartLine1 = 0;
    int m_selStartColumn1 = 0;
    int m_selEndLine1 = 0;
    int m_selEndColumn1 = 0;
    long m_scrollLeft = -1; // 对位 scrollLeft/scrollTop（-1 = 未捕获）
    long m_scrollTop = -1;
};

// 对位 keybindingCancellation.ts :31 IEditorCancellationTokens：编辑器维度取消记账。
class EditorCancellationTokens
{
public:
    static EditorCancellationTokens &instance();

    // 对位 add(editor, cts)：入栈并返回序号（载体差异：基准返回 removeFn 闭包，
    // C++ 以 id + remove() 承载；所有权归调用方，服务只存裸指针）。
    int add(scintillaeditor::ScintillaEditorWidget *editor, foundation::CancellationTokenSource *cts);
    // 对位 remove w/o cancellation（add 返回闭包的去登记语义）。
    void remove(scintillaeditor::ScintillaEditorWidget *editor, int id);
    // 对位 cancel(editor)：弹出栈顶并取消。
    void cancel(scintillaeditor::ScintillaEditorWidget *editor);
    // 载体差异 2：ctxCancellableOperation 记账读取面。
    bool cancellableOperation(scintillaeditor::ScintillaEditorWidget *editor) const;

private:
    EditorCancellationTokens() = default;
    struct EditorTokens
    {
        QList<QPair<int, foundation::CancellationTokenSource *>> tokens; // (id, cts) 栈序
    };
    QHash<scintillaeditor::ScintillaEditorWidget *, EditorTokens> m_tokens;
};

// 对位 keybindingCancellation.ts :104 EditorKeybindingCancellationTokenSource：
// 构造即向 EditorCancellationTokens 登记，析构去登记。载体差异：基准继承
// CancellationTokenSource（C++ 基类 final）——组合承载 + token()/cancel() 委托面。
class EditorKeybindingCancellationTokenSource
{
public:
    explicit EditorKeybindingCancellationTokenSource(scintillaeditor::ScintillaEditorWidget *editor);
    ~EditorKeybindingCancellationTokenSource();

    foundation::CancellationTokenSource &source() { return m_source; }
    const foundation::CancellationTokenSource &source() const { return m_source; }

private:
    foundation::CancellationTokenSource m_source;
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    int m_registrationId = 0;
};

// 对位 editorState.ts:92 EditorStateCancellationTokenSource extends
// EditorKeybindingCancellationTokenSource：按 flags 订阅编辑器四类变化即时取消（本仓事件面
// 不齐，收敛为构造时捕获 EditorState + validate 轮询，登记差异同文件头注 1）。
// 真继承 EditorKeybindingCancellationTokenSource（对位基准 extends 链）。
class EditorStateCancellationTokenSource : public EditorKeybindingCancellationTokenSource
{
public:
    explicit EditorStateCancellationTokenSource(scintillaeditor::ScintillaEditorWidget *editor, int flags);
};

// 对位 editorState.ts:131 TextModelCancellationTokenSource extends CancellationTokenSource：
// 订阅文本模型内容变化取消。载体差异：本仓 foundation::CancellationTokenSource 为 final，
// 无法继承——以组合承载 + source()/cancel() 委托面（同 EditorKeybindingCancellationTokenSource）。
class TextModelCancellationTokenSource
{
public:
    explicit TextModelCancellationTokenSource(QObject *model = nullptr);
    foundation::CancellationTokenSource &source() { return m_source; }
    const foundation::CancellationTokenSource &source() const { return m_source; }
    void cancel() { m_source.cancel(); }

private:
    foundation::CancellationTokenSource m_source;
    QObject *m_model = nullptr;
};

} // namespace nextpilot::plotscope::editor
