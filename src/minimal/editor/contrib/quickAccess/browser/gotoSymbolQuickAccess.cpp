#include "editor/contrib/quickAccess/browser/gotoSymbolQuickAccess.h"

#include "editor/common/fuzzyScorerLite.h"
#include "editor/contrib/documentSymbols/browser/documentSymbols.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 递归展平 DocumentSymbol（基准 doProvideWithEditorSymbols 对 children 递归遍历）。
void flatten(const QList<DocumentSymbol> &symbols, const QString &containerLabel, QList<GotoSymbolQuickPickItem> &out)
{
    for (const DocumentSymbol &symbol : symbols)
    {
        const QString nextContainer =
            containerLabel.isEmpty() ? symbol.name : containerLabel + QStringLiteral("::") + symbol.name;
        out.append(
            GotoSymbolQuickPickItem{symbol.name, containerLabel, symbol.kind, symbol.range, symbol.selectionRange, 0});
        flatten(symbol.children, nextContainer, out);
    }
}

} // namespace

bool AbstractGotoSymbolQuickAccessProvider::filterBySymbolKind(const QString &query, QString &kindFilter)
{
    // 对位 :247-250 filterBySymbolKind：'@:' 前缀（query 去掉 '@' 后以 ':' 开头）。
    if (!query.startsWith(QLatin1String(SCOPE_PREFIX)))
        return false;
    kindFilter = query.mid(2).trimmed();
    return true;
}

QList<GotoSymbolQuickPickItem> AbstractGotoSymbolQuickAccessProvider::provideSymbols(ScintillaEditorWidget *editor,
                                                                                     const QString &query) const
{
    QList<GotoSymbolQuickPickItem> out;
    if (!editor || !editor->hasModel())
        return out;

    // 全量拉取（基准 :193 prepareQuery 之前 getModelData 一面）。
    QList<GotoSymbolQuickPickItem> all;
    const QList<DocumentSymbolProvider *> providers =
        DocumentSymbolProviderRegistry::instance().ordered(editor->languageId());
    for (DocumentSymbolProvider *provider : providers)
    {
        OutlineTarget target;
        target.uri = editor->modelUri();
        target.languageId = editor->languageId();
        target.source = editor->content();
        flatten(provider->provideDocumentSymbols(target), QString(), all);
    }

    // query 过滤：'@:kind' 类别子串过滤；其余 fuzzyScorer 打分排序（基准 :250-340）。
    QString value = query;
    if (value.startsWith(QLatin1String(PREFIX)))
        value = value.mid(1);
    QString kindFilter;
    if (filterBySymbolKind(value, kindFilter))
        value = kindFilter; // '@:xxx' → 类别过滤（基准 :250 filterBySymbolKind 分支）
    if (value.isEmpty())
        return all;

    for (GotoSymbolQuickPickItem &item : all)
    {
        const QString category = symbolKindLabel(item.kind);
        const QString haystack = kindFilter.isEmpty() ? item.name : category;
        item.score = fuzzyScoreLite(haystack, value);
    }
    QList<GotoSymbolQuickPickItem> matched;
    for (const GotoSymbolQuickPickItem &item : all)
    {
        if (item.score > 0)
            matched.append(item);
    }
    std::sort(matched.begin(), matched.end(),
              [](const GotoSymbolQuickPickItem &a, const GotoSymbolQuickPickItem &b) { return a.score > b.score; });
    return matched;
}

bool AbstractGotoSymbolQuickAccessProvider::provideWithTextEditor(const QuickAccessTextEditorContext &context,
                                                                  const QString &query, QString &)
{
    // 对位 :73-140 provideWithTextEditor：候选产出；空 query = 全量（基准 picker.items
    // 全量填充），命中首个候选即跳转（装配面 picker 的 onDidAccept 收敛为"首候选"语义，
    // 载体差异 1）。
    const QList<GotoSymbolQuickPickItem> items = provideSymbols(context.editor, query);
    if (items.isEmpty())
        return true;
    const GotoSymbolQuickPickItem &first = items.first();
    const core::Range range(first.selectionRange.startLineNumber, first.selectionRange.startColumn,
                            first.selectionRange.endLineNumber, first.selectionRange.endColumn);
    goToLocation(context.editor, range, false);
    return true;
}

} // namespace nextpilot::plotscope::editor
