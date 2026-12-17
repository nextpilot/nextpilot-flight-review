#include "editor/contrib/suggest/browser/suggest.h"

#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

OutlineTarget targetOf(ScintillaEditorWidget *editor)
{
    OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->content();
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

bool provideSuggestionItems(ScintillaEditorWidget *editor, int line1, int column1, const CompletionOptions &options,
                            CompletionItemModel &out)
{
    // 对位 suggest.ts :210-280 provideSuggestionItems：word 默认 replaceRange（:226-228）
    // → registry ordered 逐 provider 收集 → contextFilter 过滤（:250-260 item.kind 过滤面）。
    if (!editor || !editor->hasModel())
        return false;
    // word 区间（SCI word 起点）——基准 model.getWordAtPosition 语义（:226）。
    const long pos = editor->positionFromLineColumn(line1, column1);
    const long wordStart = editor->send(SCI_WORDSTARTPOSITION, pos, true);
    if (wordStart < pos)
    {
        out.defaultRange.startLineNumber = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, wordStart)) + 1;
        out.defaultRange.startColumn = static_cast<int>(editor->send(SCI_GETCOLUMN, wordStart)) + 1;
        out.defaultRange.endLineNumber = line1;
        out.defaultRange.endColumn = column1;
    }
    else
    {
        out.defaultRange.startLineNumber = line1;
        out.defaultRange.startColumn = column1;
        out.defaultRange.endLineNumber = line1;
        out.defaultRange.endColumn = column1;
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
