#pragma once

#include <QString>

// 把 vendored Lexilla 的 lexer 包成 Scintilla ILexer5 工厂。
// 不编 Lexilla 上游 src/Lexilla.cxx（它静态引用全部 lexer），这里只接本产品语言集
// （Lua/Python/C/C++/JSON/YAML/Markdown/Shell/CMake/CSS/HTML/XML/PHP/SQL/INI/Makefile/Diff/Batch）。
// XML/PHP 走 Lexilla 独立 lexer 模块（lmXML/lmPHPSCRIPT），不与 HTML 共用。
//
// 语言判定归 ILanguageService（`contributes.languages` + `files.associations`），
// 本工厂只按 languageId 造 lexer，不再自按后缀猜语言（原 `languageForPath` 已删：
// 后缀→语言的唯一事实源是 ILanguageService，Scintilla 不再自持一份）。

namespace Scintilla {
class ILexer5;
}

namespace nextpilot::plotscope::scintillaeditor {

// 返回新分配的 ILexer5*，由 Scintilla 经 SCI_SETILEXER 接管所有权；未知语言返回 nullptr。
Scintilla::ILexer5 *createLexer(const QString &languageId);

} // namespace nextpilot::plotscope::scintillaeditor
