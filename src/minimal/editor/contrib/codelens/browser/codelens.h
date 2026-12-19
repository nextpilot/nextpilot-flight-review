#pragma once

// codelens.h —— Code Lens 模型与 provider 注册表（对位 VSCode 1.148.0）。
//
// 基准出处：
//   src/vs/editor/contrib/codelens/browser/codelens.ts:23-96
//     CodeLensModel(23) + getCodeLensModel(50, registry, model, token)：按 provider rank 收集，
//     再按 lineNumber → provider-rank → column 排序。
//   src/vs/editor/common/languageFeatureRegistry.ts  LanguageFeatureRegistry<CodeLensProvider>
//   src/vs/editor/common/config/editorOptions.ts:6319  editor.codeLens（默认 true）。
//
// 契约侧（CodeLens / CodeLensList / CodeLensProvider）按基准留在 editor/common/languages.h；
// 本文件只承载模型、注册表与聚合排序，层级与命名对位基准 codelens.ts。

#include "editor/common/languages.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::editor {

// 一条已解析的 lens + 其 provider 序号（对位 codelens.ts CodeLensItem.symbol/provider）。
struct CodeLensItem
{
    CodeLens symbol;
    int providerRank = 0;
};

// 对位基准 codelens.ts:23 CodeLensModel（本仓只保留排序后的 lenses 序列）。
class CodeLensModel
{
public:
    QList<CodeLensItem> lenses;
    bool isEmpty() const { return lenses.isEmpty(); }
};

// 对位基准 LanguageFeatureRegistry<CodeLensProvider> 的 ordered(model)：按注册序返回
// 该语言命中的 provider（languageIds 命中或空=不限）。全局唯一实例。
class CodeLensProviderRegistry
{
public:
    static CodeLensProviderRegistry &instance();

    void registerProvider(CodeLensProvider *provider);
    void unregisterProvider(CodeLensProvider *provider);
    QList<CodeLensProvider *> ordered(const QString &languageId) const;
    QList<CodeLensProvider *> all() const { return m_providers; }

private:
    QList<CodeLensProvider *> m_providers;
};

// 对位基准 codelens.ts:50 getCodeLensModel：跑一遍所有命中 provider，聚合并排序。
// 排序逐字对位基准（codelens.ts:78-94）：
//   startLineNumber ↑ → providerRank ↑ → startColumn ↑，相等稳定。
inline CodeLensModel getCodeLensModel(const CodeLensProviderRegistry &registry, const OutlineTarget &target)
{
    CodeLensModel result;
    const QList<CodeLensProvider *> providers = registry.ordered(target.languageId);
    for (int rank = 0; rank < providers.size(); ++rank)
    {
        CodeLensProvider *provider = providers.at(rank);
        if (!provider)
            continue;
        const CodeLensList list = provider->provideCodeLenses(target);
        for (const CodeLens &lens : list.lenses)
            result.lenses.append(CodeLensItem{lens, rank});
    }
    // 稳定插入排序（对位基准 comparator 的三级比较，QList 规模小，插入排序足够）。
    for (int i = 1; i < result.lenses.size(); ++i)
    {
        CodeLensItem key = result.lenses.at(i);
        int j = i - 1;
        auto less = [](const CodeLensItem &a, const CodeLensItem &b) {
            if (a.symbol.range.startLineNumber != b.symbol.range.startLineNumber)
                return a.symbol.range.startLineNumber < b.symbol.range.startLineNumber;
            if (a.providerRank != b.providerRank)
                return a.providerRank < b.providerRank;
            return a.symbol.range.startColumn < b.symbol.range.startColumn;
        };
        while (j >= 0 && less(key, result.lenses.at(j)))
        {
            result.lenses[j + 1] = result.lenses.at(j);
            --j;
        }
        result.lenses[j + 1] = key;
    }
    return result;
}

// 对位基准 editorOptions.ts:6319 editor.codeLens（默认 true）。
inline bool defaultCodeLensEnabled() { return true; }

// 本仓内置 Code Lens provider 的注册入口：基准里通用 lens 全靠扩展/LSP，核心自带的 provider 也都
// 从真实语义数据产 lens。本仓对齐这一做法——从已注册的 DocumentSymbolProvider 取真实符号，为每个
// 顶层符号在其定义行产一条 lens。由 CodeLensController 构造期显式注册（STATIC 库，避免静态自注册
// TU 被裁剪）；幂等（内部 std::once_flag）。
void registerBuiltinCodeLensProvider();

} // namespace nextpilot::plotscope::editor
