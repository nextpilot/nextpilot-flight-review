#include "editor/contrib/documentSymbols/browser/BuiltinDocumentSymbolProviders.h"
#include "editor/contrib/documentSymbols/browser/documentSymbols.h"

#include "editor/common/languages.h"
#include "editor/contrib/documentSymbols/browser/LineSymbolScanner.h"

#include <QRegularExpression>
#include <QString>
#include <QStringList>

#include <mutex>

// 内置语言符号 provider：按 languageId 分派声明行规则，产出顶层 DocumentSymbol。
// 取数手段是轻量正则（无语言服务器），契约与基准 DocumentSymbolProvider 1:1。

namespace nextpilot::plotscope::editor {

namespace {

class CppDocumentSymbolProvider final : public DocumentSymbolProvider
{
public:
    QString displayName() const override { return QStringLiteral("C/C++"); }
    QStringList languageIds() const override
    {
        return {QStringLiteral("c"), QStringLiteral("cpp"), QStringLiteral("cuda-cpp"), QStringLiteral("objective-c"),
                QStringLiteral("objective-cpp")};
    }
    QList<DocumentSymbol> provideDocumentSymbols(const OutlineTarget &target) override
    {
        // 规则表调用期构造，避免静态初始化抛异常（clang-tidy bugprone-throwing-static-initialization）。
        return scanLineSymbols(
            target.source,
            {
                {QRegularExpression(QStringLiteral(R"(^\s*namespace\s+([A-Za-z_]\w*))")), SymbolKind::Namespace},
                {QRegularExpression(QStringLiteral(R"(^\s*enum(?:\s+class)?\s+([A-Za-z_]\w*))")), SymbolKind::Enum},
                {QRegularExpression(QStringLiteral(R"(^\s*(?:class|struct|union)\s+([A-Za-z_]\w*))")),
                 SymbolKind::Class},
                // 函数声明：C++ 常见风格是签名行 + 下一行 '{'，故不强制本行有 '{'；
                // 用负向断言排除 if/for/while 等控制流，用行尾可选 '{'/';' 收口整行。
                {QRegularExpression(QStringLiteral(
                     R"(^\s*(?!(?:if|for|while|switch|catch|return|sizeof|delete|new)\b)(?![A-Za-z_]\w*\s*\()[\w:<>,\s\*&]+?\s+([A-Za-z_]\w*)\s*\([^;{}]*\).*$)")),
                 SymbolKind::Function},
            });
    }
};

class PythonDocumentSymbolProvider final : public DocumentSymbolProvider
{
public:
    QString displayName() const override { return QStringLiteral("Python"); }
    QStringList languageIds() const override { return {QStringLiteral("python")}; }
    QList<DocumentSymbol> provideDocumentSymbols(const OutlineTarget &target) override
    {
        return scanLineSymbols(target.source,
                               {
                                   {QRegularExpression(QStringLiteral(R"(^\s*class\s+([A-Za-z_]\w*))")),
                                    SymbolKind::Class, SymbolScopeStyle::Indentation},
                                   {QRegularExpression(QStringLiteral(R"(^\s*(?:async\s+)?def\s+([A-Za-z_]\w*))")),
                                    SymbolKind::Function, SymbolScopeStyle::Indentation},
                               });
    }
};

class JavaScriptDocumentSymbolProvider final : public DocumentSymbolProvider
{
public:
    QString displayName() const override { return QStringLiteral("JavaScript/TypeScript"); }
    QStringList languageIds() const override
    {
        return {QStringLiteral("javascript"), QStringLiteral("typescript"), QStringLiteral("javascriptreact"),
                QStringLiteral("typescriptreact")};
    }
    QList<DocumentSymbol> provideDocumentSymbols(const OutlineTarget &target) override
    {
        return scanLineSymbols(
            target.source,
            {
                {QRegularExpression(QStringLiteral(R"(^\s*(?:export\s+)?(?:default\s+)?class\s+([A-Za-z_$][\w$]*))")),
                 SymbolKind::Class},
                {QRegularExpression(
                     QStringLiteral(R"(^\s*(?:export\s+)?(?:default\s+)?(?:async\s+)?function\s+([A-Za-z_$][\w$]*))")),
                 SymbolKind::Function},
            });
    }
};

// provider 实例为进程级只读对象：注册后永不变，故用函数内静态。
CppDocumentSymbolProvider &cppProvider()
{
    static CppDocumentSymbolProvider provider;
    return provider;
}

PythonDocumentSymbolProvider &pythonProvider()
{
    static PythonDocumentSymbolProvider provider;
    return provider;
}

JavaScriptDocumentSymbolProvider &javaScriptProvider()
{
    static JavaScriptDocumentSymbolProvider provider;
    return provider;
}

} // namespace

void registerBuiltinDocumentSymbolProviders()
{
    static std::once_flag once;
    std::call_once(once, []() {
        DocumentSymbolProviderRegistry &registry = DocumentSymbolProviderRegistry::instance();
        registry.registerProvider(&cppProvider());
        registry.registerProvider(&pythonProvider());
        registry.registerProvider(&javaScriptProvider());
    });
}

} // namespace nextpilot::plotscope::editor
