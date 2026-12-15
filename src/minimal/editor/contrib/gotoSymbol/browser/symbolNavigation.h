#pragma once

// symbolNavigation.h —— 对位 VSCode
// `editor/contrib/gotoSymbol/browser/symbolNavigation.ts`（1.148.0）。
//
// 基准出处：ctxHasSymbols（:20 RawContextKey 'haveSymbolNavigationLinks'）、
// ISymbolNavigationService（:26 reset/put/revealNext）、SymbolNavigationService
// （:35 实现：references 记账 + :80 revealNext 游标推进 + _showMessage 状态提示）、
// editor.gotoNextSymbolFromResult EditorCommand（:155）与
// editor.gotoNextSymbolFromResult.cancel（:169）。
//
// 载体差异（登记）：
//   1. EditorState 漂移自动 reset 的 onDidChange 订阅（:60-90 editorState.onDidChange）
//      不承载（编辑器事件面收敛，同 editorState 差异 1）——reset 由调用方/命令显式触发。
//   2. _showMessage 的 notificationService.status 状态提示 → notifyStatusChanged 承载
//      （编辑器状态栏消息面）。
//   3. openCodeEditor 跨文档（:100-115）不承载——reveal 仅在当前编辑器（单文档承载，
//      跨文档解析面 gap 同 rename 差异 4）。

#include <QList>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/contrib/gotoSymbol/browser/referencesModel.h"

namespace nextpilot::plotscope::editor {

// 对位 :26 ISymbolNavigationService。
class SymbolNavigationService
{
public:
    static SymbolNavigationService &instance();

    // 对位 :40 reset。
    void reset();
    // 对位 :50 put(anchor)：引用表登记（>1 条才启用导航；单条 reset，基准 :55-60）。
    void put(const ReferencesModel &model);
    // 对位 :80 revealNext(source)：游标 +1（wrap）→ reveal。
    bool revealNext(scintillaeditor::ScintillaEditorWidget *source);
    // 载体差异 2：ctxHasSymbols 记账读取面。
    bool hasSymbols() const { return m_hasSymbols; }

private:
    SymbolNavigationService() = default;
    QList<OneReference> m_references; // 对位 _currentModel.references（平铺承载）
    int m_currentIdx = -1;
    bool m_hasSymbols = false;
};

} // namespace nextpilot::plotscope::editor
