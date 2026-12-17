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

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/contrib/gotoSymbol/browser/referencesModel.h"

namespace nextpilot::plotscope::editor {

// 对位 symbolNavigation.ts :28 ISymbolNavigationService：服务契约面。
// revealNext 的 Promise<any> 以同步 bool 承载（对位是否成功推进），put 以 ReferencesModel
// 平铺承载（载体差异见文件头，同 put 实现）。
class ISymbolNavigationService
{
public:
    virtual ~ISymbolNavigationService() = default;
    virtual void reset() = 0;
    virtual void put(const ReferencesModel &model) = 0;
    virtual bool revealNext(scintillaeditor::ScintillaEditorWidget *source) = 0;
};

// 对位 :28 ISymbolNavigationService 的真实实现。
class SymbolNavigationService : public ISymbolNavigationService
{
public:
    static SymbolNavigationService &instance();

    // 对位 :40 reset / :50 put（>1 条才启用导航）/ :80 revealNext（游标 +1 wrap → reveal）。
    void reset() override;
    void put(const ReferencesModel &model) override;
    bool revealNext(scintillaeditor::ScintillaEditorWidget *source) override;

    // 载体差异 2：ctxHasSymbols 记账读取面。
    bool hasSymbols() const { return m_hasSymbols; }

private:
    SymbolNavigationService() = default;
    QList<OneReference> m_references; // 对位 _currentModel.references（平铺承载）
    int m_currentIdx = -1;
    bool m_hasSymbols = false;
};

// symbolNavigation.ts :184 EditorState（同名异义：editorState.ts :29 的 EditorState 是
// 状态快照，本类是编辑器集合变更跟踪器）——按一比一铁律换 namespace 承载，避免符号冲突。
// 对位：编辑器增删/光标/内容变更订阅 → onDidChange 事件；dispose 释放全部监听。
namespace symbolnavigation {

using EditorChangeEvent = foundation::Event<scintillaeditor::ScintillaEditorWidget *>;

class EditorState : public base::IDisposable
{
public:
    EditorState();
    ~EditorState() override;

    // 对位 :186 onDidChange: Event<{ editor }>：编辑器集合/内容变更通知。
    EditorChangeEvent onDidChange() const { return m_onDidChange.event(); }

    // 对位 :197 dispose：释放订阅与Emitter。
    void dispose() override;

    // 对位 :205-213 _onDidAddEditor/_onDidRemoveEditor：登记/移除单编辑器监听。
    void onDidAddEditor(scintillaeditor::ScintillaEditorWidget *editor);
    void onDidRemoveEditor(scintillaeditor::ScintillaEditorWidget *editor);

private:
    foundation::Emitter<scintillaeditor::ScintillaEditorWidget *> m_onDidChange;
    QList<scintillaeditor::ScintillaEditorWidget *> m_editors;
};

} // namespace symbolnavigation

} // namespace nextpilot::plotscope::editor
