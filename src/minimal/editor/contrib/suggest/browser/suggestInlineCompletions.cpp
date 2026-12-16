#include "editor/contrib/suggest/browser/suggestInlineCompletions.h"

namespace nextpilot::plotscope::editor {

namespace {

// 词字符判定（对位 model word 定义，Scintilla WORDCHARIBUTES 同面）。
bool isWordChar(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_');
}

// 1 基行列 → source 字节偏移（载体：Scintilla 位置即字节偏移，UTF-8 列面由
// OutlineTarget.source 承载）。
int offsetOfLineColumn(const QByteArray &source, int line1, int column1)
{
    int line = 1;
    int col = 1;
    const int n = source.size();
    for (int i = 0; i < n; ++i)
    {
        if (line == line1 && col == column1)
            return i;
        if (source.at(i) == '\n')
        {
            ++line;
            col = 1;
        }
        else
        {
            ++col;
        }
    }
    return n;
}

// 行列（1 基）→ source 偏移（同上，供 range 承载）。
void lineColumnOfOffset(const QByteArray &source, int offset, int &line1, int &column1)
{
    line1 = 1;
    column1 = 1;
    const int n = qMin(offset, source.size());
    for (int i = 0; i < n; ++i)
    {
        if (source.at(i) == '\n')
        {
            ++line1;
            column1 = 1;
        }
        else
        {
            ++column1;
        }
    }
}

// 对位 suggest.ts :210-280 收集循环（OutlineTarget 纯文本承载形态）：
// providers orderedFor → provideCompletionItems → 默认 replaceRange 回填。
CompletionItemModel collectSuggestions(const OutlineTarget &target, int line1, int column1,
                                       const CompletionContext &context)
{
    CompletionItemModel out;
    // 默认 replaceRange（对位 :226-228 word 区间；纯文本承载：光标前词起止）。
    const int offset = offsetOfLineColumn(target.source, line1, column1);
    int wordStart = offset;
    while (wordStart > 0 && isWordChar(QChar(target.source.at(wordStart - 1))))
        --wordStart;
    if (wordStart < offset)
    {
        int sl = 0;
        int sc = 0;
        lineColumnOfOffset(target.source, wordStart, sl, sc);
        out.defaultRange = Range{sl, sc + 1, line1, column1};
    }
    else
    {
        out.defaultRange = Range{line1, column1, line1, column1};
    }
    const QList<CompletionItemProvider *> providers =
        completionItemProviderRegistry().orderedFor(target.languageId);
    for (CompletionItemProvider *provider : providers)
    {
        // 基准 provider 调用行列 1 基（languages.ts 契约面）；suggest.cpp 载体经
        // editor 0 基换算——此处按契约 1 基直传（provider 自 source 解析）。
        const CompletionList list = provider->provideCompletionItems(target, line1, column1, context);
        for (CompletionItem item : list.suggestions)
        {
            if (!item.hasRange)
            {
                item.range = out.defaultRange;
                item.hasRange = true;
            }
            out.items.append(item);
        }
    }
    return out;
}

// 对位 :87-100 items 承载（snippet 二态 + range + delta）。
InlineCompletion makeInlineCompletion(const CompletionItem &item, int characterCountDelta)
{
    InlineCompletion c;
    // 对位 :105-110：range = [editStart, editInsertEnd + characterCountDelta]。
    c.range = item.range;
    c.hasRange = item.hasRange;
    c.range.endColumn += characterCountDelta;
    // 对位 :111-114：snippet 二态——本仓 CompletionItem 无 insertTextRules 面（登记），
    // 以 `$` 前导承载 snippet 语义。
    c.isSnippet = item.insertText.startsWith(QLatin1Char('$'));
    c.insertText = item.insertText;
    return c;
}

} // namespace

// ---- InlineCompletionResults ----

InlineCompletionResults::InlineCompletionResults(CompletionItemModel completions, int line,
                                                 const QString &word, int wordStartColumn,
                                                 int wordEndColumn)
    : m_completions(std::move(completions))
    , m_line(line)
    , m_word(word)
    , m_wordStartColumn(wordStartColumn)
    , m_wordEndColumn(wordEndColumn)
{
    // 对位 :62-66 构造：completionModel 过滤列由 provideInlineCompletions set 承载。
}

bool InlineCompletionResults::canBeReused(int line, int wordStartColumn, int wordEndColumn,
                                          bool isIncomplete) const
{
    // 对位 :47-55：同 model + 同行 + 词前缀延长 + 无 incomplete 结果。
    return m_line == line && !m_word.isEmpty() && m_wordStartColumn == wordStartColumn
           && wordEndColumn > m_wordEndColumn && !isIncomplete;
}

// ---- SuggestInlineCompletions ----

SuggestInlineCompletions::SuggestInlineCompletions() = default;

void SuggestInlineCompletions::registerSelf()
{
    // 对位 :96 `inlineCompletionsProvider.register('*', this)`：构造即登记（载体差异 4）。
    inlineCompletionsProviderRegistry().registerProvider(this);
}

InlineCompletions SuggestInlineCompletions::provideInlineCompletions(const OutlineTarget &target,
                                                                     int line1, int column1,
                                                                     const InlineCompletionContext &context)
{
    // 对位 :104-107：selectedSuggestionInfo 存在即早退。
    if (context.hasSelectedSuggestionInfo)
        return InlineCompletions{};

    const QByteArray &source = target.source;
    const int offset = offsetOfLineColumn(source, line1, column1);

    // 词起止（对位 :149 getWordAtPosition / :158 getWordUntilPosition，纯文本承载）。
    int wordStart = offset;
    while (wordStart > 0 && isWordChar(QChar(source.at(wordStart - 1))))
        --wordStart;
    int wordEnd = offset;
    while (wordEnd < source.size() && isWordChar(QChar(source.at(wordEnd))))
        ++wordEnd;
    const bool atWord = wordStart < offset;
    // 对位 :151-157：不在词上 → 触发字符信息（词字符优先于触发字符）。
    TriggerCharacterInfo triggerInfo;
    if (!atWord)
    {
        if (!getTriggerCharacterInfo(target, line1, column1, triggerInfo))
            return InlineCompletions{}; // 对位 :160：既非词又非触发字符
    }
    // 对位 :163-167：须在词尾（否则停——不想在词中出 quick suggestions）。
    if (atWord && wordEnd != offset)
        return InlineCompletions{};

    const QString word = QString::fromUtf8(source.mid(wordStart, wordEnd - wordStart));
    int wsLine = 0;
    int wsCol = 0;
    lineColumnOfOffset(source, wordStart, wsLine, wsCol);
    const int wordStartColumn = wsCol;
    const int wordEndColumn = column1;
    const QString wordPrefix = word.left(qMax(0, word.size() - (wordEnd - offset)));

    CompletionItemModel completions;
    // 对位 :169-186：lastResult 复用（refilter）或全量收集。
    if (!triggerInfo.providers.isEmpty() || wordPrefix.isEmpty())
        m_lastResult.reset(); // 触发字符路径不复用（基准语义）
    if (m_lastResult && m_lastResult->canBeReused(line1, wordStartColumn, wordEndColumn,
                                                  /*isIncomplete*/ false))
    {
        // 复用：refilter（lineContext 更新由 completionModel.set 重过滤承载）。
    }
    else
    {
        // 对位 :188-196：全量收集（触发字符 context 承载）。
        CompletionContext ctx;
        if (!triggerInfo.providers.isEmpty())
        {
            ctx.triggerKind = CompletionTriggerKind::TriggerCharacter;
            ctx.triggerCharacter = triggerInfo.ch;
        }
        completions = collectSuggestions(target, line1, column1, ctx);
        m_lastResult = std::make_unique<InlineCompletionResults>(std::move(completions), line1,
                                                                 word, wordStartColumn,
                                                                 wordEndColumn);
        m_lastResult->completionModel().set(m_lastResult->completions().items, word,
                                            SnippetSortOrder::Inline);
    }

    // 对位 :199-206 items 承载（memory select 分割 + delta）。
    InlineCompletions out;
    out.items = itemsOf(*m_lastResult, nullptr, wordEnd - offset);
    return out;
}

void SuggestInlineCompletions::disposeInlineCompletions(const InlineCompletions &completions)
{
    Q_UNUSED(completions); // 对位 :230 release：值语义自动承载
}

bool SuggestInlineCompletions::getTriggerCharacterInfo(const OutlineTarget &target, int line1,
                                                       int column1, TriggerCharacterInfo &out)
{
    // 对位 :237-251：光标前一字符 → 命中 provider.triggerCharacters 的 provider 集。
    const int offset = offsetOfLineColumn(target.source, line1, column1);
    if (offset <= 0)
        return false;
    const QString ch = QString::fromUtf8(target.source.mid(offset - 1, 1));
    for (CompletionItemProvider *provider : completionItemProviderRegistry().allFor(target.languageId))
    {
        if (provider->triggerCharacters().contains(ch))
            out.providers.append(provider);
    }
    if (out.providers.isEmpty())
        return false;
    out.ch = ch;
    return true;
}

QList<InlineCompletion> SuggestInlineCompletions::itemsOf(InlineCompletionResults &results,
                                                          SuggestMemoryService *memory,
                                                          int characterCountDelta)
{
    // 对位 :87-117：items 分割——memory select 项切前半 + FuzzyScore.Default 跳过。
    const QList<CompletionItem> &items = results.completionModel().items();
    int selectedIndex = 0;
    if (memory)
        selectedIndex = memory->select(QStringLiteral("*"),
                                       core::Position{results.line(),
                                                      results.wordEndColumn() + characterCountDelta},
                                       QString(), items);
    QList<InlineCompletion> result;
    auto appendItem = [&](int i) {
        const CompletionItem &item = items[i];
        if (item.score <= 0)
            return; // 对位 :102-104：无重叠跳过（FuzzyScore.Default 语义）
        result.append(makeInlineCompletion(item, characterCountDelta));
    };
    for (int i = selectedIndex; i < items.size(); ++i) // 对位 first 切片
        appendItem(i);
    for (int i = 0; i < selectedIndex && i < items.size(); ++i) // 对位 second 切片
        appendItem(i);
    return result;
}

} // namespace nextpilot::plotscope::editor
