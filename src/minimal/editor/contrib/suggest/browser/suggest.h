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
//      （InlineCompletionsProvider 契约见 languageProviders.h）。

#include <QList>
#include <QString>

#include <functional>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

// suggest.ts 的域内类型与 languages 同名类型（CompletionItem/SuggestController）语义不同，
// 按用户铁律「重名换 namespace」落入 suggest namespace。
namespace suggest {

// 对位 suggest.ts:47 CompletionItem：suggest 域的补全项包装（位置 + completion + 排序打分面）。
// 与 languages::CompletionItem（纯 completion 数据）同名不同语义。
class CompletionItem
{
public:
    core::Position position; // :79 edit position
    QString textLabel;       // :52 文本标签
    QString labelLow;        // :55 小写标签（perf）
    QString sortTextLow;     // :56
    QString filterTextLow;   // :57
    bool isInvalid = false;  // :60
    int score = 0;           // :63 FuzzyScore.Default
    int distance = 0;        // :64
    int idx = -1;            // :65
    QString word;            // :66
};

// 对位 suggest.ts:430 interface SuggestController extends IEditorContribution：suggest widget
// 对控制器的最小依赖面（triggerSuggest）。与 suggestController.h 的 class 同名不同语义。
class SuggestController
{
public:
    virtual ~SuggestController() = default;
    virtual void triggerSuggest(bool auto_ = false) = 0;
};

} // namespace suggest

// 对位 suggest.ts:194 CompletionDurationEntry：单个 provider 的补全耗时记账。
struct CompletionDurationEntry
{
    QString providerName;
    int elapsedProvider = 0;
    int elapsedOverall = 0;
};

// 对位 suggest.ts:200 CompletionDurations：整体耗时 + 逐 provider 条目。
struct CompletionDurations
{
    QList<CompletionDurationEntry> entries;
    int elapsed = 0;
};

// 对位 suggest.ts:380 Comparator<T>：(a, b) => number 比较器签名（type alias，对位守卫不计数）。
template <typename T> using Comparator = std::function<int(const T &, const T &)>;

// 对位 suggest.ts:440 ISuggestItemPreselector：补全项预选器（priority + select）。
struct ISuggestItemPreselector
{
    int priority = 0; // 高优先级先被询问
    // 对位 :select(model, pos, items) => number | -1；C++ 以回调承载，-1 表示放弃。
    std::function<int(const QString &, const core::Position &, const QList<suggest::CompletionItem> &)> select;
};

// 对位 suggest.ts:454 QuickSuggestionsOptions（abstract，静态判据）：quick suggestions 配置面。
class QuickSuggestionsOptions
{
public:
    // 对位 :isAllOff：other/comments/strings 全 off。config 以三值字符串承载。
    static bool isAllOff(const QString &other, const QString &comments, const QString &strings);
    static bool isAllOn(const QString &other, const QString &comments, const QString &strings);
};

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
    core::IRange defaultRange; // 对位 :227 defaultReplaceRange（word 区间或光标单点）
};

// 对位 suggest.ts :210 provideSuggestionItems：provider 全量收集（word 默认 replaceRange、
// contextFilter 过滤、snippetSortOrder 排序面由 completionModel 承载）。
bool provideSuggestionItems(scintillaeditor::ScintillaEditorWidget *editor, int line1, int column1,
                            const CompletionOptions &options, CompletionItemModel &out);

} // namespace nextpilot::plotscope::editor
