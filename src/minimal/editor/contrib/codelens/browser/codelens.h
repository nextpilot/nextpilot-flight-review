#pragma once

// codelens.h —— Code Lens 的纯逻辑契约层（对位 VSCode 1.148.0）。
// 归位落点：editor/contrib/codelens/browser/codelens.h，对位基准同名 codelens.ts（其
// CodeLensModel :23 + getCodeLensModel :50 + languages.ts 的 CodeLens 契约族）。
// 原误放 editor/common/codeLensModel，按内容归位到基准同名文件 codelens.ts。
//
// 基准出处（1.148.0 实测）：
//   src/vs/editor/common/languages.ts:2484-2502
//     interface CodeLens { range; id?; command? }
//     interface CodeLensList { lenses; dispose? }
//     interface CodeLensProvider { onDidChange?; provideCodeLenses; resolveCodeLens? }
//   src/vs/editor/common/languageFeatureRegistry.ts  LanguageFeatureRegistry<CodeLensProvider>
//   src/vs/editor/contrib/codelens/browser/codelens.ts:23-96
//     CodeLensModel(23) + getCodeLensModel(50, registry, model, token)：按 provider rank 收集，
//     再按 lineNumber → provider-rank → column 排序。
//   src/vs/editor/common/config/editorOptions.ts:6319  editor.codeLens（默认 true）。
//
// 本仓承载说明（同 documentSymbols.h 的"实现范围声明"范式）：
//   * ITextModel → OutlineTarget（uri + languageId + 源码字节），provider 读它产 lens。
//   * Promise<CodeLensList> → 同步返回（§3.1 承载差异 C++ 无 Promise）。
//   * CancellationToken → 省略（单进程同步调用无取消点）。
//   * IDisposable → register/unregister 成对（无 service 容器可回收）。
//   * onDidChange 事件 → 由 widget 在内容变化时主动重算替代（同步轮询语义等价）。
//
// 【合理裁剪 · 如实登记】VSCode 核心对通用代码没有内置 CodeLensProvider：通用 lens 全部
// 来自扩展/LSP（extHostLanguageFeatures）。本仓无扩展系统/LSP（已裁决裁剪），故通用代码
// 在无 provider 注册时没有任何 lens 显示——这与基准核心行为一致，不是缺口。本仓额外提供
// 一个基于真实 DocumentSymbol 的内置 provider（BuiltinCodeLensProvider），其数据源真实，
// 语义对位基准 chat 的内置 provider（而非写死"N references"的假数据）。

#include "editor/common/languages.h"

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::editor {

// 对位基准 languages.ts:2484 Command（本仓只保留 id/title，arguments 用字符串列表承载）。
struct CodeLensCommand
{
    QString id;
    QString title;
    QStringList arguments;
};

// 对位基准 languages.ts:2484 CodeLens。
struct CodeLens
{
    Range range;
    QString id;
    CodeLensCommand command;
    bool hasCommand = false;
};

// 对位基准 languages.ts:2490 CodeLensList（本仓同步返回，dispose 语义由 provider 自行管理）。
struct CodeLensList
{
    QList<CodeLens> lenses;
};

// 对位基准 languages.ts:2495 CodeLensProvider。
// languageIds 空 = 不限语言（对位 '*' selector）。
class CodeLensProvider
{
public:
    virtual ~CodeLensProvider() = default;
    virtual QString displayName() const { return QString(); }
    virtual QStringList languageIds() const = 0;
    virtual CodeLensList provideCodeLenses(const OutlineTarget &target) = 0;
};

// 一条已解析的 lens + 其 provider 序号（对位 codelens.ts CodeLensItem.symbol/provider）。
struct CodeLensItem
{
    CodeLens symbol;
    int providerRank = 0;
};

// 对位基准 codelens.ts:36 CodeLensModel（本仓只保留排序后的 lenses 序列）。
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

// 对位基准 codelens.ts:45 getCodeLensModel：跑一遍所有命中 provider，聚合并排序。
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

} // namespace nextpilot::plotscope::editor
