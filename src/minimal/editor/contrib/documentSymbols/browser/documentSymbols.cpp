#include "editor/contrib/documentSymbols/browser/documentSymbols.h"

namespace nextpilot::plotscope::editor {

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

} // namespace nextpilot::plotscope::editor
