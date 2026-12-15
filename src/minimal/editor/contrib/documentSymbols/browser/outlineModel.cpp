#include "editor/contrib/documentSymbols/browser/outlineModel.h"

#include "editor/common/symbols/BuiltinDocumentSymbolProviders.h"

#include <algorithm>
#include <utility>

namespace nextpilot::plotscope::editor {

namespace {

// 对位基准 SymbolKinds.toLocalizedString 的中文文案（面板 category 列显示）。
const char *kSymbolKindLabels[] = {
    "文件", "模块", "命名空间", "包",       "类",   "方法",   "属性",   "字段",     "构造",
    "枚举", "接口", "函数",     "变量",     "常量", "字符串", "数字",   "布尔",     "数组",
    "对象", "键",   "空",       "枚举成员", "结构", "事件",   "运算符", "类型参数",
};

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

QString symbolKindLabel(SymbolKind kind)
{
    const int index = static_cast<int>(kind);
    constexpr int kCount = static_cast<int>(sizeof(kSymbolKindLabels) / sizeof(kSymbolKindLabels[0]));
    if (index < 0 || index >= kCount)
        return QString();
    return QString::fromUtf8(kSymbolKindLabels[index]);
}

DocumentSymbolProviderRegistry &DocumentSymbolProviderRegistry::instance()
{
    static DocumentSymbolProviderRegistry registry;
    return registry;
}

void DocumentSymbolProviderRegistry::registerProvider(DocumentSymbolProvider *provider)
{
    if (provider == nullptr || m_providers.contains(provider))
        return;
    m_providers.append(provider);
}

void DocumentSymbolProviderRegistry::unregisterProvider(DocumentSymbolProvider *provider)
{
    m_providers.removeAll(provider);
}

QList<DocumentSymbolProvider *> DocumentSymbolProviderRegistry::ordered(const QString &languageId) const
{
    QList<DocumentSymbolProvider *> hits;
    for (DocumentSymbolProvider *provider : m_providers)
    {
        const QStringList ids = provider->languageIds();
        // 空 selector 对位基准的 '*'（不限语言）；否则精确匹配 languageId。
        if (ids.isEmpty() || ids.contains(languageId, Qt::CaseInsensitive))
            hits.append(provider);
    }
    return hits;
}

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
