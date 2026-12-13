#include "ScintillaLexerFactory.h"

#include "ILexer.h"
#include "LexerModule.h"

// lexlib 的 LexerModule 工厂：各语言的全局模块实例（符号名以各 Lex*.cxx 为准）。
// 注意 CSS 的符号是 lmCss（小写 ss），其余为语言名大写。
extern const Lexilla::LexerModule lmLua;
extern const Lexilla::LexerModule lmPython;
extern const Lexilla::LexerModule lmCPP;
extern const Lexilla::LexerModule lmJSON;
extern const Lexilla::LexerModule lmYAML;
extern const Lexilla::LexerModule lmMarkdown;
extern const Lexilla::LexerModule lmBash;
extern const Lexilla::LexerModule lmCmake;
extern const Lexilla::LexerModule lmCss;
extern const Lexilla::LexerModule lmHTML;
// U7：xml/php 拆成 Lexilla 独立 lexer 模块（均由本仓已 vendored 的 LexHTML.cxx 导出，
// 零新增 vendored 文件）。lmHTML→"hypertext" / lmXML→"xml" / lmPHPSCRIPT→"phpscript"，
// 三者 GetName() 不同、语法状态不同（XML 严格标签栈、PHP 内嵌脚本），对位 VSCode 独立语言。
extern const Lexilla::LexerModule lmXML;
extern const Lexilla::LexerModule lmPHPSCRIPT;
extern const Lexilla::LexerModule lmSQL;
extern const Lexilla::LexerModule lmConf;
extern const Lexilla::LexerModule lmMake;
extern const Lexilla::LexerModule lmDiff;
extern const Lexilla::LexerModule lmBatch;
extern const Lexilla::LexerModule lmRust;
extern const Lexilla::LexerModule lmRuby;

namespace nextpilot::plotscope::scintillaeditor {

Scintilla::ILexer5 *createLexer(const QString &languageId)
{
    // languageId 来自 ILanguageService（contributes.languages / files.associations 的 id），
    // 本工厂按 VSCode 内置语言 id 造 lexer；其余返回 nullptr（不装 lexer，按纯文本显示）。
    // 一个 lexer 可服务多个语言 id：C-like 语言（c/cpp/csharp/javascript/typescript/java/
    // go/swift）共用 lmCPP，靠 configureLexer 按 languageId 下发各自的 keyword 表区分。
    if (languageId == QLatin1String("lua"))
        return lmLua.Create();
    if (languageId == QLatin1String("python"))
        return lmPython.Create();
    if (languageId == QLatin1String("c") || languageId == QLatin1String("cpp") ||
        languageId == QLatin1String("csharp") || languageId == QLatin1String("javascript") ||
        languageId == QLatin1String("javascriptreact") || languageId == QLatin1String("typescript") ||
        languageId == QLatin1String("typescriptreact") || languageId == QLatin1String("java") ||
        languageId == QLatin1String("go") || languageId == QLatin1String("swift"))
        return lmCPP.Create();
    if (languageId == QLatin1String("json") || languageId == QLatin1String("jsonc"))
        return lmJSON.Create();
    if (languageId == QLatin1String("yaml"))
        return lmYAML.Create();
    if (languageId == QLatin1String("markdown"))
        return lmMarkdown.Create();
    if (languageId == QLatin1String("shellscript") || languageId == QLatin1String("bash"))
        return lmBash.Create();
    if (languageId == QLatin1String("cmake"))
        return lmCmake.Create();
    if (languageId == QLatin1String("css") || languageId == QLatin1String("scss") ||
        languageId == QLatin1String("less"))
        return lmCss.Create();
    // U7：xml/php 不再与 html 共用 lmHTML，各用 Lexilla 独立 lexer。
    // 三者同出于 LexHTML.cxx 且共用 SCE_H_* 样式常量，故配色表（styleTableFor）
    // 仍统一走 kHtmlStyles；但语法状态机不同，GetName() 分别是 hypertext/xml/phpscript。
    if (languageId == QLatin1String("html"))
        return lmHTML.Create();
    if (languageId == QLatin1String("xml"))
        return lmXML.Create();
    if (languageId == QLatin1String("php"))
        return lmPHPSCRIPT.Create();
    if (languageId == QLatin1String("sql"))
        return lmSQL.Create();
    if (languageId == QLatin1String("ini") || languageId == QLatin1String("properties"))
        return lmConf.Create();
    if (languageId == QLatin1String("makefile"))
        return lmMake.Create();
    if (languageId == QLatin1String("diff"))
        return lmDiff.Create();
    if (languageId == QLatin1String("bat"))
        return lmBatch.Create();
    // F12：Rust/Ruby 走各自 Lexilla 独立 lexer（词法状态机与关键字集专属）。
    if (languageId == QLatin1String("rust"))
        return lmRust.Create();
    if (languageId == QLatin1String("ruby"))
        return lmRuby.Create();
    return nullptr;
}

} // namespace nextpilot::plotscope::scintillaeditor
