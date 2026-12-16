#pragma once

// formatting.h —— 对位 VSCode editor/common/languageFeatureRegistry.ts 的格式化 provider 注册表。
// TextEdit 与三类 formatting provider 契约在 languages.h（对位 languages.ts）。
// 注册表承载有序 provider 表语义：后注册优先，languageId 匹配，空表不限语言。

#include <QList>
#include <QString>

#include "editor/common/languages.h"

namespace nextpilot::plotscope::editor {

// 对位 LanguageFeatureRegistry<T>（languageFeatureRegistry.ts）：语言匹配的 provider
// 有序表（后注册优先，基准 registry 语义）。format 单元持有 formatting 两类；
// hover/suggest 等 provider 复用同构模板承载（分文件登记）。
class DocumentFormattingEditProviderRegistry
{
public:
    static DocumentFormattingEditProviderRegistry &instance();
    void registerProvider(DocumentFormattingEditProvider *provider);
    void unregisterProvider(DocumentFormattingEditProvider *provider);
    // 对位 all(model)：languageId 匹配（空 = 不限）的 provider 列表。
    QList<DocumentFormattingEditProvider *> allFor(const QString &languageId) const;

private:
    QList<DocumentFormattingEditProvider *> m_providers;
};

class OnTypeFormattingEditProviderRegistry
{
public:
    static OnTypeFormattingEditProviderRegistry &instance();
    void registerProvider(OnTypeFormattingEditProvider *provider);
    void unregisterProvider(OnTypeFormattingEditProvider *provider);
    QList<OnTypeFormattingEditProvider *> allFor(const QString &languageId) const;

private:
    QList<OnTypeFormattingEditProvider *> m_providers;
};

class DocumentRangeFormattingEditProviderRegistry
{
public:
    static DocumentRangeFormattingEditProviderRegistry &instance();
    void registerProvider(DocumentRangeFormattingEditProvider *provider);
    void unregisterProvider(DocumentRangeFormattingEditProvider *provider);
    QList<DocumentRangeFormattingEditProvider *> allFor(const QString &languageId) const;

private:
    QList<DocumentRangeFormattingEditProvider *> m_providers;
};

} // namespace nextpilot::plotscope::editor
