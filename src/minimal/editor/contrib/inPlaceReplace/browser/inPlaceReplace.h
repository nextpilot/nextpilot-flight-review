#pragma once

// inPlaceReplace.h —— 对位 VSCode `editor/contrib/inPlaceReplace/browser/inPlaceReplace.ts`
// （1.148.0，186 行）+ inPlaceReplaceCommand.ts（48 行）：值集原位替换。
//
// 基准出处：InPlaceReplaceController（:27 ID 'editor.contrib.inPlaceReplaceController'，
// Lazy 注册 :182）、run(:41-100)：单行选区校验（:52-56）→ EditorState 校验 →
// editorWorkerService.navigateValueSet（:66）→ 结果替换 + 装饰 350ms 后清除（:93-97）；
// InPlaceReplaceUp（:102 'editor.action.inPlaceReplace.up' Ctrl+Shift+,，previous）/
// InPlaceReplaceDown（:122 'editor.action.inPlaceReplace.down' Ctrl+Shift+.,，next）。
//
// 载体差异（登记）：
//   1. editorWorkerService.navigateValueSet（worker RPC）→ 本地 computeValueSet 承载：
//      选区文本/词文本 数字 ±1（对位 editorSimpleWorker 数值分支），否则全文大小写
//      不敏感查找上一/下一处出现文本（对位 _navigateValueSet 正则出现序语义）。
//   2. CancelablePromise 请求 + EditorState(Value|Position) 校验（:63/:76）→ 同步本地
//      承载（无异步窗口期，状态校验天然满足）。
//   3. InPlaceReplaceCommand（getEditOperations + computeCursorState 反推 :22-45）→
//      直改承载：空选区光标 min(positionColumn, 替换末列)（:38-41），非空选区收窄至
//      新文本（:30-36）。
//   4. valueSetReplacement 装饰（css className，:36）→ indicator 槽 12 短时高亮（350ms
//      对位 :94 timeout(350)）。
//   5. 多选区（单选区承载）+ IInplaceReplaceSupportResult range/value 结构以
//      Result{range,value} 本地 struct 承载。

#include <QObject>
#include <QTimer>

#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

namespace nextpilot::plotscope::editor {

// 对位 InPlaceReplaceController（inPlaceReplace.ts:27）。
class InPlaceReplaceController final : public QObject, public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.inPlaceReplaceController";          // 对位 :29
    static InPlaceReplaceController *get(scintillaeditor::ScintillaEditorWidget *editor); // 对位 :31

    explicit InPlaceReplaceController(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);

    void dispose() override;

    void run(bool up); // 对位 :41 run(source, up)（source 串不承载，头注同 bracketMatching 9）

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    QTimer m_decorationsRemover; // 载体差异 4：timeout(350) → QTimer 单发
};

} // namespace nextpilot::plotscope::editor
