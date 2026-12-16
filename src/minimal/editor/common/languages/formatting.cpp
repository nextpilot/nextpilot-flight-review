#include "editor/common/languages/formatting.h"

namespace nextpilot::plotscope::editor {

DocumentFormattingEditProviderRegistry &DocumentFormattingEditProviderRegistry::instance()
{
    static DocumentFormattingEditProviderRegistry registry;
    return registry;
}

void DocumentFormattingEditProviderRegistry::registerProvider(DocumentFormattingEditProvider *provider)
{
    // 对位 languageFeatureRegistry.ts register：后注册优先（前插）。
    m_providers.prepend(provider);
}

void DocumentFormattingEditProviderRegistry::unregisterProvider(DocumentFormattingEditProvider *provider)
{
    m_providers.removeAll(provider);
}

QList<DocumentFormattingEditProvider *> DocumentFormattingEditProviderRegistry::allFor(const QString &languageId) const
{
    QList<DocumentFormattingEditProvider *> out;
    for (DocumentFormattingEditProvider *p : m_providers)
    {
        if (p->languageIds().isEmpty() || p->languageIds().contains(languageId))
            out.append(p); // 对位 '*' selector
    }
    return out;
}

DocumentRangeFormattingEditProviderRegistry &DocumentRangeFormattingEditProviderRegistry::instance()
{
    static DocumentRangeFormattingEditProviderRegistry registry;
    return registry;
}

void DocumentRangeFormattingEditProviderRegistry::registerProvider(DocumentRangeFormattingEditProvider *provider)
{
    m_providers.prepend(provider);
}

void DocumentRangeFormattingEditProviderRegistry::unregisterProvider(DocumentRangeFormattingEditProvider *provider)
{
    m_providers.removeAll(provider);
}

QList<DocumentRangeFormattingEditProvider *>
DocumentRangeFormattingEditProviderRegistry::allFor(const QString &languageId) const
{
    QList<DocumentRangeFormattingEditProvider *> out;
    for (DocumentRangeFormattingEditProvider *p : m_providers)
    {
        if (p->languageIds().isEmpty() || p->languageIds().contains(languageId))
            out.append(p);
    }
    return out;
}

// ---- OnTypeFormattingEditProviderRegistry ----

OnTypeFormattingEditProviderRegistry &OnTypeFormattingEditProviderRegistry::instance()
{
    static OnTypeFormattingEditProviderRegistry s_instance; // NOLINT(bugprone-throwing-static-initialization)
    return s_instance;
}

void OnTypeFormattingEditProviderRegistry::registerProvider(OnTypeFormattingEditProvider *provider)
{
    if (provider && !m_providers.contains(provider))
        m_providers.prepend(provider); // 后注册优先（基准 registry 语义）
}

void OnTypeFormattingEditProviderRegistry::unregisterProvider(OnTypeFormattingEditProvider *provider)
{
    m_providers.removeAll(provider);
}

QList<OnTypeFormattingEditProvider *> OnTypeFormattingEditProviderRegistry::allFor(const QString &languageId) const
{
    QList<OnTypeFormattingEditProvider *> out;
    for (OnTypeFormattingEditProvider *p : m_providers)
    {
        if (p->languageIds().isEmpty() || p->languageIds().contains(languageId))
            out.append(p);
    }
    return out;
}

} // namespace nextpilot::plotscope::editor
