#include "editor/contrib/codelens/browser/codelens.h"

namespace nextpilot::plotscope::editor {

CodeLensProviderRegistry &CodeLensProviderRegistry::instance()
{
    static CodeLensProviderRegistry registry;
    return registry;
}

void CodeLensProviderRegistry::registerProvider(CodeLensProvider *provider)
{
    if (provider == nullptr || m_providers.contains(provider))
        return;
    m_providers.append(provider);
}

void CodeLensProviderRegistry::unregisterProvider(CodeLensProvider *provider) { m_providers.removeAll(provider); }

QList<CodeLensProvider *> CodeLensProviderRegistry::ordered(const QString &languageId) const
{
    QList<CodeLensProvider *> hits;
    for (CodeLensProvider *provider : m_providers)
    {
        const QStringList ids = provider->languageIds();
        // 空 selector 对位基准的 '*'（不限语言）；否则精确匹配 languageId。
        if (ids.isEmpty() || ids.contains(languageId, Qt::CaseInsensitive))
            hits.append(provider);
    }
    return hits;
}

} // namespace nextpilot::plotscope::editor
