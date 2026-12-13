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
extern const Lexilla::LexerModule lmSQL;
extern const Lexilla::LexerModule lmConf;
extern const Lexilla::LexerModule lmMake;
extern const Lexilla::LexerModule lmDiff;
extern const Lexilla::LexerModule lmBatch;

namespace nextpilot::plotscope::scintillaeditor {

Scintilla::ILexer5 *createLexer(const QString &languageId)
{
    // languageId 来自 ILanguageService（contributes.languages / files.associations 的 id），
    // 本工厂按 VSCode 内置语言 id 造 lexer；其余返回 nullptr（不装 lexer，按纯文本显示）。
    // 一个 lexer 可服务多个语言 id（如 c/cpp/csharp 共用 lmCPP）。
    if (languageId == QLatin1String("lua"))
        return lmLua.Create();
    if (languageId == QLatin1String("python"))
        return lmPython.Create();
    if (languageId == QLatin1String("c") || languageId == QLatin1String("cpp") || languageId == QLatin1String("csharp"))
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
    if (languageId == QLatin1String("html") || languageId == QLatin1String("xml") || languageId == QLatin1String("php"))
        return lmHTML.Create();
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
    return nullptr;
}

} // namespace nextpilot::plotscope::scintillaeditor
