#pragma once

// documentSymbols.h —— 对位 VSCode 的 documentSymbols.ts（contrib/browser 层）。
//
// 基准出处：
//   src/vs/editor/contrib/documentSymbols/browser/documentSymbols.ts
//     DocumentSymbolProviderRegistry（LanguageFeatureRegistry<DocumentSymbolProvider> 的实例）
//     getDocumentSymbols(...)（provider 聚合入口，本仓由 OutlineModel::create 承担）
//   src/vs/editor/common/languageFeatureRegistry.ts
//     LanguageFeatureRegistry<T>（注册表本体）
//
// 层级归属：注册表属贡献侧（browser 层），不在 common。契约 SymbolKind / DocumentSymbol /
// DocumentSymbolProvider 在 editor/common/languages.h（对位 editor/common/languages.ts），
// 本文件只 include 契约，不放契约定义——这样 common 不会反向依赖 browser。
//
// 承载差异：基准是 `export const DocumentSymbolProviderRegistry = new LanguageFeatureRegistry<...>()`
// 一个常量实例；本仓没有模板化的 feature registry，按语言特性各留一个具名注册表类
// （同类见 editor/contrib/codelens/browser/codelens.h 的 CodeLensProviderRegistry），语义一致。

#include "editor/common/languages.h"

#include <QList>
#include <QString>

namespace nextpilot::plotscope::editor {

// 对位基准 documentSymbols.ts 的 DocumentSymbolProviderRegistry 实例。
// 全局唯一实例（对位基准的模块级单例）。
class DocumentSymbolProviderRegistry
{
public:
    static DocumentSymbolProviderRegistry &instance();

    void registerProvider(DocumentSymbolProvider *provider);
    void unregisterProvider(DocumentSymbolProvider *provider);

    // 对位 ordered(model)：按注册序返回该语言可用的 provider（selector 命中或空=不限）。
    QList<DocumentSymbolProvider *> ordered(const QString &languageId) const;

    QList<DocumentSymbolProvider *> all() const { return m_providers; }

private:
    QList<DocumentSymbolProvider *> m_providers;
};

// 对位基准：VSCode 的 DocumentSymbolProvider 由各语言扩展在 activate 时注册（cpp / python /
// typescript-language-features）；本仓无 JS 宿主与语言服务器，内置 provider 由语言层自身一次性
// 注册，壳不介入装配。为何不是静态自注册 TU：ps_language_service 是 STATIC 库，"无人引用"的
// 对象文件会被链接器丢弃，静态注册器不执行，故改为显式函数，由 OutlineModelService 构造期调用。
//
// 幂等：重复调用只注册一次（内部 std::once_flag）。
void registerBuiltinDocumentSymbolProviders();

} // namespace nextpilot::plotscope::editor
