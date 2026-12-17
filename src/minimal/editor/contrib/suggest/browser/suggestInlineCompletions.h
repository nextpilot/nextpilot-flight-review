#pragma once

// suggestInlineCompletions.h —— 对位 VSCode
// `editor/contrib/suggest/browser/suggestInlineCompletions.ts`（1.148.0）。
//
// 基准出处：suggestInlineCompletions.ts :26 SuggestInlineCompletion（InlineCompletion 实现）、
// :35 InlineCompletionResults（canBeReused 复用判定 + items 分割：memory 选中项切前半、
// resolve 前 5 条）、:81 SuggestInlineCompletions（:96 register '*' + :102
// provideInlineCompletions——selectedSuggestionInfo 早退 / quickSuggestions 配置门 /
// token 类型门 / 词或触发字符准入 / 词尾准出 / lastResult 复用 refilter /
// needsClipboard 读剪贴板）、:237 _getTriggerCharacterInfo、:247 registerEditorFeature。
//
// 载体差异（登记）：
//   1. RefCountedDisposable → 显式生命周期（lastResult 值替换承载）。
//   2. quickSuggestions/tokenType 配置门（EditorOption.quickSuggestions）→
//      展参 quickSuggestions 开关承载（token 类型门收敛为词准入面）。
//   3. resolve 前 5 条（异步补全）→ 空承载（同步 provider 契约，同 suggest 差异 1）。
//   4. registerEditorFeature → inlineCompletionsProviderRegistry 注册（构造即登记，
//      对位 :96 '*' 全语言）。

#include <QList>

#include "editor/common/core/editOperation.h"
#include "editor/common/languages/languageProviders.h"
#include "editor/contrib/suggest/browser/completionModel.h"
#include "editor/contrib/suggest/browser/suggestMemory.h"

#include <memory>

namespace nextpilot::plotscope::editor {

// 对位 suggestInlineCompletions.ts :28 SuggestInlineCompletion implements InlineCompletion。
// 基准 ctor 只读字段逐一对位；insertText 的 string|{snippet} 二态由 QString + isSnippet
// 承载（同 languages.h InlineCompletion 先例），command/gutterMenuLinkAction → Command。
class SuggestInlineCompletion
{
public:
    SuggestInlineCompletion(const core::IRange &range, const QString &insertText, const QString &filterText)
        : m_range(range), m_insertText(insertText), m_filterText(filterText)
    {
    }

    bool doNotLog() const { return true; } // 对位 readonly doNotLog = true
    const core::IRange &range() const { return m_range; }
    const QString &insertText() const { return m_insertText; }
    const QString &filterText() const { return m_filterText; }
    const QList<core::ISingleEditOperation> &additionalTextEdits() const { return m_additionalTextEdits; }
    const QString &commandId() const { return m_commandId; }
    const QString &gutterMenuLinkCommandId() const { return m_gutterMenuLinkCommandId; }
    const CompletionItem *completion() const { return m_completion; }

    void setAdditionalTextEdits(const QList<core::ISingleEditOperation> &edits) { m_additionalTextEdits = edits; }
    void setCommandId(const QString &id) { m_commandId = id; }
    void setGutterMenuLinkCommandId(const QString &id) { m_gutterMenuLinkCommandId = id; }
    void setCompletion(const CompletionItem *item) { m_completion = item; }

private:
    core::IRange m_range;                                    // 对位 range: IRange
    QString m_insertText;                                    // 对位 insertText: string | { snippet }
    QString m_filterText;                                    // 对位 filterText
    QList<core::ISingleEditOperation> m_additionalTextEdits; // 对位 additionalTextEdits?（空 = undefined）
    QString m_commandId;                                     // 对位 command?: Command → id 承载
    QString m_gutterMenuLinkCommandId;                       // 对位 gutterMenuLinkAction?: Command → id 承载
    const CompletionItem *m_completion = nullptr;            // 对位 completion: CompletionItem
};

// 对位 :35 InlineCompletionResults（model/line/word + completionModel 承载）。
class InlineCompletionResults
{
public:
    InlineCompletionResults(CompletionItemModel completions, int line, const QString &word, int wordStartColumn,
                            int wordEndColumn);

    // 对位 :47 canBeReused：同词延长（startColumn 相等 + endColumn 增长）且结果完整。
    bool canBeReused(int line, int wordStartColumn, int wordEndColumn, bool isIncomplete) const;

    CompletionModel &completionModel() { return m_completionModel; }
    const CompletionItemModel &completions() const { return m_completions; }
    int line() const { return m_line; }
    const QString &word() const { return m_word; }
    int wordEndColumn() const { return m_wordEndColumn; }

private:
    CompletionItemModel m_completions;
    CompletionModel m_completionModel;
    int m_line = 0;
    QString m_word;
    int m_wordStartColumn = 0;
    int m_wordEndColumn = 0;
};

// 对位 :81 SuggestInlineCompletions（InlineCompletionsProvider 实现）。
class SuggestInlineCompletions final : public InlineCompletionsProvider
{
public:
    SuggestInlineCompletions();

    // 对位 :96 register '*'：构造即登记（registerEditorFeature 对位）。
    // 构造后由单元装配面调用（同 formatting 先例：注册器形态）。
    void registerSelf();

    InlineCompletions provideInlineCompletions(const OutlineTarget &target, int line1, int column1,
                                               const InlineCompletionContext &context) override;
    void disposeInlineCompletions(const InlineCompletions &completions) override;

    // 对位 :237 _getTriggerCharacterInfo：光标前一字符命中的 provider 集。
    struct TriggerCharacterInfo
    {
        QString ch;
        QList<CompletionItemProvider *> providers;
    };
    static bool getTriggerCharacterInfo(const OutlineTarget &target, int line1, int column1, TriggerCharacterInfo &out);

    // 对位 :47 items：memory 选中项切前半 + score 无命中跳过 + range/insertText 承载。
    static QList<InlineCompletion> itemsOf(InlineCompletionResults &results, SuggestMemoryService *memory,
                                           int characterCountDelta);

private:
    std::unique_ptr<InlineCompletionResults> m_lastResult; // 对位 _lastResult（载体差异 1）
};

} // namespace nextpilot::plotscope::editor
