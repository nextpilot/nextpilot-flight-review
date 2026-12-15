#pragma once

// linkedEditing.h —— 对位 VSCode `editor/contrib/linkedEditing/browser/linkedEditing.ts`
// （1.148.0）。
//
// 基准出处：LinkedEditingContribution（:67 ID 'editor.contrib.linkedEditing'，:250
// reinitialize、:300 updateRanges、:420 clearRanges、:446 handleChangedContentSize
// / :490 _onDidChangeModelContent 的区间同步算法）、LinkedEditingAction（:400
// 'editor.action.linkedEditing'，"Start Linked Editing"）、cancelLinkedEditingInput
// EditorCommand（:411）、_executeLinkedEditingProvider registerModelAndPositionCommand
// （:545）、CONTEXT_ONTYPE_RENAME_INPUT_VISIBLE（:49）、editorLinkedEditingBackground
// registerColor（:561），注册 :568-569。
//
// 载体差异（登记）：
//   1. 基准装饰面（IEditorDecorationsCollection + linked-editing 装饰类名 + 色表
//      editorLinkedEditingBackground）不承载——本仓编辑器无 decoration 收集面；
//      区间同步语义（打字回填所有联动区间）保留。
//   2. debounce（languageFeatureDebounce max 200ms）与事件订阅面（onDidChangeModel/
//      Configuration/ModelLanguage/Content 全套）不承载——单回调挂点已被占用的编辑器
//      无法多路订阅，触发收敛为命令/action 显式调用（updateRanges(true)）。
//   3. wordPattern：provider 返回正则串 + 语言配置回退（基准 ILanguageConfigurationService
//      getWordDefinition）；本仓语言配置服务无正则面——QRegularExpression('[_a-zA-Z]\\w*')
//      兜底承载（基准 editor.wordBasedSuggestions 词形默认语义同构）。
//   4. CONTEXT_ONTYPE_RENAME_INPUT_VISIBLE context key → contribution 内部 bool 记账
//      （onTypeRenameInputVisible()）。

#include <QList>
#include <QPair>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/editorCommon.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

// 对位 linkedEditing.ts :67 LinkedEditingContribution。
class LinkedEditingContribution final : public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.linkedEditing"; // 对位 :68

    explicit LinkedEditingContribution(scintillaeditor::ScintillaEditorWidget *editor);

    void dispose() override;

    // 对位 :69 static get。
    static LinkedEditingContribution *get(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :300 updateRanges（请求 provider 区间 + 建 reference 区间表）；返回是否命中。
    bool updateRanges(bool ignoreValidation = false);
    // 对位 :420 clearRanges（cancelLinkedEditingInput 路径）。
    void clearRanges();
    // 对位 :470 syncRanges：把首区间（reference）的文本变更回填到其余区间（基准
    // _onDidChangeModelContent 的 _doSyncRanges 算法——按 reference 区间替换差值平移其余区间）。
    void syncRanges();
    // 载体差异 4：CONTEXT_ONTYPE_RENAME_INPUT_VISIBLE 记账读取面。
    bool onTypeRenameInputVisible() const { return m_visible; }

    // 当前联动区间（1 基行列四元组；index 0 为 reference，对位 "_currentDecorations[0]"）。
    QList<QPair<int, int>> rangesAsBytePositions() const { return m_ranges; }

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    QList<QPair<int, int>> m_ranges; // 字节 [start,end) 区间，index 0 = reference
    bool m_visible = false;
    QString m_wordPattern; // 载体差异 3：provider wordPattern（空 = 未设置）
};

} // namespace nextpilot::plotscope::editor
