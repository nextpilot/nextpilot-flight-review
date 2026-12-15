#include "editor/contrib/gotoSymbol/browser/goToSymbol.h"

#include "editor/browser/editorExtensions.h"
#include "editor/contrib/gotoSymbol/browser/referencesModel.h"

#include "editor/contrib/gotoSymbol/browser/referencesModel.h"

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

// 对位 goToSymbol.ts :36-60 getLocationLinks：registry ordered 全 provider 结果合并
// （coalesce(values.flat())；错误静默 = onUnexpectedExternalError 同构）。
template<typename Provider, typename Provide>
QList<LocationLink> collectLinks(scintillaeditor::ScintillaEditorWidget *editor, int line1, int column1,
                                 const QList<Provider *> &providers, Provide provide)
{
    QList<LocationLink> out;
    for (Provider *provider : providers)
    {
        out.append(provide(provider));
    }
    return out; // 载体差异 3：scheme 过滤不承载（单 scheme 面）
}

} // namespace

QList<LocationLink> getDefinitionsAtPosition(ScintillaEditorWidget *editor, int line1, int column1, bool)
{
    const QList<DefinitionProvider *> providers =
        definitionProviderRegistry().orderedFor(editor->languageId());
    return collectLinks(editor, line1, column1, providers,
                        [&](DefinitionProvider *p) { return p->provideDefinition(targetOf(editor), line1, column1); });
}

QList<LocationLink> getDeclarationsAtPosition(ScintillaEditorWidget *editor, int line1, int column1, bool)
{
    const QList<DeclarationProvider *> providers =
        declarationProviderRegistry().orderedFor(editor->languageId());
    return collectLinks(editor, line1, column1, providers,
                        [&](DeclarationProvider *p) {
                            return p->provideDeclaration(targetOf(editor), line1, column1);
                        });
}

QList<LocationLink> getImplementationsAtPosition(ScintillaEditorWidget *editor, int line1, int column1, bool)
{
    const QList<ImplementationProvider *> providers =
        implementationProviderRegistry().orderedFor(editor->languageId());
    return collectLinks(editor, line1, column1, providers,
                        [&](ImplementationProvider *p) {
                            return p->provideImplementation(targetOf(editor), line1, column1);
                        });
}

QList<LocationLink> getTypeDefinitionsAtPosition(ScintillaEditorWidget *editor, int line1, int column1, bool)
{
    const QList<TypeDefinitionProvider *> providers =
        typeDefinitionProviderRegistry().orderedFor(editor->languageId());
    return collectLinks(editor, line1, column1, providers,
                        [&](TypeDefinitionProvider *p) {
                            return p->provideTypeDefinition(targetOf(editor), line1, column1);
                        });
}

QList<LocationLink> getReferencesAtPosition(ScintillaEditorWidget *editor, int line1, int column1, bool compact,
                                            bool)
{
    // 对位 :91-108 getReferencesAtPosition：includeDeclaration:true 请求；compact 且结果
    // 恰两条 → 重取不含声明版，只剩一条则采用（基准 :97-106 语义）。
    const QList<ReferenceProvider *> providers = referenceProviderRegistry().orderedFor(editor->languageId());
    QList<LocationLink> result;
    for (ReferenceProvider *p : providers)
    {
        ReferenceContext ctx;
        ctx.includeDeclaration = true;
        result.append(p->provideReferences(targetOf(editor), line1, column1, ctx));
    }
    if (!compact || result.size() != 2)
        return result;
    QList<LocationLink> withoutDecl;
    for (ReferenceProvider *p : providers)
    {
        ReferenceContext ctx;
        ctx.includeDeclaration = false;
        withoutDecl.append(p->provideReferences(targetOf(editor), line1, column1, ctx));
    }
    if (withoutDecl.size() == 1)
        return withoutDecl;
    return result;
}

QList<LocationLink> sortedAndDeduped(const QList<LocationLink> &links)
{
    // 对位 :110-118 _sortedAndDeduped：ReferencesModel 排序分组 → 平铺去重（同 uri + 同
    // range 视为重复，基准 model.references 去重语义）。
    ReferencesModel model(links);
    QList<LocationLink> out;
    for (const OneReference &ref : model.references())
    {
        LocationLink link;
        link.uri = ref.uri;
        link.range = ref.range;
        link.hasTargetSelectionRange = false;
        const bool dup = !out.isEmpty() && out.last().uri == link.uri
                         && out.last().range.startLineNumber == link.range.startLineNumber
                         && out.last().range.startColumn == link.range.startColumn
                         && out.last().range.endLineNumber == link.range.endLineNumber
                         && out.last().range.endColumn == link.range.endColumn;
        if (!dup)
            out.append(link);
    }
    return out;
}

} // namespace nextpilot::plotscope::editor
