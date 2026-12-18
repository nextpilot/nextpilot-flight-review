#include "editor/contrib/suggest/browser/suggest.h"

#include "editor/browser/editorBrowser.h"

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;

OutlineTarget targetOf(editor::ICodeEditor *editor)
{
    OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->getModel()->getValue().toUtf8();
    return target;
}

} // namespace

// ---- suggest.ts:454 QuickSuggestionsOptions ----

bool QuickSuggestionsOptions::isAllOff(const QString &other, const QString &comments, const QString &strings)
{
    return other == QStringLiteral("off") && comments == QStringLiteral("off") && strings == QStringLiteral("off");
}

bool QuickSuggestionsOptions::isAllOn(const QString &other, const QString &comments, const QString &strings)
{
    return other == QStringLiteral("on") && comments == QStringLiteral("on") && strings == QStringLiteral("on");
}

bool provideSuggestionItems(editor::ICodeEditor *editor, int line1, int column1, const CompletionOptions &options,
                            CompletionItemModel &out)
{
    // 对位 suggest.ts :210-280 provideSuggestionItems：word 默认 replaceRange（:226-228）
    // → registry ordered 逐 provider 收集 → contextFilter 过滤（:250-260 item.kind 过滤面）。
    if (!editor || !editor->hasModel())
        return false;
    // 对位基准 suggest.ts:226 model.getWordAtPosition(position) 的 word 起点列：
    // 契约 ITextModel.getWordAtPosition 走 wordHelper，清零 SCI_WORDSTARTPOSITION/
    // LINEFROMPOSITION/GETCOLUMN 三处裸消息。载体差异：基准 defaultReplaceRange 另算，
    // 本仓以词的 startColumn 作 replaceRange 起点（单光标同行，语义对位）。
    out.defaultRange.startLineNumber = line1;
    out.defaultRange.endLineNumber = line1;
    out.defaultRange.endColumn = column1;
    const auto word = editor->getModel()->getWordAtPosition(core::Position(line1, column1));
    if (word.has_value() && word->startColumn < column1)
    {
        out.defaultRange.startColumn = word->startColumn;
    }
    else
    {
        out.defaultRange.startColumn = column1;
    }
    const QList<CompletionItemProvider *> providers = completionItemProviderRegistry().orderedFor(editor->languageId());
    CompletionContext context;
    context.triggerKind = options.triggerKind;
    context.triggerCharacter = options.triggerCharacter;
    bool found = false;
    for (CompletionItemProvider *provider : providers)
    {
        const CompletionList list = provider->provideCompletionItems(targetOf(editor), line1, column1, context);
        for (CompletionItem item : list.suggestions)
        {
            // contextFilter 过滤（基准 :250 item 面过滤——kind 值串承载）。
            if (!options.contextFilter.isEmpty() &&
                QString::number(static_cast<int>(item.kind)) != options.contextFilter)
                continue;
            if (!item.hasRange)
            {
                item.range = out.defaultRange;
                item.hasRange = true;
            }
            out.items.append(item);
            found = true;
        }
    }
    return found;
}

} // namespace nextpilot::plotscope::editor
