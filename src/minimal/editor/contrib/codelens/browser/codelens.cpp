#include "editor/contrib/codelens/browser/codelens.h"

#include "editor/common/languages.h"
#include "editor/contrib/documentSymbols/browser/documentSymbols.h"
#include "editor/contrib/documentSymbols/browser/outlineModel.h"

#include <QString>
#include <QStringList>

#include <memory>
#include <mutex>

namespace nextpilot::plotscope::editor {
namespace {

// 对位基准 chat/promptSyntax 内置 provider 的做法：从真实语义数据（这里是可用的文档符号）
// 产 lens，而不是伪造引用计数。每个顶层符号一条 lens，落在符号定义行（selectionRange 首行），
// title 为"类别 + 名字"，command id 对位 reveal 语义（本仓 reveal 由 widget 点击处理）。
class SymbolCodeLensProvider final : public CodeLensProvider
{
public:
    QString displayName() const override { return QStringLiteral("Builtin Symbol Code Lens"); }

    // 空 selector = 不限语言（对位 '*'），与 DocumentSymbolProvider 集合同步。
    QStringList languageIds() const override { return {}; }

    CodeLensList provideCodeLenses(const OutlineTarget &target) override
    {
        CodeLensList out;
        // 真实数据源：跑一遍已注册的文档符号 provider（documentSymbols 的内置扫描器真实扫描源码）。
        std::unique_ptr<OutlineModel> outline =
            OutlineModel::create(target, DocumentSymbolProviderRegistry::instance());
        if (!outline)
            return out;
        for (const DocumentSymbol &symbol : outline->roots())
        {
            CodeLens lens;
            lens.range = symbol.selectionRange;
            lens.id = symbol.name;
            lens.hasCommand = true;
            lens.command.id = QStringLiteral("editor.action.revealSymbol");
            lens.command.title = QStringLiteral("%1 %2").arg(symbolKindLabel(symbol.kind), symbol.name);
            lens.command.arguments = {symbol.name, QString::number(symbol.selectionRange.startLineNumber)};
            out.lenses.append(lens);
        }
        return out;
    }
};

SymbolCodeLensProvider *symbolCodeLensProvider()
{
    static SymbolCodeLensProvider provider;
    return &provider;
}

} // namespace

void registerBuiltinCodeLensProvider()
{
    static std::once_flag once;
    std::call_once(once, []() { CodeLensProviderRegistry::instance().registerProvider(symbolCodeLensProvider()); });
}

// ==== 注册表实现（原 codelens.cpp 正文，重写文件时漏掉，此处补回）====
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
