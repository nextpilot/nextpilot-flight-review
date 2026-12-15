#include "editor/contrib/documentSymbols/browser/outlineModel.h"
#include "editor/contrib/documentSymbols/browser/documentSymbols.h"

#include "editor/contrib/documentSymbols/browser/BuiltinDocumentSymbolProviders.h"

#include <algorithm>
#include <utility>

namespace nextpilot::plotscope::editor {

namespace {

void appendFlat(const QList<DocumentSymbol> &symbols, QList<DocumentSymbol> *out)
{
    for (const DocumentSymbol &symbol : symbols)
    {
        out->append(symbol);
        if (!symbol.children.isEmpty())
            appendFlat(symbol.children, out);
    }
}

} // namespace

std::unique_ptr<OutlineModel> OutlineModel::create(const OutlineTarget &target,
                                                   const DocumentSymbolProviderRegistry &registry)
{
    auto model = std::make_unique<OutlineModel>();
    model->m_target = target;
    // 对位基准 OutlineModel.create：合并命中 provider 的结果（基准按 provider 合并去重，
    // 本仓顶层符号按 name+行 去重，避免两个 provider 声明同一符号时重复出项）。
    for (DocumentSymbolProvider *provider : registry.ordered(target.languageId))
    {
        const QList<DocumentSymbol> symbols = provider->provideDocumentSymbols(target);
        for (const DocumentSymbol &symbol : symbols)
        {
            bool duplicate = false;
            for (const DocumentSymbol &existing : model->m_roots)
            {
                if (existing.name == symbol.name &&
                    existing.selectionRange.startLineNumber == symbol.selectionRange.startLineNumber)
                {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate)
                model->m_roots.append(symbol);
        }
    }
    std::sort(model->m_roots.begin(), model->m_roots.end(), [](const DocumentSymbol &a, const DocumentSymbol &b) {
        return a.selectionRange.startLineNumber < b.selectionRange.startLineNumber;
    });
    return model;
}

QList<DocumentSymbol> OutlineModel::asFlatList() const
{
    QList<DocumentSymbol> flat;
    appendFlat(m_roots, &flat);
    return flat;
}

OutlineModel *OutlineModelService::getOrCreate(const OutlineTarget &target)
{
    // 内置 provider 由语言层自己注册（壳不介入装配）；首次取模型时保证已装。
    registerBuiltinDocumentSymbolProviders();
    if (target.uri.isEmpty())
        return nullptr;
    auto it = m_cache.find(target.uri);
    if (it != m_cache.end() && it->second.source == target.source && it->second.model != nullptr)
        return it->second.model.get();

    Entry entry;
    entry.source = target.source;
    entry.model = OutlineModel::create(target, DocumentSymbolProviderRegistry::instance());
    if (!entry.model)
        return nullptr;
    OutlineModel *raw = entry.model.get();
    m_cache[target.uri] = std::move(entry);
    return raw;
}

void OutlineModelService::disposeModel(const QString &uri) { m_cache.erase(uri); }

} // namespace nextpilot::plotscope::editor
