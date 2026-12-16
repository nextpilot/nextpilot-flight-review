#pragma once

// formatting.h —— 对位 VSCode editor/common/languages.ts 的格式化 provider 契约子集
// + languageFeatureRegistry.ts 的注册表（1.148.0）。
//
// 基准出处：
//   src/vs/editor/common/languages.ts:2040 TextEdit / :2060 DocumentFormattingEditProvider /
//   :2075 DocumentRangeFormattingEditProvider（节选行号按 1.148.0 languages.ts 特性区块）
//   src/vs/editor/common/languageFeatureRegistry.ts LanguageFeatureRegistry<T>
//
// 语言差异（登记）：同步返回（C++ 无 Promise）；DocumentSelector → languageIds()
// （空 = '*'）；TextEdit.range 用本仓 languages::Range（行列四元）。

#include <QList>
#include <QString>

#include "editor/common/languages.h"

namespace nextpilot::plotscope::editor {

// 对位 languages.ts TextEdit（range + newText）。
struct TextEdit
{
    Range range;
    QString newText;
};

// 对位 DocumentFormattingEditProvider：全文档格式化。
class DocumentFormattingEditProvider
{
public:
    virtual ~DocumentFormattingEditProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<TextEdit> provideDocumentFormattingEdits(const OutlineTarget &target) = 0;
};

// 对位 DocumentRangeFormattingEditProvider：选区格式化。
class DocumentRangeFormattingEditProvider
{
public:
    virtual ~DocumentRangeFormattingEditProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<TextEdit> provideDocumentRangeFormattingEdits(const OutlineTarget &target, const Range &range) = 0;
};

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

// 对位 languages.ts OnTypeFormattingEditProvider（:2040 系，E1-C2 gap 清理补录）：
// 打字触发格式化（provider 逐字符消费，triggerCharacters 收敛为空 = 全字符面）。
class OnTypeFormattingEditProvider
{
public:
    virtual ~OnTypeFormattingEditProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<TextEdit> provideOnTypeFormattingEdits(const OutlineTarget &target, int line1,
                                                         int column1, QChar ch) = 0;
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
