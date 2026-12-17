#include "editor/contrib/documentSymbols/browser/outlineModel.h"
#include "editor/contrib/documentSymbols/browser/documentSymbols.h"

#include "editor/contrib/documentSymbols/browser/documentSymbols.h"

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

// 对位基准 Range.containsPosition（range.ts:83）：editor::Range 为纯四元结构，就地判据。
bool rangeContains(const core::IRange &r, const core::Position &p)
{
    if (p.lineNumber < r.startLineNumber || p.lineNumber > r.endLineNumber)
        return false;
    if (p.lineNumber == r.startLineNumber && p.column < r.startColumn)
        return false;
    if (p.lineNumber == r.endLineNumber && p.column > r.endColumn)
        return false;
    return true;
}

// 对位基准 OutlineGroup._getItemEnclosingPosition（:130-138）：递归 children map 找到
// 包含 position 的最深 OutlineElement。
OutlineElement *itemEnclosing(const std::map<QString, TreeElement *> &children, const core::Position &position)
{
    for (const auto &entry : children)
    {
        auto *item = static_cast<OutlineElement *>(entry.second);
        if (!rangeContains(item->m_symbol.range, position))
            continue;
        OutlineElement *deeper = itemEnclosing(item->m_children, position);
        return deeper ? deeper : item;
    }
    return nullptr;
}

} // namespace

// ---- outlineModel.ts:26 TreeElement ----

void TreeElement::remove()
{
    if (TreeElement *p = parent())
        p->children().erase(id());
}

// 对位基准 findId（:36-54）：container.id/candidate 拼 id，重名加行列后缀，再按 _i 去重。
QString TreeElement::findId(const DocumentSymbol &candidate, const TreeElement &container)
{
    const QString &containerId = container.id();
    QString candidateId = containerId + QLatin1Char('/') + candidate.name;
    // 对位 :39-41：同名已存在 → 追加 行_列 后缀。
    auto existing = container.children().find(candidateId);
    if (existing != container.children().end())
    {
        candidateId = containerId + QLatin1Char('/') + candidate.name + QLatin1Char('_') +
                      QString::number(candidate.selectionRange.startLineNumber) + QLatin1Char('_') +
                      QString::number(candidate.selectionRange.startColumn);
    }
    QString id = candidateId;
    for (int i = 0; container.children().find(id) != container.children().end(); ++i)
        id = candidateId + QLatin1Char('_') + QString::number(i);
    return id;
}

QString TreeElement::findId(const QString &candidate, const TreeElement &container)
{
    const QString &containerId = container.id();
    const QString candidateId = containerId + QLatin1Char('/') + candidate;
    QString id = candidateId;
    for (int i = 0; container.children().find(id) != container.children().end(); ++i)
        id = candidateId + QLatin1Char('_') + QString::number(i);
    return id;
}

TreeElement *TreeElement::getElementById(const QString &id, TreeElement &element)
{
    // 对位 :57-76：公共前缀相等即命中；前缀短于 element.id 直接否定；否则递归 children。
    if (id.isEmpty())
        return nullptr;
    if (id == element.id())
        return &element;
    if (!id.startsWith(element.id()))
        return nullptr;
    for (auto &entry : element.children())
    {
        if (TreeElement *candidate = getElementById(id, *entry.second))
            return candidate;
    }
    return nullptr;
}

int TreeElement::size(const TreeElement &element)
{
    int res = 1;
    for (const auto &entry : element.children())
        res += size(*entry.second);
    return res;
}

bool TreeElement::empty(const TreeElement &element) { return element.children().empty(); }

// ---- outlineModel.ts:99 / :113 元素与分组 ----

OutlineElement::OutlineElement(QString id, TreeElement *parent, DocumentSymbol symbol)
    : m_parent(parent), m_symbol(std::move(symbol)), m_id(std::move(id))
{
}

OutlineGroup::OutlineGroup(QString id, TreeElement *parent, QString label, int order)
    : m_parent(parent), m_id(std::move(id)), m_label(std::move(label)), m_order(order)
{
}

OutlineElement *OutlineGroup::getItemEnclosingPosition(const core::Position &position) const
{
    // 对位 :126-138：递归找到包含 position 的最深子元素（范围含 position 才继续）。
    return itemEnclosing(m_children, position);
}

std::unique_ptr<OutlineModel> OutlineModel::create(const OutlineTarget &target,
                                                   const DocumentSymbolProviderRegistry &registry)
{
    auto model = std::make_unique<OutlineModel>();
    model->m_target = target;
    // 对位基准 OutlineModel.create：合并命中 provider 的结果（基准按 provider 合并去重，
    // 本仓顶层符号按 name + 行号去重，避免两个 provider 声明同一符号时重复出项）。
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
