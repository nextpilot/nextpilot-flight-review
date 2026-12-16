#pragma once

// languageProviders.h —— 对位 VSCode editor/common/languageFeatureRegistry.ts 的注册表模板
// 与各 provider 的单例注册表取用点。provider 契约类型在 languages.h（对位 languages.ts）。
// LanguageFeatureRegistry<T> 承载有序 provider 表语义：后注册优先，languageId 匹配，空表不限语言。

#include <QList>
#include <QString>
#include <QStringList>

#include "editor/common/core/position.h"

#include "editor/common/languages.h"
#include "editor/common/languages/formatting.h"

namespace nextpilot::plotscope::editor {

// ==================== LanguageFeatureRegistry<T>（对位 languageFeatureRegistry.ts） ====================

// 对位 LanguageFeatureRegistry<T>：有序 provider 表（后注册优先，基准 registry 语义：
// ordered() 把最后注册的排最前——"the most specific provider wins"）。
template <typename T> class LanguageFeatureRegistry
{
public:
    void registerProvider(T *provider) { m_providers.prepend(provider); }
    void unregisterProvider(T *provider) { m_providers.removeAll(provider); }

    // 对位 all(model)：languageId 匹配（provider 空表 = 不限）。
    QList<T *> allFor(const QString &languageId) const
    {
        QList<T *> out;
        for (T *p : m_providers)
        {
            const QStringList ids = p->languageIds();
            if (ids.isEmpty() || ids.contains(languageId))
                out.append(p);
        }
        return out;
    }

    // 对位 ordered(model)：all 的别名（基准 ordered 即按分排序后的 all；本仓无分值，同序）。
    QList<T *> orderedFor(const QString &languageId) const { return allFor(languageId); }

private:
    QList<T *> m_providers;
};

// ==================== LocationLink + 五类符号导航 provider（gotoSymbol 特性区块） ====================

// 五类注册表取用点（对位 ILanguageFeaturesService 的五个 registry 字段；单例承载）。
inline LanguageFeatureRegistry<DefinitionProvider> &definitionProviderRegistry()
{
    static LanguageFeatureRegistry<DefinitionProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}
inline LanguageFeatureRegistry<DeclarationProvider> &declarationProviderRegistry()
{
    static LanguageFeatureRegistry<DeclarationProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}
inline LanguageFeatureRegistry<ImplementationProvider> &implementationProviderRegistry()
{
    static LanguageFeatureRegistry<ImplementationProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}
inline LanguageFeatureRegistry<TypeDefinitionProvider> &typeDefinitionProviderRegistry()
{
    static LanguageFeatureRegistry<TypeDefinitionProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}
inline LanguageFeatureRegistry<ReferenceProvider> &referenceProviderRegistry()
{
    static LanguageFeatureRegistry<ReferenceProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 链接（links 特性区块，languages.ts :2479-2530 系） ====================

inline LanguageFeatureRegistry<LinkProvider> &linkProviderRegistry()
{
    static LanguageFeatureRegistry<LinkProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 联动编辑（linkedEditing 特性区块，languages.ts :2430 系） ====================

inline LanguageFeatureRegistry<LinkedEditingRangeProvider> &linkedEditingRangeProviderRegistry()
{
    static LanguageFeatureRegistry<LinkedEditingRangeProvider>
        registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 重命名（rename 特性区块，languages.ts :2110 系） ====================

inline LanguageFeatureRegistry<RenameProvider> &renameProviderRegistry()
{
    static LanguageFeatureRegistry<RenameProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 签名帮助（parameterHints 特性区块，languages.ts :1250-1400 系） ====================

inline LanguageFeatureRegistry<SignatureHelpProvider> &signatureHelpProviderRegistry()
{
    static LanguageFeatureRegistry<SignatureHelpProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 代码操作（codeAction 特性区块，languages.ts :740-980 系） ====================

inline LanguageFeatureRegistry<CodeActionProvider> &codeActionProviderRegistry()
{
    static LanguageFeatureRegistry<CodeActionProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 悬停（hover 特性区块，languages.ts :2760 系） ====================

inline LanguageFeatureRegistry<HoverProvider> &hoverProviderRegistry()
{
    static LanguageFeatureRegistry<HoverProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 补全（suggest 特性区块，languages.ts :1560-1980 系） ====================

inline LanguageFeatureRegistry<CompletionItemProvider> &completionItemProviderRegistry()
{
    static LanguageFeatureRegistry<CompletionItemProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 内联补全（inlineCompletions 特性区块，languages.ts :739-1000 系） ====================
// 对位基准 languages.ts InlineCompletionTriggerKind / InlineCompletionContext /
// InlineCompletion / InlineCompletionsProvider（内部面收敛：changeHint / modelInfo /
// providerOptions / 事件面不承载，登记）。

inline LanguageFeatureRegistry<InlineCompletionsProvider> &inlineCompletionsProviderRegistry()
{
    static LanguageFeatureRegistry<InlineCompletionsProvider>
        registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

} // namespace nextpilot::plotscope::editor
