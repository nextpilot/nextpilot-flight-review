#pragma once

// suggest.h —— 对位 VSCode `editor/contrib/suggest/browser/suggest.ts`（1.148.0）。
//
// 基准出处：suggest.ts :32 Context（visible/multipleDetails/hasFocusedSuggestion context
// keys）、:47 CompletionItem（:63 invalidate/resolve 面、:110 比较器面）、:165
// SnippetSortOrder、:169 CompletionOptions（triggerKind/triggerCharacter/contextFilter）、
// :205 CompletionItemModel、:210 provideSuggestionItems（provider 逐个收集 + word 默认
// replaceRange + duration 记账）、suggestWidgetStatusbarMenu（:45）。
//
// 载体差异（登记）：
//   1. CompletionItem 的 resolution 面（resolveCompletionItem 延迟补全 + invalidate）
//      不承载（同步 provider 契约，登记 gap）。
//   2. StopWatch duration 记账与 telemetry 面不承载（载体 gap）。
//   3. suggestInlineCompletions.ts → 同目录 suggestInlineCompletions.{h,cpp} 独立承载
//      （E1-C2 gap 清理补录，InlineCompletionsProvider 契约见 languageProviders.h）。

#include <QList>
#include <QString>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

// 对位 suggest.ts :165 SnippetSortOrder。
enum class SnippetSortOrder
{
    Top,
    Inline,
    Bottom,
};

// 对位 suggest.ts :169 CompletionOptions。
struct CompletionOptions
{
    CompletionTriggerKind triggerKind = CompletionTriggerKind::Invoke;
    QString triggerCharacter;
    QString contextFilter; // 对位 contextFilter?: (item) => bool → kind 值串过滤（空 = 不限）
    SnippetSortOrder snippetSortOrder = SnippetSortOrder::Inline;
};

// 对位 suggest.ts :205 CompletionItemModel（items + word 区间承载）。
struct CompletionItemModel
{
    QList<CompletionItem> items;
    Range defaultRange; // 对位 :227 defaultReplaceRange（word 区间或光标单点）
};

// 对位 suggest.ts :210 provideSuggestionItems：provider 全量收集（word 默认 replaceRange、
// contextFilter 过滤、snippetSortOrder 排序面由 completionModel 承载）。
bool provideSuggestionItems(scintillaeditor::ScintillaEditorWidget *editor, int line1, int column1,
                            const CompletionOptions &options, CompletionItemModel &out);

} // namespace nextpilot::plotscope::editor
