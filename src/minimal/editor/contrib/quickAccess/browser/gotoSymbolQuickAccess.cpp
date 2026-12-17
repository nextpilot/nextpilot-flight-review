#include "editor/contrib/quickAccess/browser/gotoSymbolQuickAccess.h"

#include <algorithm>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

#include "Scintilla.h"
#include "editor/common/fuzzyScorerLite.h"
#include "editor/contrib/documentSymbols/browser/documentSymbols.h"
#include "platform/quickinput/common/quickInput.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

namespace nextpilot::plotscope::editor {

using base::DisposableStore;
using base::IDisposable;
using base::toDisposable;
using quickinput::IQuickAccessProviderRunOptions;
using quickinput::IQuickPick;
using quickinput::IQuickPickDidAcceptEvent;
using quickinput::IQuickPickItem;
using scintillaeditor::ScintillaEditorWidget;

namespace {

// 递归展平 DocumentSymbol（基准 doProvideWithEditorSymbols 对 children 递归遍历）。
void flatten(const QList<DocumentSymbol> &symbols, const QString &containerLabel, QList<IGotoSymbolQuickPickItem> &out)
{
    for (const DocumentSymbol &symbol : symbols)
    {
        const QString nextContainer =
            containerLabel.isEmpty() ? symbol.name : containerLabel + QStringLiteral("::") + symbol.name;
        IGotoSymbolQuickPickItem item;
        item.name = symbol.name;
        item.containerLabel = containerLabel;
        item.kind = symbol.kind;
        item.range = symbol.range;
        item.selectionRange = symbol.selectionRange;
        out.append(item);
        flatten(symbol.children, nextContainer, out);
    }
}

} // namespace

AbstractGotoSymbolQuickAccessProvider::AbstractGotoSymbolQuickAccessProvider()
    : AbstractEditorNavigationQuickAccessProvider(
          IEditorNavigationQuickAccessOptions{/* canAcceptInBackground */ true}) // 对位 :52
{
}

bool AbstractGotoSymbolQuickAccessProvider::filterBySymbolKind(const QString &query, QString &kindFilter)
{
    // 对位 :247-250 filterBySymbolKind：'@:' 前缀（query 去掉 '@' 后以 ':' 开头）。
    if (!query.startsWith(QLatin1String(SCOPE_PREFIX)))
        return false;
    kindFilter = query.mid(2).trimmed();
    return true;
}

QList<IGotoSymbolQuickPickItem> AbstractGotoSymbolQuickAccessProvider::provideSymbols(editor::ICodeEditor *codeEditor,
                                                                                      const QString &query) const
{
    QList<IGotoSymbolQuickPickItem> out;
    ScintillaEditorWidget *editor = dynamic_cast<ScintillaEditorWidget *>(codeEditor);
    if (!editor || !editor->hasModel())
        return out;

    // 全量拉取（基准 :193 prepareQuery 之前 getModelData 一面）。
    QList<IGotoSymbolQuickPickItem> all;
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

    for (IGotoSymbolQuickPickItem &item : all)
    {
        const QString category = symbolKindLabel(item.kind);
        const QString haystack = kindFilter.isEmpty() ? item.name : category;
        item.score = fuzzyScoreLite(haystack, value);
    }
    QList<IGotoSymbolQuickPickItem> matched;
    for (const IGotoSymbolQuickPickItem &item : all)
    {
        if (item.score > 0)
            matched.append(item);
    }
    std::sort(matched.begin(), matched.end(),
              [](const IGotoSymbolQuickPickItem &a, const IGotoSymbolQuickPickItem &b) { return a.score > b.score; });
    return matched;
}

std::unique_ptr<IDisposable>
AbstractGotoSymbolQuickAccessProvider::provideWithoutTextEditor(IQuickPick *picker,
                                                                const foundation::CancellationToken &)
{
    // 对位 :60-67：没有文本编辑器时只给一条提示项。
    const QString label = QStringLiteral("Open a text editor first to go to a symbol.");
    IQuickPickItem item;
    item.label = label;
    item.ariaLabel = label;
    picker->setAriaLabel(label);
    picker->setItems(quickinput::toQuickPickInputs({item}));
    return toDisposable([]() {});
}

std::unique_ptr<IDisposable>
AbstractGotoSymbolQuickAccessProvider::provideWithTextEditor(const IQuickAccessTextEditorContext &context,
                                                             IQuickPick *picker, const foundation::CancellationToken &,
                                                             const IQuickAccessProviderRunOptions &)
{
    auto *disposables = new DisposableStore();

    picker->setAriaLabel(QStringLiteral("Go to symbol. Type a symbol name, then press Enter to go there."));

    // 输入变化即按当前 query 重算候选（基准 doProvideWithEditorSymbols 的 items 填充面）。
    auto updatePicker = std::make_shared<std::function<void()>>();
    *updatePicker = [this, context, picker, updatePicker]() {
        const QList<IGotoSymbolQuickPickItem> symbols = provideSymbols(context.editor, picker->value());
        std::vector<IQuickPickItem> items;
        items.reserve(static_cast<size_t>(symbols.size()));
        for (const IGotoSymbolQuickPickItem &symbol : symbols)
        {
            IQuickPickItem item;
            item.label = symbol.name;
            item.description = symbol.containerLabel;
            item.detail = symbolKindLabel(symbol.kind);
            item.ariaLabel = QStringLiteral("%1, %2").arg(symbol.name, symbolKindLabel(symbol.kind));
            const core::Range range(symbol.selectionRange.startLineNumber, symbol.selectionRange.startColumn,
                                    symbol.selectionRange.endLineNumber, symbol.selectionRange.endColumn);
            item.accept = [this, context, range]() { gotoLocation(context, range, false); };
            items.push_back(std::move(item));
        }
        picker->setItems(quickinput::toQuickPickInputs(std::move(items)));
    };

    disposables->add(picker->onDidChangeValue()([updatePicker](const QString &) { (*updatePicker)(); }).release());

    // 接受项由项的 accept 承担跳转，随后关闭面板（基准 onDidAccept 的 hide 面）。
    disposables->add(picker
                         ->onDidAccept()([picker](const IQuickPickDidAcceptEvent &event) {
                             auto items = picker->activeItems();
                             if (items.empty())
                                 items = picker->selectedItems();
                             if (items.empty())
                                 return;
                             const IQuickPickItem &item = items.front();
                             if (item.accept)
                                 item.accept();
                             if (!event.inBackground)
                                 picker->hide();
                         })
                         .release());

    (*updatePicker)();

    return std::unique_ptr<IDisposable>(disposables);
}

} // namespace nextpilot::plotscope::editor
