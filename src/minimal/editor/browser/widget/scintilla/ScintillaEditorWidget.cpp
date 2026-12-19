#include "ScintillaEditorWidget.h"

#include "editor/contrib/find/browser/findWidget.h"
#include "editor/browser/services/codeEditorService.h"
#include "platform/editor/common/editor.h"
#include "ScintillaLexerFactory.h"
#include "ScintillaMinimap.h"
#include "ScintillaTextModel.h"
#include "ScintillaViewModel.h"
#include "editor/contrib/stickyScroll/browser/stickyScrollWidget.h"
#include "editor/browser/widget/codeEditor/codeEditorContributions.h"
#include "editor/browser/config/tabFocus.h"
#include "editor/common/config/editorZoom.h"
#include "editor/contrib/codelens/browser/codelensController.h"
#include "editor/contrib/folding/browser/folding.h"
#include "editor/contrib/stickyScroll/browser/stickyScrollController.h"
#include "editor/common/model/bracketPairsTextModelPart/colorizedBracketPairsDecorationProvider.h"
#include "editor/common/services/languageService.h"
#include "editor/contrib/codelens/browser/codelens.h"
#include "editor/browser/editorExtensions.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/theme/common/themeService.h"
#include "platform/configuration/common/configuration.h"
#include "platform/files/common/files.h"

#include <QClipboard>
#include <QColor>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QDebug>
#include <QFile>
#include <QGuiApplication>
#include <QFileSystemWatcher>
#include <QFileInfo>
#include <QKeyEvent>
#include <QPaintEvent>

#include <algorithm>
#include <limits>

#include "SciLexer.h"
#include "Scintilla.h"
#include "ScintillaEditBase.h"
#include "ScintillaEditUtil.h"

namespace nextpilot::plotscope::scintillaeditor {

// 内部承载控件：把 ScintillaEditBase 完全封装在实现文件内，公开头不再暴露基类。
// 真实键盘/右键/焦点事件落在本子控件上，这里回指宿主执行宿主钩子，再交内核默认处理。
class ScintillaEditorWidget::ScintillaEditFace final : public ScintillaEditBase
{
public:
    ScintillaEditFace(ScintillaEditorWidget *owner, QWidget *parent) : ScintillaEditBase(parent), m_owner(owner) {}

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        if (m_owner && m_owner->handleEditorKeyPress(event))
            return;
        ScintillaEditBase::keyPressEvent(event);
    }
    void contextMenuEvent(QContextMenuEvent *event) override
    {
        if (m_owner && m_owner->handleEditorContextMenu(event))
            return;
        ScintillaEditBase::contextMenuEvent(event);
    }
    void focusInEvent(QFocusEvent *event) override
    {
        ScintillaEditBase::focusInEvent(event);
        if (m_owner)
            m_owner->syncEditorReadonlyKey();
    }

private:
    ScintillaEditorWidget *m_owner;
};

namespace {
// glyph margin 的两个预留图元编号（承载层私有）：断点 / 暂停行。
// 基准由 CSS 类 + codicon 字体渲染（`codicon-debug-breakpoint` / `codicon-debug-stackframe`），
// 本仓无图标字体，按类名映射到这两个内核 marker（载体差异，映射表见 glyphMarginMarkerForClass）。
constexpr int kBreakpointMarker = 0; // SC_MARK_CIRCLE
constexpr int kDebugLineMarker = 1;  // SC_MARK_ARROW
} // namespace

namespace {

int colorToScintilla(const QColor &c) { return (c.red() << 16) | (c.green() << 8) | c.blue(); }

// 对位 VSCode autoClosingBrackets 的默认配对表（languages.ts 的 brackets 定义）：
// 返回开括号对应的闭括号，非开括号返回 '\0'。
char autoClosingFor(int ch)
{
    switch (ch)
    {
        case '(': return ')';
        case '[': return ']';
        case '{': return '}';
        default: return '\0';
    }
}

// 每种 lexer 的 style 编号互不相同，不能用一套 1..7 硬套。每张表按各自的
// SCE_* 命名常量建，token 名与主题服务的语义色一一对应（缺 token 走 fallback）。
// VSCode Dark+ 的语义色：comment #6A9955 / number #B5CEA8 / string #CE9178 /
// keyword #569CD6 / control(preprocessor) #C586C0 / type #4EC9B0 /
// function #DCDCAA / variable #9CDCFE / 前景 #D4D4D4。
struct StyleRule
{
    int style;
    const char *token;
    const char *fallback;
};

constexpr StyleRule kLuaStyles[] = {
    {SCE_LUA_COMMENT, "comment", "#6A9955"},
    {SCE_LUA_COMMENTLINE, "comment", "#6A9955"},
    {SCE_LUA_COMMENTDOC, "comment", "#6A9955"},
    {SCE_LUA_NUMBER, "number", "#B5CEA8"},
    {SCE_LUA_WORD, "keyword", "#569CD6"},
    {SCE_LUA_WORD2, "keyword", "#569CD6"},
    {SCE_LUA_WORD3, "keyword", "#569CD6"},
    {SCE_LUA_STRING, "string", "#CE9178"},
    {SCE_LUA_CHARACTER, "string", "#CE9178"},
    {SCE_LUA_LITERALSTRING, "string", "#CE9178"},
    // VSCode 无独立 "operator" color token（TextMate scope keyword.operator 继承前景色），
    // 故对齐 editor.foreground，避免用未登记 token 取到洋红哨兵。
    {SCE_LUA_OPERATOR, "editor.foreground", "#D4D4D4"},
    {SCE_LUA_IDENTIFIER, "editor.foreground", "#D4D4D4"},
    {SCE_LUA_PREPROCESSOR, "keyword", "#C586C0"},
};

constexpr StyleRule kPythonStyles[] = {
    {SCE_P_COMMENTLINE, "comment", "#6A9955"},
    {SCE_P_COMMENTBLOCK, "comment", "#6A9955"},
    {SCE_P_NUMBER, "number", "#B5CEA8"},
    {SCE_P_STRING, "string", "#CE9178"},
    {SCE_P_TRIPLE, "string", "#CE9178"},
    {SCE_P_TRIPLEDOUBLE, "string", "#CE9178"},
    {SCE_P_FSTRING, "string", "#CE9178"},
    {SCE_P_FTRIPLE, "string", "#CE9178"},
    {SCE_P_FTRIPLEDOUBLE, "string", "#CE9178"},
    {SCE_P_CHARACTER, "string", "#CE9178"},
    {SCE_P_WORD, "keyword", "#569CD6"},
    {SCE_P_WORD2, "keyword", "#569CD6"},
    {SCE_P_CLASSNAME, "type", "#4EC9B0"},
    {SCE_P_DEFNAME, "function", "#DCDCAA"},
    {SCE_P_OPERATOR, "editor.foreground", "#D4D4D4"},
    {SCE_P_IDENTIFIER, "editor.foreground", "#D4D4D4"},
    {SCE_P_DECORATOR, "keyword", "#C586C0"},
    {SCE_P_ATTRIBUTE, "variable", "#9CDCFE"},
};

// 自动缩进逻辑（onCharAdded）只对 Python/Lua 生效：块结构语言用 :: 或 then/do/end。
bool isPython(const QString &languageId) { return languageId == QLatin1String("python"); }

// C / C++（lmCPP）：类型名取 type，控制流关键字取 preprocessor（VSCode 的
// keyword.control 在 Dark+ 里是 #C586C0），预处理指令同色。
constexpr StyleRule kCppStyles[] = {
    {SCE_C_COMMENT, "comment", "#6A9955"},
    {SCE_C_COMMENTLINE, "comment", "#6A9955"},
    {SCE_C_COMMENTDOC, "comment", "#6A9955"},
    {SCE_C_COMMENTLINEDOC, "comment", "#6A9955"},
    {SCE_C_COMMENTDOCKEYWORD, "comment", "#6A9955"},
    {SCE_C_NUMBER, "number", "#B5CEA8"},
    {SCE_C_WORD, "keyword", "#569CD6"},
    {SCE_C_WORD2, "type", "#4EC9B0"},
    {SCE_C_GLOBALCLASS, "type", "#4EC9B0"},
    {SCE_C_STRING, "string", "#CE9178"},
    {SCE_C_CHARACTER, "string", "#CE9178"},
    {SCE_C_STRINGRAW, "string", "#CE9178"},
    {SCE_C_STRINGEOL, "string", "#CE9178"},
    {SCE_C_PREPROCESSOR, "preprocessor", "#C586C0"},
    {SCE_C_OPERATOR, "editor.foreground", "#D4D4D4"},
    {SCE_C_IDENTIFIER, "editor.foreground", "#D4D4D4"},
};

// JSON / JSONC（lmJSON）
constexpr StyleRule kJsonStyles[] = {
    {SCE_JSON_LINECOMMENT, "comment", "#6A9955"}, {SCE_JSON_BLOCKCOMMENT, "comment", "#6A9955"},
    {SCE_JSON_NUMBER, "number", "#B5CEA8"},       {SCE_JSON_STRING, "string", "#CE9178"},
    {SCE_JSON_STRINGEOL, "string", "#CE9178"},    {SCE_JSON_PROPERTYNAME, "variable", "#9CDCFE"},
    {SCE_JSON_KEYWORD, "keyword", "#569CD6"},     {SCE_JSON_LDKEYWORD, "keyword", "#569CD6"},
    {SCE_JSON_URI, "string", "#CE9178"},          {SCE_JSON_OPERATOR, "editor.foreground", "#D4D4D4"},
};

// YAML（lmYAML）
constexpr StyleRule kYamlStyles[] = {
    {SCE_YAML_COMMENT, "comment", "#6A9955"},
    {SCE_YAML_NUMBER, "number", "#B5CEA8"},
    {SCE_YAML_KEYWORD, "keyword", "#569CD6"},
    {SCE_YAML_IDENTIFIER, "variable", "#9CDCFE"},
    {SCE_YAML_REFERENCE, "preprocessor", "#C586C0"},
    {SCE_YAML_DOCUMENT, "preprocessor", "#C586C0"},
    {SCE_YAML_TEXT, "string", "#CE9178"},
    {SCE_YAML_OPERATOR, "editor.foreground", "#D4D4D4"},
};

// Markdown（lmMarkdown）：标题取 heading，强调取 emphasis，行内代码取 string。
constexpr StyleRule kMarkdownStyles[] = {
    {SCE_MARKDOWN_HEADER1, "heading", "#569CD6"},    {SCE_MARKDOWN_HEADER2, "heading", "#569CD6"},
    {SCE_MARKDOWN_HEADER3, "heading", "#569CD6"},    {SCE_MARKDOWN_HEADER4, "heading", "#569CD6"},
    {SCE_MARKDOWN_HEADER5, "heading", "#569CD6"},    {SCE_MARKDOWN_HEADER6, "heading", "#569CD6"},
    {SCE_MARKDOWN_STRONG1, "emphasis", "#DCDCAA"},   {SCE_MARKDOWN_STRONG2, "emphasis", "#DCDCAA"},
    {SCE_MARKDOWN_EM1, "emphasis", "#DCDCAA"},       {SCE_MARKDOWN_EM2, "emphasis", "#DCDCAA"},
    {SCE_MARKDOWN_LINK, "string", "#CE9178"},        {SCE_MARKDOWN_CODE, "string", "#CE9178"},
    {SCE_MARKDOWN_CODE2, "string", "#CE9178"},       {SCE_MARKDOWN_CODEBK, "string", "#CE9178"},
    {SCE_MARKDOWN_HRULE, "preprocessor", "#C586C0"}, {SCE_MARKDOWN_BLOCKQUOTE, "comment", "#6A9955"},
};

// Shell / Bash（lmBash）
constexpr StyleRule kBashStyles[] = {
    {SCE_SH_COMMENTLINE, "comment", "#6A9955"},
    {SCE_SH_NUMBER, "number", "#B5CEA8"},
    {SCE_SH_WORD, "keyword", "#569CD6"},
    {SCE_SH_STRING, "string", "#CE9178"},
    {SCE_SH_CHARACTER, "string", "#CE9178"},
    {SCE_SH_SCALAR, "variable", "#9CDCFE"},
    {SCE_SH_PARAM, "variable", "#9CDCFE"},
    {SCE_SH_BACKTICKS, "function", "#DCDCAA"},
    {SCE_SH_HERE_DELIM, "preprocessor", "#C586C0"},
    {SCE_SH_HERE_Q, "string", "#CE9178"},
    {SCE_SH_OPERATOR, "editor.foreground", "#D4D4D4"},
    {SCE_SH_IDENTIFIER, "editor.foreground", "#D4D4D4"},
};

// CMake（lmCmake）：命令取 keyword，变量取 variable。
constexpr StyleRule kCmakeStyles[] = {
    {SCE_CMAKE_COMMENT, "comment", "#6A9955"},     {SCE_CMAKE_STRINGDQ, "string", "#CE9178"},
    {SCE_CMAKE_STRINGLQ, "string", "#CE9178"},     {SCE_CMAKE_STRINGRQ, "string", "#CE9178"},
    {SCE_CMAKE_COMMANDS, "keyword", "#569CD6"},    {SCE_CMAKE_PARAMETERS, "variable", "#9CDCFE"},
    {SCE_CMAKE_VARIABLE, "variable", "#9CDCFE"},   {SCE_CMAKE_USERDEFINED, "variable", "#9CDCFE"},
    {SCE_CMAKE_WHILEDEF, "keyword", "#569CD6"},    {SCE_CMAKE_FOREACHDEF, "keyword", "#569CD6"},
    {SCE_CMAKE_IFDEFINEDEF, "keyword", "#569CD6"}, {SCE_CMAKE_MACRODEF, "function", "#DCDCAA"},
    {SCE_CMAKE_STRINGVAR, "variable", "#9CDCFE"},  {SCE_CMAKE_NUMBER, "number", "#B5CEA8"},
};

// CSS（lmCss）
constexpr StyleRule kCssStyles[] = {
    {SCE_CSS_COMMENT, "comment", "#6A9955"},
    {SCE_CSS_TAG, "type", "#4EC9B0"},
    {SCE_CSS_CLASS, "variable", "#9CDCFE"},
    {SCE_CSS_PSEUDOCLASS, "variable", "#9CDCFE"},
    {SCE_CSS_ID, "variable", "#9CDCFE"},
    {SCE_CSS_ATTRIBUTE, "variable", "#9CDCFE"},
    {SCE_CSS_VALUE, "string", "#CE9178"},
    {SCE_CSS_DOUBLESTRING, "string", "#CE9178"},
    {SCE_CSS_SINGLESTRING, "string", "#CE9178"},
    {SCE_CSS_IMPORTANT, "preprocessor", "#C586C0"},
    {SCE_CSS_DIRECTIVE, "keyword", "#569CD6"},
    {SCE_CSS_VARIABLE, "variable", "#9CDCFE"},
    {SCE_CSS_OPERATOR, "editor.foreground", "#D4D4D4"},
};

// HTML / XML（lmHTML）
constexpr StyleRule kHtmlStyles[] = {
    {SCE_H_COMMENT, "comment", "#6A9955"},
    {SCE_H_XCCOMMENT, "comment", "#6A9955"},
    {SCE_H_TAG, "keyword", "#569CD6"},
    {SCE_H_TAGUNKNOWN, "keyword", "#569CD6"},
    {SCE_H_TAGEND, "keyword", "#569CD6"},
    {SCE_H_XMLSTART, "keyword", "#569CD6"},
    {SCE_H_XMLEND, "keyword", "#569CD6"},
    {SCE_H_ATTRIBUTE, "variable", "#9CDCFE"},
    {SCE_H_ATTRIBUTEUNKNOWN, "variable", "#9CDCFE"},
    {SCE_H_NUMBER, "number", "#B5CEA8"},
    {SCE_H_DOUBLESTRING, "string", "#CE9178"},
    {SCE_H_SINGLESTRING, "string", "#CE9178"},
    {SCE_H_VALUE, "string", "#CE9178"},
    {SCE_H_ENTITY, "preprocessor", "#C586C0"},
    {SCE_H_OTHER, "editor.foreground", "#D4D4D4"},
};

// SQL（lmSQL）
constexpr StyleRule kSqlStyles[] = {
    {SCE_SQL_COMMENT, "comment", "#6A9955"},
    {SCE_SQL_COMMENTLINE, "comment", "#6A9955"},
    {SCE_SQL_COMMENTDOC, "comment", "#6A9955"},
    {SCE_SQL_COMMENTLINEDOC, "comment", "#6A9955"},
    {SCE_SQL_NUMBER, "number", "#B5CEA8"},
    {SCE_SQL_WORD, "keyword", "#569CD6"},
    {SCE_SQL_WORD2, "keyword", "#569CD6"},
    {SCE_SQL_STRING, "string", "#CE9178"},
    {SCE_SQL_CHARACTER, "string", "#CE9178"},
    {SCE_SQL_QUOTEDIDENTIFIER, "variable", "#9CDCFE"},
    {SCE_SQL_OPERATOR, "editor.foreground", "#D4D4D4"},
    {SCE_SQL_IDENTIFIER, "editor.foreground", "#D4D4D4"},
};

// INI / properties（lmConf）
constexpr StyleRule kConfStyles[] = {
    {SCE_CONF_COMMENT, "comment", "#6A9955"},    {SCE_CONF_NUMBER, "number", "#B5CEA8"},
    {SCE_CONF_STRING, "string", "#CE9178"},      {SCE_CONF_IDENTIFIER, "variable", "#9CDCFE"},
    {SCE_CONF_PARAMETER, "variable", "#9CDCFE"}, {SCE_CONF_DIRECTIVE, "keyword", "#569CD6"},
    {SCE_CONF_EXTENSION, "type", "#4EC9B0"},     {SCE_CONF_OPERATOR, "editor.foreground", "#D4D4D4"},
};

// Makefile（lmMake）
constexpr StyleRule kMakeStyles[] = {
    {SCE_MAKE_COMMENT, "comment", "#6A9955"},
    {SCE_MAKE_PREPROCESSOR, "keyword", "#569CD6"},
    {SCE_MAKE_IDENTIFIER, "variable", "#9CDCFE"},
    {SCE_MAKE_TARGET, "function", "#DCDCAA"},
    {SCE_MAKE_OPERATOR, "editor.foreground", "#D4D4D4"},
};

// Diff / patch（lmDiff）：删除行红、新增行绿，取错误色与注释色。
constexpr StyleRule kDiffStyles[] = {
    {SCE_DIFF_COMMENT, "comment", "#6A9955"},
    {SCE_DIFF_COMMAND, "keyword", "#569CD6"},
    {SCE_DIFF_HEADER, "preprocessor", "#C586C0"},
    {SCE_DIFF_POSITION, "variable", "#9CDCFE"},
    {SCE_DIFF_DELETED, "editorError.foreground", "#F44747"},
    {SCE_DIFF_ADDED, "comment", "#6A9955"},
    {SCE_DIFF_CHANGED, "number", "#B5CEA8"},
    {SCE_DIFF_PATCH_ADD, "comment", "#6A9955"},
    {SCE_DIFF_PATCH_DELETE, "editorError.foreground", "#F44747"},
};

// Batch（lmBatch）
constexpr StyleRule kBatchStyles[] = {
    {SCE_BAT_COMMENT, "comment", "#6A9955"},     {SCE_BAT_WORD, "keyword", "#569CD6"},
    {SCE_BAT_COMMAND, "keyword", "#569CD6"},     {SCE_BAT_LABEL, "preprocessor", "#C586C0"},
    {SCE_BAT_IDENTIFIER, "variable", "#9CDCFE"}, {SCE_BAT_OPERATOR, "editor.foreground", "#D4D4D4"},
};

// Rust（lmRust）：关键字/生命周期/宏各取 Dark+ 对应语义色。
constexpr StyleRule kRustStyles[] = {
    {SCE_RUST_COMMENTBLOCK, "comment", "#6A9955"},
    {SCE_RUST_COMMENTLINE, "comment", "#6A9955"},
    {SCE_RUST_COMMENTBLOCKDOC, "comment", "#6A9955"},
    {SCE_RUST_COMMENTLINEDOC, "comment", "#6A9955"},
    {SCE_RUST_NUMBER, "number", "#B5CEA8"},
    {SCE_RUST_WORD, "keyword", "#569CD6"},
    {SCE_RUST_WORD2, "type", "#4EC9B0"},
    {SCE_RUST_WORD3, "keyword", "#569CD6"},
    {SCE_RUST_WORD4, "keyword", "#569CD6"},
    {SCE_RUST_WORD5, "keyword", "#569CD6"},
    {SCE_RUST_WORD6, "keyword", "#569CD6"},
    {SCE_RUST_WORD7, "keyword", "#569CD6"},
    {SCE_RUST_STRING, "string", "#CE9178"},
    {SCE_RUST_STRINGR, "string", "#CE9178"},
    {SCE_RUST_CHARACTER, "string", "#CE9178"},
    {SCE_RUST_BYTESTRING, "string", "#CE9178"},
    {SCE_RUST_BYTESTRINGR, "string", "#CE9178"},
    {SCE_RUST_BYTECHARACTER, "string", "#CE9178"},
    {SCE_RUST_CSTRING, "string", "#CE9178"},
    {SCE_RUST_CSTRINGR, "string", "#CE9178"},
    {SCE_RUST_LIFETIME, "type", "#4EC9B0"},
    {SCE_RUST_MACRO, "function", "#DCDCAA"},
    {SCE_RUST_LEXERROR, "editorError.foreground", "#F44747"},
    {SCE_RUST_OPERATOR, "editor.foreground", "#D4D4D4"},
    {SCE_RUST_IDENTIFIER, "editor.foreground", "#D4D4D4"},
};

// Ruby（lmRuby）
constexpr StyleRule kRubyStyles[] = {
    {SCE_RB_COMMENTLINE, "comment", "#6A9955"},
    {SCE_RB_POD, "comment", "#6A9955"},
    {SCE_RB_NUMBER, "number", "#B5CEA8"},
    {SCE_RB_WORD, "keyword", "#569CD6"},
    {SCE_RB_WORD_DEMOTED, "keyword", "#569CD6"},
    {SCE_RB_STRING, "string", "#CE9178"},
    {SCE_RB_CHARACTER, "string", "#CE9178"},
    {SCE_RB_CLASSNAME, "type", "#4EC9B0"},
    {SCE_RB_MODULE_NAME, "type", "#4EC9B0"},
    {SCE_RB_DEFNAME, "function", "#DCDCAA"},
    {SCE_RB_REGEX, "string", "#CE9178"},
    {SCE_RB_GLOBAL, "variable", "#9CDCFE"},
    {SCE_RB_SYMBOL, "variable", "#9CDCFE"},
    {SCE_RB_INSTANCE_VAR, "variable", "#9CDCFE"},
    {SCE_RB_CLASS_VAR, "variable", "#9CDCFE"},
    {SCE_RB_BACKTICKS, "string", "#CE9178"},
    {SCE_RB_HERE_DELIM, "preprocessor", "#C586C0"},
    {SCE_RB_HERE_Q, "string", "#CE9178"},
    {SCE_RB_HERE_QQ, "string", "#CE9178"},
    {SCE_RB_HERE_QX, "string", "#CE9178"},
    {SCE_RB_STRING_Q, "string", "#CE9178"},
    {SCE_RB_STRING_QQ, "string", "#CE9178"},
    {SCE_RB_STRING_QX, "string", "#CE9178"},
    {SCE_RB_STRING_QR, "string", "#CE9178"},
    {SCE_RB_STRING_QW, "string", "#CE9178"},
    {SCE_RB_ERROR, "editorError.foreground", "#F44747"},
    {SCE_RB_OPERATOR, "editor.foreground", "#D4D4D4"},
    {SCE_RB_IDENTIFIER, "editor.foreground", "#D4D4D4"},
};

struct StyleTable
{
    const StyleRule *rules;
    int count;
};

template <size_t N> constexpr StyleTable tableOf(const StyleRule (&rules)[N]) { return {rules, static_cast<int>(N)}; }

// languageId → 配色表。一个语言 id 可映射到共享同一 lexer 的表。
// 返回 nullptr 表（count=0）时无语义着色，全部走 STYLE_DEFAULT。
StyleTable styleTableFor(const QString &languageId)
{
    // 用 QLatin1String 与 QString 比较（复用 QString::operator==(QLatin1String)），
    // 不构造临时 QByteArray 后取 constData（那会在分号处悬垂）。
    if (languageId == QLatin1String("lua"))
        return tableOf(kLuaStyles);
    if (languageId == QLatin1String("python"))
        return tableOf(kPythonStyles);
    // C-like 语言共用 lmCPP/SCE_C_*，配色表一致（关键字差异由下发 wordlist 决定）。
    if (languageId == QLatin1String("c") || languageId == QLatin1String("cpp") ||
        languageId == QLatin1String("csharp") || languageId == QLatin1String("javascript") ||
        languageId == QLatin1String("javascriptreact") || languageId == QLatin1String("typescript") ||
        languageId == QLatin1String("typescriptreact") || languageId == QLatin1String("java") ||
        languageId == QLatin1String("go") || languageId == QLatin1String("swift"))
        return tableOf(kCppStyles);
    if (languageId == QLatin1String("json") || languageId == QLatin1String("jsonc"))
        return tableOf(kJsonStyles);
    if (languageId == QLatin1String("yaml"))
        return tableOf(kYamlStyles);
    if (languageId == QLatin1String("markdown"))
        return tableOf(kMarkdownStyles);
    if (languageId == QLatin1String("shellscript") || languageId == QLatin1String("bash"))
        return tableOf(kBashStyles);
    if (languageId == QLatin1String("cmake"))
        return tableOf(kCmakeStyles);
    if (languageId == QLatin1String("css") || languageId == QLatin1String("scss") ||
        languageId == QLatin1String("less"))
        return tableOf(kCssStyles);
    if (languageId == QLatin1String("html") || languageId == QLatin1String("xml") || languageId == QLatin1String("php"))
        return tableOf(kHtmlStyles);
    if (languageId == QLatin1String("sql"))
        return tableOf(kSqlStyles);
    if (languageId == QLatin1String("ini") || languageId == QLatin1String("properties"))
        return tableOf(kConfStyles);
    if (languageId == QLatin1String("makefile"))
        return tableOf(kMakeStyles);
    if (languageId == QLatin1String("diff"))
        return tableOf(kDiffStyles);
    if (languageId == QLatin1String("bat"))
        return tableOf(kBatchStyles);
    if (languageId == QLatin1String("rust"))
        return tableOf(kRustStyles);
    if (languageId == QLatin1String("ruby"))
        return tableOf(kRubyStyles);
    return {nullptr, 0};
}

// 折叠 marker 槽位/符号与断点 marker 槽位分别归位各自贡献：
//   折叠 → editor/contrib/folding/browser/folding.{h,cpp}（FoldingController，对位 folding.ts）；
//   断点 → workbench/contrib/debug/browser/breakpointEditorContribution.{h,cpp}
//          （BreakpointEditorContribution，对位 breakpointEditorContribution.ts:1184）。

// 首行嗅探的输入：对位基准 `getAssociationByFirstline` 的 `firstLineText`——文档第一行
// 文本，去掉行尾 `\r`（CRLF 文件），UTF-8 解码。语言服务再去 BOM 后逐目正则匹配。
QString firstLineOf(const QByteArray &content)
{
    if (content.isEmpty())
        return QString();
    int end = content.indexOf('\n');
    if (end < 0)
        end = content.size();
    QByteArray line = content.left(end);
    if (line.endsWith('\r'))
        line.chop(1);
    return QString::fromUtf8(line);
}

// 各语言的语法关键字表（对位 VSCode TextMate grammar 的 keyword.control / keyword / support.type）。
// Lexilla 的 lmCPP/lmRust/lmRuby 都靠 SCI_SETKEYWORDS(n, ...) 注入，n 是 lexer 的 wordlist 槽位：
//   lmCPP  : 0=主关键字(SCE_C_WORD) 1=类型/次关键字(SCE_C_WORD2) 3=文档注释关键字
//   lmRust : 0=主关键字 1=内建类型 2=其它关键字 ...（SCE_RUST_WORD..WORD7 分别对应槽 0..6）
//   lmRuby : 0=关键字(SCE_RB_WORD)
// 表内容取各语言保留字，非 TextMate 逐 token 还原（Scintilla 底座形态差异），但提供真实语法着色。
struct KeywordSet
{
    QByteArray primary;   // 槽 0
    QByteArray secondary; // 槽 1
    QByteArray other;     // 槽 2（Rust "其它关键字"；其余语言未用）
    QByteArray doc;       // 槽 3（lmCPP 文档注释关键字）
};

KeywordSet keywordsFor(const QString &languageId)
{
    KeywordSet k;
    if (languageId == QLatin1String("lua"))
    {
        k.primary =
            "and break do else elseif end false for function goto if in local nil not or repeat return then true until while";
    }
    else if (languageId == QLatin1String("javascript") || languageId == QLatin1String("javascriptreact"))
    {
        k.primary =
            "await break case catch class const continue debugger default delete do else export extends false finally for from function if import in instanceof let new null of return static super switch this throw true try typeof var void while with yield async get set";
        k.secondary =
            "Array Boolean Date Error Function JSON Map Math Number Object Promise RegExp Set String Symbol WeakMap WeakSet arguments console document window undefined NaN Infinity Intl Proxy Reflect";
        k.doc = "TODO FIXME NOTE HACK XXX";
    }
    else if (languageId == QLatin1String("typescript") || languageId == QLatin1String("typescriptreact"))
    {
        k.primary =
            "abstract as asserts async await break case catch class const continue declare default delete do else enum export extends false finally for from function if implements import in infer instanceof interface is keyof let never new null of readonly return static super switch this throw true try type typeof undefined unique unknown var void while with yield any boolean number string object symbol";
        k.secondary =
            "Array Boolean Date Error Function JSON Map Math Number Object Promise RegExp Set String Symbol console document window undefined NaN Infinity";
        k.doc = "TODO FIXME NOTE HACK XXX";
    }
    else if (languageId == QLatin1String("java"))
    {
        k.primary =
            "abstract assert boolean break byte case catch char class const continue default do double else enum extends final finally float for goto if implements import instanceof int interface long native new package private protected public return short static strictfp super switch synchronized this throw throws transient try void volatile while true false null";
        k.secondary =
            "Object String StringBuilder Integer Long Double Float Boolean Character Number Math System Exception RuntimeException StringBuilder ArrayList HashMap List Map Set";
        k.doc = "TODO FIXME NOTE HACK XXX";
    }
    else if (languageId == QLatin1String("go"))
    {
        k.primary =
            "break case chan const continue default defer else fallthrough for func go goto if import interface map package range return select struct switch type var true false nil iota";
        k.secondary =
            "bool byte complex64 complex128 error float32 float64 int int8 int16 int32 int64 rune string uint uint8 uint16 uint32 uint64 uintptr any";
        k.doc = "TODO FIXME NOTE HACK XXX";
    }
    else if (languageId == QLatin1String("csharp"))
    {
        k.primary =
            "abstract as base bool break byte case catch char checked class const continue decimal default delegate do double else enum event explicit extern false finally fixed float for foreach goto if implicit in int interface internal is lock long namespace new null object operator out override params private protected public readonly ref return sbyte sealed short sizeof stackalloc static string struct switch this throw true try typeof uint ulong unchecked unsafe ushort using virtual void volatile while async await get set var dynamic nameof";
        k.secondary =
            "Array Boolean Console DateTime Dictionary Exception Guid Int32 Int64 List Math Object String Task Tuple";
        k.doc = "TODO FIXME NOTE HACK XXX";
    }
    else if (languageId == QLatin1String("swift"))
    {
        k.primary =
            "associatedtype as Any break case catch class continue default defer deinit didSet do dynamic else enum extension fallthrough false fileprivate final for func get guard if import in init inout internal is let mutating nil open operator override private protocol public repeat rethrows return self Self set static struct subscript super switch throw throws true try typealias unowned var weak where while willSet async await some";
        k.secondary =
            "Array Bool Character Dictionary Double Float Int Int8 Int16 Int32 Int64 Set String UInt UInt8 UInt16 UInt32 UInt64 Void";
        k.doc = "TODO FIXME NOTE HACK XXX";
    }
    else if (languageId == QLatin1String("rust"))
    {
        k.primary =
            "as async await break const continue crate dyn else enum extern false fn for if impl in let loop match mod move mut pub ref return self Self static struct super trait true type unsafe use where while";
        k.secondary =
            "bool char f32 f64 i8 i16 i32 i64 i128 isize str u8 u16 u32 u64 u128 usize String Vec Option Result Box dyn";
        k.other = "abstract become box do final macro override priv typeof unsized virtual yield try";
    }
    else if (languageId == QLatin1String("ruby"))
    {
        k.primary =
            "BEGIN END alias and begin break case class def defined? do else elsif end ensure false for if in module next nil not or redo rescue retry return self super then true undef unless until when while yield __FILE__ __LINE__ __ENCODING__";
    }
    return k;
}

} // namespace

ScintillaEditorWidget::ScintillaEditorWidget(nextpilot::plotscope::workbench::IThemeService *theme,
                                             const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                                             QWidget *parent,
                                             nextpilot::plotscope::workbench::ILanguageService *languages,
                                             nextpilot::plotscope::workbench::IConfigurationService *configuration)
    : QWidget(parent), m_ref(ref), m_theme(theme), m_languages(languages), m_configuration(configuration)
{
    // Scintilla 内核承载子控件先就位：后续模型/贡献/主题装配的 send 都转发到这里。
    m_scintilla = new ScintillaEditFace(this, this);
    m_scintilla->setGeometry(rect());
    // 焦点归编辑器本身（对位 VSCode 焦点在 editor domNode）：不设 focus proxy，
    // 否则 setFocus() 后 focusWidget 变成内部承载子控件，命令层的 active editor
    // 取不到、find 控件装配落空。按键经 keyPressEvent→sendEvent(m_scintilla) 转发。
    setFocusPolicy(Qt::StrongFocus);
    // 契约对象先就位：后续装载内容触发的脏回调/版本递增都要用到 model。
    m_textModel = std::make_unique<ScintillaTextModel>(this);
    m_viewModel = std::make_unique<ScintillaViewModel>(this, m_textModel.get());
    // 编辑器贡献装配：对位基准 CodeEditorContributions（codeEditorContributions.ts:14）
    // ——注册表收集描述、Eager 即时创建、延迟档经 getContribution 显式请求提前实例化。
    // ColorizedBracketPairsDecorationProvider 不走注册表：基准中它由 bracketPairs 模型
    // 部分实例化（模型层，非编辑器贡献）。
    m_contributions = std::make_unique<editor::CodeEditorContributions>(this);
    m_foldingController = editor::FoldingController::get(this);
    m_codeLensContribution =
        static_cast<editor::CodeLensContribution *>(getContribution(QString(editor::CodeLensContribution::ID)));
    m_bracketColorizationProvider = new editor::ColorizedBracketPairsDecorationProvider();
    m_stickyController =
        static_cast<editor::StickyScrollController *>(getContribution(QString(editor::StickyScrollController::ID)));
    // UTF-8 文档；缩进用空格，符合 Lua/Python 习惯。
    send(SCI_SETCODEPAGE, SC_CP_UTF8);
    send(SCI_SETTABWIDTH, 4);
    send(SCI_SETUSETABS, 0);
    // EOL 模式与 m_eol（默认 LF）保持一致：Scintilla 平台默认在 Windows 是 CRLF，
    // 不显式设置会导致 m_eol 声称 LF、实际键入 CRLF 的平台偏差（对位 VSCode model 默认 LF）。
    send(SCI_SETEOLMODE, static_cast<uptr_t>(SC_EOL_LF));
    send(SCI_SETINDENT, 4);
    send(SCI_SETFOLDFLAGS, SC_FOLDFLAG_LINEBEFORE_EXPANDED | SC_FOLDFLAG_LINEAFTER_EXPANDED);

    // 对位 EditorZoom.onDidChangeZoomLevel 消费（fontZoom.ts 语义）：全局缩放档位 →
    // SCI_SETZOOM（1 级 ≈ ±1pt，载体差异见 editorZoom.h 差异 2）；构造即应用当前档位。
    // 载体差异：基准订阅随 editor dispose 释放；本仓回调表无法反注册，QPointer 防悬挂。
    QPointer<ScintillaEditorWidget> zoomGuard(this);
    nextpilot::plotscope::editor::config::EditorZoom::instance().addZoomListener([zoomGuard, this](int level) {
        if (zoomGuard)
            send(SCI_SETZOOM, static_cast<uptr_t>(level));
    });
    send(SCI_SETZOOM, static_cast<uptr_t>(nextpilot::plotscope::editor::config::EditorZoom::instance().getZoomLevel()));

    // 行号（margin 0）+ 折叠（margin 1）+ glyph margin（margin 2，对位 VSCode GlyphMarginLane）。
    send(SCI_SETMARGINTYPEN, 0, SC_MARGIN_NUMBER);
    send(SCI_SETMARGINWIDTHN, 0, 42);
    send(SCI_SETMARGINTYPEN, 1, SC_MARGIN_SYMBOL);
    send(SCI_SETMARGINWIDTHN, 1, 16);
    send(SCI_SETMARGINSENSITIVEN, 1, 1);
    send(SCI_SETMARGINTYPEN, kGlyphMargin, SC_MARGIN_SYMBOL);
    send(SCI_SETMARGINWIDTHN, kGlyphMargin, 16);
    send(SCI_SETMARGINSENSITIVEN, kGlyphMargin, 1);
    send(SCI_MARKERDEFINE, kBreakpointMarker, SC_MARK_CIRCLE);
    send(SCI_MARKERDEFINE, kDebugLineMarker, SC_MARK_ARROW);

    send(SCI_SETINDENTATIONGUIDES, SC_IV_REAL);

    // 内容先就位：firstLine 嗅探要用首行，故 lexer 必须在 SETTEXT 之后装。
    QByteArray content;
    QFile file(m_ref.resource);
    if (file.open(QIODevice::ReadOnly))
    {
        content = file.readAll();
        send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>(content.constData()));
        // 记录初始内容：后续 fileChanged 只有内容真正变化才提示外部变更。
        m_knownContent = content;
        m_hasKnownContent = true;
    }
    // 装 lexer（SCI_SETILEXER 注入折叠计算能力）：语言判定四级，首行由已装载内容提供。
    configureLexer(firstLineOf(content));
    send(SCI_EMPTYUNDOBUFFER);
    send(SCI_SETSAVEPOINT);
    // 文本就位后再定义折叠 marker 并强制着色计算层级（SETTEXT 会重置折叠状态）。
    m_foldingController->onModelChanged();

    applyTheme();
    if (m_theme)
        m_themeConnection = m_theme->onDidChangeTheme([this](const QString &) { applyTheme(); });

    connect(m_scintilla, &ScintillaEditBase::savePointChanged, this, [this](bool dirty) { markDirty(dirty); });
    // 宿主通知面转发：外部贡献只依赖宿主信号，不感知内部 ScintillaEditBase。
    connect(m_scintilla, &ScintillaEditBase::charAdded, this, &ScintillaEditorWidget::charAdded);
    connect(m_scintilla, &ScintillaEditBase::updateUi, this, [this](Scintilla::Update) { Q_EMIT updateUi(); });
    connect(m_scintilla, &ScintillaEditBase::focusChanged, this, [this](bool focused) {
        if (focused)
            syncEditorReadonlyKey();
        Q_EMIT focusChanged(focused);
    });
    connect(m_scintilla, &ScintillaEditBase::dwellStart, this, &ScintillaEditorWidget::dwellStart);
    connect(m_scintilla, &ScintillaEditBase::dwellEnd, this, &ScintillaEditorWidget::dwellEnd);
    // 对位 CodeEditorContributions.onAfterFirstRender（codeEditorContributions.ts:58-61）：
    // 首次绘制后实例化 AfterFirstRender 档贡献（重复触发由 pending 判空兜底）。
    connect(m_scintilla, &ScintillaEditBase::painted, this, [this]() {
        if (m_contributions)
            m_contributions->onAfterFirstRender();
    });
    connect(m_scintilla, &ScintillaEditBase::marginClicked, this,
            [this](Scintilla::Position position, Scintilla::KeyMod modifiers, int margin) {
                onMarginClicked(static_cast<int>(position), static_cast<int>(modifiers), margin);
            });
    // Code Lens 点击（对位基准 CodeLensController 的 lens 点击 → command）：Scintilla 用
    // textAreaClicked，把点击行映射到该行附着的 lens 并执行 reveal command。
    connect(m_scintilla, &ScintillaEditBase::textAreaClicked, this,
            [this](Scintilla::Position line, int) { m_codeLensContribution->onTextAreaClick(static_cast<int>(line)); });
    connect(m_scintilla, &ScintillaEditBase::charAdded, this, &ScintillaEditorWidget::onCharAdded);
    connect(m_scintilla, &ScintillaEditBase::updateUi, this, [this]() {
        onUpdateUi();
        updateCursorStatus();
        // 选择/光标变化通知（对位 ICodeEditor.onDidChangeCursorSelection 的宿主挂点）。
        if (m_selectionChangedCallback)
            m_selectionChangedCallback();
        emit selectionChanged();
        emitCursorSelectionEvent();
        // relative/interval 行号随光标移动重算（对位基准 onDidChangeCursorPosition 触发行号重绘）。
        refreshLineNumbers();
    });

    // minimap（对位 VSCode editor/minimap）：文档编辑/滚动时刷新缩略图与视口框。
    // QPointer 保护析构期信号；走 scheduleRefresh() 合并到每帧一次，逐键输入不卡。
    connect(m_scintilla, &ScintillaEditBase::modified, this,
            [this](Scintilla::ModificationFlags type, Scintilla::Position, Scintilla::Position, Scintilla::Position,
                   const QByteArray &, Scintilla::Line, Scintilla::FoldLevel, Scintilla::FoldLevel) {
                // SCN_MODIFIED 也带样式/折叠级别/变更历史等非内容改动；基准 onDidChangeContent 只认内容改动。
                const auto flags = static_cast<int>(type);
                const bool contentChanged = (flags & static_cast<int>(Scintilla::ModificationFlags::InsertText)) != 0 ||
                                            (flags & static_cast<int>(Scintilla::ModificationFlags::DeleteText)) != 0;
                if (!contentChanged)
                {
                    if (m_minimap)
                        m_minimap->scheduleRefresh();
                    return;
                }
                // 内容代际递增（对位 ITextModel.getVersionId 的单调语义）。
                if (m_textModel)
                    m_textModel->bumpVersion();
                // 对位 ITextModel.onDidChangeContent：逐次通知模型持有者（多视图同步按次更新）。
                // 装载/同步写入不是用户编辑（基准里视图是模型镜像，写视图不回灌模型），按 m_internalUpdate 抑制。
                if (!m_internalUpdate && m_contentChangedCallback)
                    m_contentChangedCallback();
                // 对位 ITextModel.onDidChangeModelContent：模型事件不区分写入来源，
                // 装载/同步写入同样通知（订阅方自行按需忽略）。
                Q_EMIT ScintillaEditorWidget::contentChanged();
                // 契约事件负载：事件时刻快照（对位基准 fire(e)，不用回调里回读 getter）。
                {
                    editor::IModelContentChangedEvent event;
                    event.versionId = m_textModel ? static_cast<double>(m_textModel->getVersionId()) : 0.0;
                    event.eol = eol();
                    Q_EMIT ScintillaEditorWidget::modelContentEvent(event);
                }
                if (m_minimap)
                    m_minimap->scheduleRefresh();
                // 增删行会改变 totalLines，interval 的末行/relative 的行号都需重算。
                refreshLineNumbers();
                // 括号嵌套随编辑变化重算着色（对位基准 model 变更触发 decoration 刷新）。
                refreshBracketColorization();
                // 折叠层级随编辑变化 → sticky 作用域链重算。
                refreshStickyScroll();
                // Code Lens 数据源（文档符号）随编辑变化 → lens annotation 重算。
                refreshCodeLens();
            });
    connect(m_scintilla, &ScintillaEditBase::verticalScrolled, this, [this]() {
        if (m_minimap)
            m_minimap->scheduleRefresh();
        // sticky scroll 随视口滚动重算作用域链（对位基准 onDidScrollChange）。
        refreshStickyScroll();
    });
    // 首屏就位：applyTheme 已设好各 style 前景色，minimap 首次绘制能取到正确配色。
    syncMinimap();

    // 状态栏 Ln/Col（对位 VSCode 光标位置项）：目目由 EditorContribution 声明式注册一次，
    // 这里只推运行态文案（updateEntry 只更新 m_specs 中已声明目目），不逐 widget addEntry 累积同 id。
    updateCursorStatus();

    // 文件外部变更监听（对位 VSCode TextFileEditor.onDidFilesChange）：提示用户文件已变更。
    installFileWatch();

    // minimap 配置接线（对位 VSCode editor.minimap.*）：读取设置并订阅运行期变更。
    applyMinimapConfig();
    // 行号配置接线（对位 VSCode editor.lineNumbers）：默认 on 走原生 margin，
    // relative/interval 切 margin text 并在光标/内容变化时刷新。
    applyLineNumbersConfig();
    // 括号对彩色化接线（对位 VSCode editor.bracketPairColorization.*）。
    applyBracketColorizationConfig();
    // sticky scroll 接线（对位 VSCode editor.stickyScroll.*）。
    m_stickyController->readConfiguration(m_configuration);
    // Code Lens 接线（对位 VSCode editor.codeLens）：构造期注册本仓内置的真实符号 provider。
    editor::registerBuiltinCodeLensProvider();
    m_codeLensContribution->applyConfiguration(m_configuration);
    if (m_configuration)
        m_configSubscription =
            m_configuration->onDidChangeConfiguration([this](const workbench::IConfigurationChangeEvent &event) {
                if (event.affectsConfiguration(QStringLiteral("editor.minimap")))
                    applyMinimapConfig();
                if (event.affectsConfiguration(QStringLiteral("editor.lineNumbers")))
                    applyLineNumbersConfig();
                if (event.affectsConfiguration(QStringLiteral("editor.bracketPairColorization")))
                    applyBracketColorizationConfig();
                if (event.affectsConfiguration(QStringLiteral("editor.stickyScroll")))
                    m_stickyController->readConfiguration(m_configuration);
                if (event.affectsConfiguration(QStringLiteral("editor.codeLens")))
                    m_codeLensContribution->applyConfiguration(m_configuration);
            });
    // 对位 codeEditorWidget.ts:2237 `EditorContextKeys.readOnly.bindTo(contextKeyService)`：
    // 构造即把本编辑器的 readOnly 写进 editorReadonly 键（默认 false）。
    syncEditorReadonlyKey();
}

void ScintillaEditorWidget::applyMinimapConfig()
{
    // 对位 VSCode IEditorMinimapOptions 默认值：enabled=true / size=proportional /
    // showSlider=mouseover / renderCharacters=true / maxColumn=120。
    bool enabled = true;
    bool renderCharacters = true;
    bool sliderMouseOver = true;
    int maxColumn = 120;
    ScintillaMinimap::Size minimapSize = ScintillaMinimap::Size::Proportional;
    if (m_configuration)
    {
        const auto get = [this](const char *key) { return m_configuration->getValue(QString::fromLatin1(key)); };
        const QJsonValue ev = get("editor.minimap.enabled");
        if (ev.isBool())
            enabled = ev.toBool();
        const QJsonValue rv = get("editor.minimap.renderCharacters");
        if (rv.isBool())
            renderCharacters = rv.toBool();
        const QString slider = get("editor.minimap.showSlider").toString(QStringLiteral("mouseover"));
        sliderMouseOver = slider != QLatin1String("always");
        const QJsonValue cv = get("editor.minimap.maxColumn");
        if (cv.isDouble() && cv.toInt() > 0)
            maxColumn = cv.toInt();
        // 对位基准 IEditorMinimapOptions.size（默认 'proportional'）。
        const QString size = get("editor.minimap.size").toString(QStringLiteral("proportional"));
        if (size == QLatin1String("fill"))
            minimapSize = ScintillaMinimap::Size::Fill;
        else if (size == QLatin1String("fit"))
            minimapSize = ScintillaMinimap::Size::Fit;
    }
    m_minimapRenderCharacters = renderCharacters;
    m_minimapSliderMouseOver = sliderMouseOver;
    m_minimapMaxColumn = maxColumn;
    setMinimapEnabled(enabled); // enabled 变化会触发 syncMinimap 懒创建
    if (m_minimap)
    {
        m_minimap->setRenderCharacters(renderCharacters);
        m_minimap->setShowSliderMouseOver(sliderMouseOver);
        m_minimap->setMaxColumn(maxColumn);
        m_minimap->setSize(minimapSize);
    }
}

void ScintillaEditorWidget::setFileService(files::IFileService *service)
{
    if (m_fileService == service)
        return;
    m_fileService = service;
    // 注入服务后重建监听：优先走契约，回退项清掉避免双源重复通知。
    // 注意：watch/onDidFilesChange 的退订句柄捕获的是 FileService/provider（this），
    // 其寿命不保证长于本 widget；此时 dispose() 反会解引用已析构的捕获对象 → UAF。
    // 故这里只 reset（不 dispose）——被捕获对象死后这些 lambda 本就再不会被 fire。
    m_fileWatchHandle.reset();
    m_fileChangeSubscription.reset();
    if (m_fileWatcher)
    {
        m_fileWatcher->deleteLater();
        m_fileWatcher = nullptr;
    }
    installFileWatch();
}

void ScintillaEditorWidget::installFileWatch()
{
    if (m_ref.resource.isEmpty() || !QFileInfo::exists(m_ref.resource))
        return;
    if (m_fileService)
    {
        // 对位 VSCode TextFileEditor：经 IFileService.watch + onDidFilesChange 感知外部变更。
        m_fileWatchHandle = m_fileService->watch(foundation::URI::file(m_ref.resource), files::IWatchOptions{});
        m_fileChangeSubscription = m_fileService->onDidFilesChange()([this](const files::FileChangesEvent &event) {
            for (const files::IFileChange &change : event.changes())
                if (change.type == files::FileChangeType::Updated && change.resource.path() == m_ref.resource)
                    onFileChanged(m_ref.resource);
        });
        return;
    }
    // 无 IFileService：回退自管 QFileSystemWatcher（独立测试构造，老路径保留）。
    m_fileWatcher = new QFileSystemWatcher(this);
    m_fileWatcher->addPath(m_ref.resource);
    connect(m_fileWatcher, &QFileSystemWatcher::fileChanged, this, &ScintillaEditorWidget::onFileChanged);
}

void ScintillaEditorWidget::dispose()
{
    if (m_disposed)
        return;
    m_disposed = true;
    // 对位基准 CodeEditorWidget.dispose：先驱动贡献 dispose（此时本对象仍完整，
    // 贡献里的 ICodeEditor 契约回调是有效的真实操作），再断主题订阅。
    if (m_contributions)
        m_contributions->dispose();
    if (m_themeConnection)
    {
        QObject::disconnect(m_themeConnection);
        m_themeConnection = {};
    }
}

ScintillaEditorWidget::~ScintillaEditorWidget()
{
    // 对位基准：贡献 dispose 由宿主在编辑器存活时显式调用（见 dispose()）。
    // 析构体执行时本对象的 ICodeEditor 子对象虚表已回退到抽象基类，贡献里经契约
    // 回调本对象会落到纯虚槽（pure virtual method called）——故此处只释放、不驱动。
    if (!m_disposed && m_contributions)
        qWarning("ScintillaEditorWidget destroyed without dispose(): editor contributions "
                 "were not disposed by the owner");
    if (m_themeConnection)
        QObject::disconnect(m_themeConnection);
    // 三个退订句柄捕获的 this（config / fileService / provider）都是外部注入的原始指针，
    // 寿命不保证长于本 widget（测试里常是局部构造）。此时 dispose() 会解引用已析构的
    // 捕获对象 → UAF（实测 QFileSystemWatcher::removePath 跳 0x0）。故不在此 dispose，
    // 交给 unique_ptr 析构只 delete；被捕获对象死后这些 listener 也不会再被 fire。
}

std::intptr_t ScintillaEditorWidget::send(unsigned int message, std::uintptr_t wParam, std::intptr_t lParam) const
{
    return m_scintilla ? m_scintilla->send(message, wParam, lParam) : 0;
}

QWidget *ScintillaEditorWidget::viewport() const { return m_scintilla ? m_scintilla->viewport() : nullptr; }
QWidget *ScintillaEditorWidget::getDomNode() { return this; }
QWidget *ScintillaEditorWidget::getContainerDomNode() { return parentWidget(); }

// ---- 输入/焦点/hover 契约事件：把承载 signal 转成 ICodeEditor 语义事件 ----
std::unique_ptr<base::IDisposable> ScintillaEditorWidget::onDidType(std::function<void(const QString &)> listener)
{
    const QMetaObject::Connection connection =
        connect(this, &ScintillaEditorWidget::charAdded, this,
                [callback = std::move(listener)](int ch) { callback(QString(QChar(ch))); });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

std::unique_ptr<base::IDisposable> ScintillaEditorWidget::onDidFocusEditorText(std::function<void()> listener)
{
    const QMetaObject::Connection connection =
        connect(this, &ScintillaEditorWidget::focusChanged, this, [callback = std::move(listener)](bool focused) {
            if (focused)
                callback();
        });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

std::unique_ptr<base::IDisposable> ScintillaEditorWidget::onDidBlurEditorText(std::function<void()> listener)
{
    const QMetaObject::Connection connection =
        connect(this, &ScintillaEditorWidget::focusChanged, this, [callback = std::move(listener)](bool focused) {
            if (!focused)
                callback();
        });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

std::unique_ptr<base::IDisposable> ScintillaEditorWidget::onDidHover(std::function<void(int x, int y)> listener)
{
    const QMetaObject::Connection connection =
        connect(this, &ScintillaEditorWidget::dwellStart, this,
                [callback = std::move(listener)](int x, int y) { callback(x, y); });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

std::unique_ptr<base::IDisposable> ScintillaEditorWidget::onDidHoverEnd(std::function<void()> listener)
{
    const QMetaObject::Connection connection =
        connect(this, &ScintillaEditorWidget::dwellEnd, this, [callback = std::move(listener)]() { callback(); });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

std::unique_ptr<base::IDisposable>
ScintillaEditorWidget::onMouseDown(std::function<void(const editor::IEditorMouseEvent &)> listener)
{
    // 把承载 glyph margin 点击翻译成 VSCode IEditorMouseEvent：target 为 IMouseTargetMargin，
    // type=GUTTER_GLYPH_MARGIN，position 为 1 基行号；外部只见契约事件，不知 Scintilla margin 编号。
    const QMetaObject::Connection connection = connect(this, &ScintillaEditorWidget::marginClickedAt, this,
                                                       [callback = std::move(listener)](int margin, int line0) {
                                                           Q_UNUSED(margin);
                                                           editor::IMouseTargetMargin target;
                                                           target.type = editor::MouseTargetType::GUTTER_GLYPH_MARGIN;
                                                           target.position = editor::core::Position(line0 + 1, 1);
                                                           editor::IEditorMouseEvent event;
                                                           event.target = target;
                                                           callback(event);
                                                       });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

// ---------------------------------------------------------------------------
// ICodeEditor 语义操作面实现：每条能力映射到承载层工具函数（SCI 消息封在此处）。
// 契约调用方只见中性语义，不感知 Scintilla。
namespace {
using editor::scintillaEdit::FoldAction;
} // namespace

int ScintillaEditorWidget::positionBefore(int pos) const { return editor::scintillaEdit::positionBefore(this, pos); }
int ScintillaEditorWidget::positionAfter(int pos) const { return editor::scintillaEdit::positionAfter(this, pos); }
QByteArray ScintillaEditorWidget::wholeText() const { return editor::scintillaEdit::wholeText(this); }
bool ScintillaEditorWidget::canUndo() const { return editor::scintillaEdit::canUndo(this); }
void ScintillaEditorWidget::undoText() { editor::scintillaEdit::undoText(this); }
int ScintillaEditorWidget::wordStartPos(int pos, bool whitespace) const
{
    return editor::scintillaEdit::wordStartPos(this, pos, whitespace);
}
int ScintillaEditorWidget::wordEndPos(int pos, bool whitespace) const
{
    return editor::scintillaEdit::wordEndPos(this, pos, whitespace);
}
void ScintillaEditorWidget::deleteWordLeft() { editor::scintillaEdit::deleteWordLeft(this); }
void ScintillaEditorWidget::deleteWordRight() { editor::scintillaEdit::deleteWordRight(this); }
void ScintillaEditorWidget::moveWord(bool wordEnd, bool extend, bool left)
{
    editor::scintillaEdit::moveWordByMessage(this, editor::scintillaEdit::wordNavMessage(wordEnd, extend, left));
}
int ScintillaEditorWidget::moveWordPart(bool extend, bool left)
{
    return editor::scintillaEdit::moveWordPart(this, editor::scintillaEdit::wordPartMoveMessage(extend, left));
}
void ScintillaEditorWidget::paraUp() { editor::scintillaEdit::paraUp(this); }
void ScintillaEditorWidget::paraDown() { editor::scintillaEdit::paraDown(this); }
void ScintillaEditorWidget::wordRight() { editor::scintillaEdit::wordRight(this); }
void ScintillaEditorWidget::wordLeft() { editor::scintillaEdit::wordLeft(this); }
int ScintillaEditorWidget::firstVisibleLine() const { return editor::scintillaEdit::firstVisibleLine(this); }
void ScintillaEditorWidget::setFirstVisibleLine(int line1) { editor::scintillaEdit::setFirstVisibleLine(this, line1); }
QPoint ScintillaEditorWidget::positionPoint(int pos) const { return editor::scintillaEdit::positionPoint(this, pos); }
QPoint ScintillaEditorWidget::viewportOrigin() const { return viewport()->mapTo(this, QPoint(0, 0)); }
int ScintillaEditorWidget::positionFromPointClose(int x, int y) const
{
    return editor::scintillaEdit::positionFromPointClose(this, x, y);
}
int ScintillaEditorWidget::lineHeightPx() const { return editor::scintillaEdit::lineHeightPx(this); }
bool ScintillaEditorWidget::isLineVisible(int line0) const { return editor::scintillaEdit::isLineVisible(this, line0); }

// ===== 折叠模型承载（对位 foldingModel.ts FoldingModel / foldingRanges.ts FoldingRegions）=====
// 把 Scintilla 逐行 fold-level 翻译成中性的 FoldingRegion 区间树。区间按 startLineNumber 升序，
// parentIndex 由 level 栈算，level 自根 1 起；isCollapsed 读 SCI_GETFOLDEXPANDED。
namespace {
class ScintillaFoldingModel final : public editor::FoldingModel
{
public:
    explicit ScintillaFoldingModel(ScintillaEditorWidget *editor) : m_editor(editor) {}

    void rebuild() override
    {
        m_regions.clear();
        // 对位 folding.ts:_onModelChanged：强制全文着色让 lexer 重算 fold level，再读快照。
        m_editor->send(SCI_COLOURISE, 0, -1);
        const int lineCount = static_cast<int>(m_editor->send(SCI_GETLINECOUNT, 0, 0));
        // 逐行原始 fold level（0 基行）。
        QVector<int> raw(lineCount);
        for (int i = 0; i < lineCount; ++i)
            raw[i] = static_cast<int>(m_editor->send(SCI_GETFOLDLEVEL, static_cast<uptr_t>(i)));

        // header 行开区间：end = 第一个 level<=自身 的后续行之前；parent = 最近 level<自身 的 header。
        QVector<int> headerLines; // 0 基，升序
        for (int i = 0; i < lineCount; ++i)
        {
            if ((raw[i] & SC_FOLDLEVELHEADERFLAG) != 0)
                headerLines.append(i);
        }
        for (int h = 0; h < headerLines.size(); ++h)
        {
            const int line0 = headerLines[h];
            const int num = (raw[line0] & SC_FOLDLEVELNUMBERMASK) - static_cast<int>(SC_FOLDLEVELBASE);
            int end0 = lineCount - 1;
            for (int j = line0 + 1; j < lineCount; ++j)
            {
                const int jnum = (raw[j] & SC_FOLDLEVELNUMBERMASK) - static_cast<int>(SC_FOLDLEVELBASE);
                if (jnum <= num)
                {
                    end0 = j - 1;
                    break;
                }
            }
            editor::FoldingRegion region;
            region.startLineNumber = line0 + 1; // 1 基
            region.endLineNumber = end0 + 1;
            region.regionIndex = h;
            region.parentIndex = -1;
            // 最近一个 level 更小且真正包含本区间的 header 作为父。
            for (int p = h - 1; p >= 0; --p)
            {
                const int pline = headerLines[p];
                const int pnum = (raw[pline] & SC_FOLDLEVELNUMBERMASK) - static_cast<int>(SC_FOLDLEVELBASE);
                if (pnum < num)
                {
                    region.parentIndex = p;
                    break;
                }
            }
            region.isCollapsed = (m_editor->send(SCI_GETFOLDEXPANDED, static_cast<uptr_t>(line0)) == 0);
            m_regions.append(region);
        }
        // level 自根 1 起：parent 链的长度 + 1。
        for (int h = 0; h < m_regions.size(); ++h)
        {
            int level = 1;
            int p = m_regions[h].parentIndex;
            while (p >= 0)
            {
                ++level;
                p = m_regions[p].parentIndex;
            }
            m_regions[h].level = level;
        }
    }

    QList<editor::FoldingRegion> getAllRegions() const override { return m_regions; }

    std::optional<editor::FoldingRegion> getRegionAtLine(int lineNumber) const override
    {
        const auto list = getAllRegionsAtLine(lineNumber, {});
        return list.isEmpty() ? std::nullopt : std::optional<editor::FoldingRegion>(list.first());
    }

    QList<editor::FoldingRegion> getAllRegionsAtLine(int lineNumber,
                                                     const editor::FoldingRegionFilter &filter) const override
    {
        QList<editor::FoldingRegion> result;
        // 最内层：包含该行且 startLineNumber 最大者。
        int index = -1;
        for (int i = 0; i < m_regions.size(); ++i)
        {
            if (m_regions[i].containsLine(lineNumber) &&
                (index < 0 || m_regions[i].startLineNumber >= m_regions[index].startLineNumber))
                index = i;
        }
        int level = 1;
        while (index >= 0)
        {
            const editor::FoldingRegion current = m_regions[index];
            if (!filter || filter(current, level))
                result.append(current);
            ++level;
            index = current.parentIndex;
        }
        return result;
    }

    QList<editor::FoldingRegion> getRegionsInside(const editor::FoldingRegion *region,
                                                  const editor::FoldingRegionFilter &filter) const override
    {
        QList<editor::FoldingRegion> result;
        const int begin = region ? region->regionIndex + 1 : 0;
        const int endLine = region ? region->endLineNumber : std::numeric_limits<int>::max();
        // level 栈：按 containment 计算层级（对位 foldingModel.ts:283 levelStack）。
        QList<editor::FoldingRegion> stack;
        for (int i = begin; i < m_regions.size(); ++i)
        {
            const editor::FoldingRegion current = m_regions[i];
            if (current.startLineNumber >= endLine)
                break;
            while (!stack.isEmpty() && !current.containedBy(stack.last()))
                stack.removeLast();
            stack.append(current);
            if (!filter || filter(current, stack.size()))
                result.append(current);
        }
        return result;
    }

    void toggleCollapseState(const QList<editor::FoldingRegion> &regions) override
    {
        // 承载翻译：逐区间下发 SCI_FOLDLINE Toggle，并刷新本地 isCollapsed 快照。
        for (const editor::FoldingRegion &region : regions)
        {
            if (region.regionIndex < 0 || region.regionIndex >= m_regions.size())
                continue;
            const int line0 = region.startLineNumber - 1;
            m_editor->send(SCI_FOLDLINE, static_cast<uptr_t>(line0), static_cast<uptr_t>(SC_FOLDACTION_TOGGLE));
            m_regions[region.regionIndex].isCollapsed = !m_regions[region.regionIndex].isCollapsed;
        }
        changed.fire();
    }

    std::unique_ptr<base::IDisposable> onDidChange(std::function<void()> listener) override
    {
        return changed.subscribe(std::move(listener));
    }

private:
    friend class ::nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget;
    ScintillaEditorWidget *m_editor = nullptr;
    QList<editor::FoldingRegion> m_regions;
    // 轻量事件（对位 Emitter<FoldingModelChangeEvent>，本仓只发折叠态变化通知）。
    struct Event
    {
        QList<std::function<void()>> listeners;
        std::unique_ptr<base::IDisposable> subscribe(std::function<void()> cb)
        {
            listeners.append(std::move(cb));
            const int id = listeners.size() - 1;
            return base::toDisposable([this, id]() { /* 保序：置空占位，回调遍历时跳过 */
                                                     if (id < listeners.size())
                                                         listeners[id] = {};
            });
        }
        void fire()
        {
            for (const auto &cb : listeners)
                if (cb)
                    cb();
        }
    } changed;
};
} // namespace

void ScintillaEditorWidget::ensureVisible(int line0) { editor::scintillaEdit::ensureVisible(this, line0); }
void ScintillaEditorWidget::ensureVisibleEnforcePolicy(int line0)
{
    editor::scintillaEdit::ensureVisibleEnforcePolicy(this, line0);
}
editor::FoldingModel *ScintillaEditorWidget::getFoldingModel()
{
    if (!m_foldingModel)
    {
        defineFoldMarkersAndFlags(); // marker 定义只需一次（原 configureFoldMarkers 语义）
        m_foldingModel = std::make_unique<ScintillaFoldingModel>(this);
        m_foldingModel->rebuild();
    }
    return m_foldingModel.get();
}

void ScintillaEditorWidget::defineFoldMarkersAndFlags()
{
    const int *markers = editor::scintillaEdit::foldMarkerIds();
    const int *symbols = editor::scintillaEdit::foldMarkerSymbols();
    for (int i = 0; i < editor::scintillaEdit::foldMarkerCount(); ++i)
        editor::scintillaEdit::defineFoldMarker(this, markers[i], symbols[i]);
    editor::scintillaEdit::setFoldLineFlags(this);
}
void ScintillaEditorWidget::setAnnotationText(int line0, const QByteArray &text, int style)
{
    editor::scintillaEdit::setAnnotationText(this, line0, text);
    editor::scintillaEdit::setAnnotationStyleOffset(this, line0, style);
}
void ScintillaEditorWidget::clearAnnotationText(int line0) { editor::scintillaEdit::clearAnnotationText(this, line0); }
void ScintillaEditorWidget::clearAllAnnotations() { editor::scintillaEdit::clearAllAnnotations(this); }
void ScintillaEditorWidget::setAnnotationsVisible(bool visible)
{
    editor::scintillaEdit::setAnnotationsVisible(this, visible);
}

// ===== 让位视图承载（对位 IViewZoneChangeAccessor / changeViewZones）=====
// 把中性的 IViewZone 翻译成 SCI annotation 行：afterLineNumber(1 基) → 0 基行，
// domNode(QVariant<QByteArray/QString>) 或 heightInLines(换行填充) → ANNOTATIONSETTEXT。
namespace {
int viewZoneStyleOf(const editor::IViewZone &zone)
{
    // 承载差异：IViewZone 无 style 字段；沿用原 codelens(style 0)/zoneWidget(style 255) 的
    // 口径——domNode 带文本视为 lens（0），纯 heightInLines 填充视为 widget 让位（255）。
    return zone.domNode.userType() == QMetaType::QByteArray ? 0 : 255;
}

QByteArray viewZoneTextOf(const editor::IViewZone &zone)
{
    if (zone.domNode.userType() == QMetaType::QByteArray)
        return zone.domNode.toByteArray();
    if (zone.domNode.userType() == QMetaType::QString)
        return zone.domNode.toString().toUtf8();
    // 无 domNode 文本：以 heightInLines-1 个换行撑出让位高度（对位原 zoneWidget filler）。
    const int lines = zone.heightInLines.value_or(1);
    return QByteArray(qMax(0, lines - 1), '\n');
}
} // namespace

class ScintillaEditorWidget::ViewZoneAccessor final : public editor::IViewZoneChangeAccessor
{
public:
    explicit ViewZoneAccessor(ScintillaEditorWidget *editor) : m_editor(editor) {}

    QString addZone(const editor::IViewZone &zone) override
    {
        const QString id = QStringLiteral("zone-%1").arg(m_editor->m_nextViewZoneId++);
        const int line0 = qMax(0, zone.afterLineNumber - 1);
        ViewZoneRecord record{zone.afterLineNumber, viewZoneTextOf(zone), viewZoneStyleOf(zone)};
        m_editor->m_viewZones.insert(id, record);
        // 立即落 annotation（幂等口径：同一行重复 add 覆盖，与原 per-line 单值一致）。
        editor::scintillaEdit::setAnnotationText(m_editor, line0, record.text);
        editor::scintillaEdit::setAnnotationStyleOffset(m_editor, line0, record.style);
        if (!m_editor->m_viewZonesVisible)
        {
            editor::scintillaEdit::setAnnotationsVisible(m_editor, true);
            m_editor->m_viewZonesVisible = true;
        }
        return id;
    }

    void removeZone(const QString &id) override { m_editor->removeViewZone(id); }
    void layoutZone(const QString &id) override { m_editor->layoutViewZone(id); }

private:
    ScintillaEditorWidget *m_editor;
};

QString ScintillaEditorWidget::addViewZone(const editor::IViewZone &zone)
{
    ViewZoneAccessor accessor(this);
    const QString id = accessor.addZone(zone);
    fireViewZonesChanged();
    return id;
}

void ScintillaEditorWidget::removeViewZone(const QString &id)
{
    const auto it = m_viewZones.constFind(id);
    if (it == m_viewZones.constEnd())
        return;
    const int line0 = qMax(0, it->afterLineNumber - 1);
    m_viewZones.erase(it);
    // 同行若还有其他 zone，重建为该行剩余最后一条；否则清空该行。
    bool rebuilt = false;
    for (auto jt = m_viewZones.constBegin(); jt != m_viewZones.constEnd(); ++jt)
    {
        if (qMax(0, jt->afterLineNumber - 1) == line0)
        {
            editor::scintillaEdit::setAnnotationText(this, line0, jt->text);
            editor::scintillaEdit::setAnnotationStyleOffset(this, line0, jt->style);
            rebuilt = true;
        }
    }
    if (!rebuilt)
        editor::scintillaEdit::clearAnnotationText(this, line0);
    if (m_viewZones.isEmpty() && m_viewZonesVisible)
    {
        editor::scintillaEdit::setAnnotationsVisible(this, false);
        m_viewZonesVisible = false;
    }
    fireViewZonesChanged();
}

void ScintillaEditorWidget::layoutViewZone(const QString &id)
{
    // 对位 accessor.layoutZone：baseline 布局器把 zone 重排；本仓 annotation 无需几何重排，
    // 以「先 remove 再 add」由 contrib 表达行变更，这里仅保证该行文本与记录一致。
    const auto it = m_viewZones.constFind(id);
    if (it == m_viewZones.constEnd())
        return;
    const int line0 = qMax(0, it->afterLineNumber - 1);
    editor::scintillaEdit::setAnnotationText(this, line0, it->text);
    editor::scintillaEdit::setAnnotationStyleOffset(this, line0, it->style);
}

void ScintillaEditorWidget::fireViewZonesChanged() { Q_EMIT viewZonesChanged(); }

void ScintillaEditorWidget::changeViewZones(const std::function<void(editor::IViewZoneChangeAccessor &)> &callback)
{
    // 对位 changeViewZones(callback)：整批增删在 accessor 上完成，本仓 annotation 逐条即时落库；
    // 事件按批合并为一次（accessor 内 add/remove 不逐个发）。
    ViewZoneAccessor accessor(this);
    if (callback)
        callback(accessor);
    fireViewZonesChanged();
}

std::unique_ptr<base::IDisposable> ScintillaEditorWidget::onDidChangeViewZones(std::function<void()> listener)
{
    const QMetaObject::Connection connection = connect(this, &ScintillaEditorWidget::viewZonesChanged, this,
                                                       [callback = std::move(listener)]() { callback(); });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

void ScintillaEditorWidget::configureLexer(const QString &firstLine)
{
    // languageId 由 ILanguageService 判（contributes.languages → files.associations 覆盖 →
    // firstLine 内容嗅探 → plaintext），本 widget 不自猜后缀。
    // 语言未注册时按纯文本显示。
    m_languageId =
        m_languages ? m_languages->guessLanguageIdByFilepathOrFirstLine(m_ref.resource, firstLine) : QString();
    if (m_languageId.isEmpty())
        return;
    Scintilla::ILexer5 *lexer = createLexer(m_languageId);
    if (!lexer)
        return;
    // SCI_SETILEXER 由 Scintilla 接管 lexer 所有权。
    send(SCI_SETILEXER, 0, reinterpret_cast<sptr_t>(lexer));
    // 按语言下发语法关键字表（Python/JSON/YAML 等 lexer 自带默认关键字，keywordsFor 返回空则不下发）。
    // 槽位语义见 keywordsFor 注释；lmCPP 的 0/1/3 与 lmRust 的 0/1/2 互不冲突。
    const KeywordSet keys = keywordsFor(m_languageId);
    if (!keys.primary.isEmpty())
        send(SCI_SETKEYWORDS, 0, reinterpret_cast<sptr_t>(keys.primary.constData()));
    if (!keys.secondary.isEmpty())
        send(SCI_SETKEYWORDS, 1, reinterpret_cast<sptr_t>(keys.secondary.constData()));
    if (!keys.other.isEmpty())
        send(SCI_SETKEYWORDS, 2, reinterpret_cast<sptr_t>(keys.other.constData()));
    if (!keys.doc.isEmpty())
        send(SCI_SETKEYWORDS, 3, reinterpret_cast<sptr_t>(keys.doc.constData()));
}

void ScintillaEditorWidget::onMarginClicked(int position, int, int margin)
{
    const int line = static_cast<int>(send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(position)));
    // 断点栏（kGlyphMargin）点击只广播信号，增删断点由 BreakpointEditorContribution 订阅后处理
    // （对位 breakpointEditorContribution 的 onMouseDown）；折叠栏（margin 1）→ FoldingController 开合。
    if (margin == kGlyphMargin)
    {
        emit marginClickedAt(margin, line);
        return;
    }
    if (margin != 1)
        return;
    m_foldingController->onEditorMouseUp(line);
}

bool ScintillaEditorWidget::hasModel() const { return !m_ref.resource.isEmpty(); }

QString ScintillaEditorWidget::modelUri() const { return m_ref.resource; }

QByteArray ScintillaEditorWidget::modelValue() const
{
    // 对位 getModel().getValue()：SCI_GETTEXT 不含结尾 NUL：按 SCI_GETLENGTH 截，保留内嵌 \0。
    const sptr_t length = send(SCI_GETLENGTH);
    QByteArray buffer(static_cast<int>(length) + 1, '\0');
    send(SCI_GETTEXT, static_cast<uptr_t>(length) + 1, reinterpret_cast<sptr_t>(buffer.data()));
    buffer.resize(static_cast<int>(length));
    return buffer;
}

int ScintillaEditorWidget::currentLine() const
{
    // 对位 getPosition().lineNumber：Scintilla 0 基 → VSCode 1 基。
    const Scintilla::Position pos = send(SCI_GETCURRENTPOS);
    return static_cast<int>(send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(pos))) + 1;
}

int ScintillaEditorWidget::currentColumn() const
{
    // 对位 getStatusbarColumn（codeEditorWidget.ts:652 → CursorColumns.toStatusbarColumn）：
    // 状态栏列按制表宽度折算，而非裸字符列。取当前行的前缀（行首到光标），逐字符累加：
    // tab 补到下一个 tab 停靠位，其余按 1 列，结果即 1 基可见列。
    const Scintilla::Position pos = send(SCI_GETCURRENTPOS);
    const sptr_t line = send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(pos));
    const Scintilla::Position lineStart = send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line));
    QByteArray prefix(static_cast<int>(pos - lineStart), Qt::Uninitialized); // 可写：SCI_GETTEXTRANGE 需 char*
    if (pos > lineStart)
    {
        Sci_TextRange range{};
        range.chrg.cpMin = static_cast<Sci_Position>(lineStart);
        range.chrg.cpMax = static_cast<Sci_Position>(pos);
        range.lpstrText = prefix.data(); // 局部可写缓冲，避免 const_cast（cppcoreguidelines）
        send(SCI_GETTEXTRANGE, 0, reinterpret_cast<sptr_t>(&range));
    }
    int column = 1;
    for (char c : prefix)
    {
        if (c == '\t')
            column += m_tabSize - (column - 1) % m_tabSize;
        else
            ++column;
    }
    return column;
}

QList<int> ScintillaEditorWidget::selectedLines() const
{
    // 对位 getSelections()：本仓单光标，取当前行（多光标未实现，见契约范围声明）。
    return {currentLine()};
}

// ---- 状态栏编辑器项的可写入面（对位 VSCode editorStatus 6 项命令的真实落地）----

void ScintillaEditorWidget::setEncoding(const QString &encoding)
{
    // 能力缺失（未实现）：基准 textModel.setEncoding 设定保存编码，由 textFileService 落盘时按该编码重解/重存。
    // 本仓 Scintilla 内存固定 UTF-8（SCI_SETCODEPAGE），未接入编码转换；此处仅记录标识并刷新状态栏显示，
    // 点击不产生真实重解/重存。按铁律如实标注为未实现，不包装为"裁剪"或对位对齐。
    if (encoding.isEmpty() || encoding == m_encoding)
        return;
    m_encoding = encoding;
    notifyStatusChanged();
}

void ScintillaEditorWidget::setEol(const QString &eol)
{
    // 对位 textModel.pushEOL：SCI_SETEOLMODE 真实改变后续保存的行结束符。
    const QString normalized = eol == QLatin1String("\r\n") ? QStringLiteral("\r\n") : QStringLiteral("\n");
    if (normalized == m_eol)
        return;
    m_eol = normalized;
    const int mode = normalized == QLatin1String("\r\n") ? SC_EOL_CRLF : SC_EOL_LF;
    send(SCI_SETEOLMODE, static_cast<uptr_t>(mode));
    notifyStatusChanged();
}

void ScintillaEditorWidget::setLanguageId(const QString &languageId)
{
    // 对位 model.setLanguageId：重建 lexer。空 id 回落 plaintext。
    if (languageId.isEmpty() || languageId == m_languageId)
        return;
    m_languageId = languageId;
    if (Scintilla::ILexer5 *lexer = createLexer(m_languageId))
        send(SCI_SETILEXER, 0, reinterpret_cast<sptr_t>(lexer));
    notifyStatusChanged();
}

void ScintillaEditorWidget::setIndentation(int tabSize, bool insertSpaces)
{
    // 对位 updateOptions({tabSize, insertSpaces})：真实作用到 Scintilla 缩进设置。
    m_tabSize = tabSize > 0 ? tabSize : 4;
    m_insertSpaces = insertSpaces;
    send(SCI_SETTABWIDTH, static_cast<uptr_t>(m_tabSize));
    send(SCI_SETINDENT, static_cast<uptr_t>(m_tabSize));
    send(SCI_SETUSETABS, static_cast<uptr_t>(m_insertSpaces ? 0 : 1));
    notifyStatusChanged();
}

void ScintillaEditorWidget::revealLine(int lineNumber, editor::ScrollType scrollType)
{
    // 对位 IEditor.revealLine(lineNumber, scrollType?)（editorCommon.ts:326）：1 基 → Scintilla 0 基。
    // 越界按基准夹紧：小于 1 落首行、超过末行落末行。
    const int lineCount = static_cast<int>(send(SCI_GETLINECOUNT));
    const int clamped = qBound(1, lineNumber, qMax(1, lineCount));
    const int line = clamped - 1;
    send(SCI_GOTOLINE, static_cast<uptr_t>(line));
    // 载体差异：本仓 Scintilla 行跳转为同步置位，ScrollType 的 Smooth/Immediate 两档以是否
    // 立即 update 区分（基准由 view 层按 scrollType 选平滑动画，C++ 载体无对应动画管线）。
    if (scrollType == editor::ScrollType::Immediate && m_scintilla)
        m_scintilla->update();
    setFocus();
    updateCursorStatus();
    notifyStatusChanged();
}

void ScintillaEditorWidget::revealPosition(int lineNumber, int column)
{
    // 对位 revealPosition（VSCode Position 行列 1 基 → Scintilla 绝对位置）：
    // 行定位走 SCI_GOTOLINE，再按列偏移落到该行内字符位置。
    if (lineNumber < 1)
        return;
    const int line = lineNumber - 1;
    send(SCI_GOTOLINE, static_cast<uptr_t>(line));
    if (column > 1)
    {
        const Scintilla::Position lineStart = send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line));
        const Scintilla::Position lineEnd = send(SCI_GETLINEENDPOSITION, static_cast<uptr_t>(line));
        Scintilla::Position target = lineStart + static_cast<Scintilla::Position>(column - 1);
        if (target > lineEnd)
            target = lineEnd;
        send(SCI_GOTOPOS, static_cast<uptr_t>(target));
    }
    setFocus();
    updateCursorStatus();
    notifyStatusChanged();
}

void ScintillaEditorWidget::revealRangeInCenter(const editor::core::Range &range, editor::ScrollType scrollType)
{
    // 对位 revealRangeInCenter(range, scrollType)（editorCommon.ts:377）：区间起点行落到视口
    // 垂直中央，区间尾行再保证可见。Smooth/Immediate 只差滚动动画，Scintilla 一次落位即两档同效。
    (void)scrollType;
    if (range.startLineNumber < 1)
        return;
    const int startLine = range.startLineNumber - 1;
    const int endLine = qMax(startLine, range.endLineNumber - 1);
    const int visibleLines = static_cast<int>(send(SCI_LINESONSCREEN));
    if (visibleLines <= 0)
        return;
    int firstVisible = startLine - (visibleLines - 1) / 2;
    if (firstVisible < 0)
        firstVisible = 0;
    send(SCI_SETFIRSTVISIBLELINE, static_cast<uptr_t>(firstVisible));
    if (endLine >= firstVisible + visibleLines)
        send(SCI_SETFIRSTVISIBLELINE, static_cast<uptr_t>(endLine - visibleLines + 1));
}

void ScintillaEditorWidget::focus()
{
    // 对位 IEditor.focus()：键盘焦点移入编辑区。
    setFocus();
}

std::optional<editor::ICodeEditorViewState> ScintillaEditorWidget::saveViewState()
{
    // 对位 saveViewState()：选区 + 纵向首可见行（横向滚动本仓未承载）。
    editor::ICodeEditorViewState state;
    editor::ICursorState cursor;
    cursor.selectionStart =
        editor::core::Position{getSelection().selectionStartLineNumber(), getSelection().selectionStartColumn()};
    cursor.position = editor::core::Position{getSelection().positionLineNumber(), getSelection().positionColumn()};
    state.cursorState.append(cursor);
    state.viewState.scrollTop = static_cast<int>(send(SCI_GETFIRSTVISIBLELINE));
    return state;
}

void ScintillaEditorWidget::restoreViewState(const editor::ICodeEditorViewState &state)
{
    // 对位 restoreViewState(state)：先恢复选区，再把首可见行放回原位。
    if (!state.cursorState.isEmpty())
    {
        const editor::ICursorState &cursor = state.cursorState.first();
        setSelection(editor::core::Selection{cursor.selectionStart.lineNumber, cursor.selectionStart.column,
                                             cursor.position.lineNumber, cursor.position.column});
    }
    send(SCI_SETFIRSTVISIBLELINE, static_cast<uptr_t>(state.viewState.scrollTop));
}

void ScintillaEditorWidget::trigger(const QString &source, const QString &handlerId, const QVariant &payload)
{
    // 对位 ICodeEditor.trigger(source, handlerId, payload)（editorCommon.ts:467）：
    // handlerId 只认基准 Handler 值（editorCommon.ts:750），不再拿命令 id 冒充 handler。
    // Qt 无 DOM execCommand，基准那一步在 Scintilla 的承载就是控件自身动作（SCI_CUT/SCI_PASTE），
    // 收敛在本函数内，命令层只看契约。
    Q_UNUSED(source);
    if (handlerId == editor::Handler::Cut)
        send(SCI_CUT);
    else if (handlerId == editor::Handler::Paste)
    {
        // 对位 clipboard.ts:326 的 web 分支：payload 带 text 时按该文本粘贴；
        // 无 payload 时退回控件原生粘贴（对位 execCommand('paste')）。
        const QVariantMap map = payload.toMap();
        const QString text = map.value(QStringLiteral("text")).toString();
        if (!text.isEmpty())
        {
            const QByteArray bytes = text.toUtf8();
            send(SCI_REPLACESEL, 0, reinterpret_cast<sptr_t>(bytes.constData()));
        }
        else
            send(SCI_PASTE);
    }
    else if (handlerId == editor::Handler::Type)
    {
        // 对位 TypePayload{text}（editorCommon.ts:758）：按文本输入替换当前选区。
        const QVariantMap map = payload.toMap();
        const QByteArray bytes = map.value(QStringLiteral("text")).toString().toUtf8();
        if (!bytes.isEmpty())
            send(SCI_REPLACESEL, 0, reinterpret_cast<sptr_t>(bytes.constData()));
    }
    // 其余 Handler（composition 系列 / replacePreviousChar）无 Qt 承载，静默无操作。
}

QString ScintillaEditorWidget::getEditorType() const { return editor::EditorType::ICodeEditor; }

editor::ITextModel *ScintillaEditorWidget::getModel() const { return m_textModel.get(); }

bool ScintillaEditorWidget::hasTextFocus() const { return hasFocus(); }

editor::IViewModel *ScintillaEditorWidget::_getViewModel() { return m_viewModel.get(); }

editor::core::Selection ScintillaEditorWidget::getSelection() const
{
    // 对位 getSelection()：anchor = selectionStart，caret = position。
    // anchor 取 SCI_GETANCHOR（主选区锚点，反向选区保持 anchor > caret 的基准
    // Selection 语义；SCI_GETSELECTIONSTART 返回规范化小端会丢方向）。
    const auto anchor = lineColumnFromPosition(send(SCI_GETANCHOR));
    const auto caret = lineColumnFromPosition(send(SCI_GETCURRENTPOS));
    return editor::core::Selection(anchor.lineNumber, anchor.column, caret.lineNumber, caret.column);
}

void ScintillaEditorWidget::setSelection(const editor::core::Selection &selection, const QString &source)
{
    // 对位 setSelection(selection, source?)：两处位置都按行列换算成字节位置。
    // SCI_SETSEL(anchor, caret) 保序承载反向选区（基准 Selection selectionStart
    // 可在 position 之后；SCI_SETSELECTIONSTART/END 会规范化顺序丢方向，不用）。
    Q_UNUSED(source);
    const Scintilla::Position anchor =
        positionFromLineColumn(selection.selectionStartLineNumber(), selection.selectionStartColumn());
    const Scintilla::Position caret =
        positionFromLineColumn(selection.positionLineNumber(), selection.positionColumn());
    send(SCI_SETSEL, static_cast<uptr_t>(anchor), static_cast<sptr_t>(caret));
    // SCI_SETSEL 只置 Scintilla 内部的 needUpdateUI 标记，不 arm idler，SCN_UPDATEUI 可能
    // 迟迟不发；对位 onDidChangeCursorSelection 要求每次改选区都立即通知，故此处同步补发。
    emit selectionChanged();
    emitCursorSelectionEvent();
}

void ScintillaEditorWidget::emitCursorSelectionEvent()
{
    // 对位基准 onDidChangeCursorSelection(e)：负载为事件时刻快照，e.selection 是当前选区、
    // e.oldSelections 是上一次发出的选区快照（变化前态），e.source / reason 按本仓承载填默认值。
    editor::ICursorSelectionChangedEvent event;
    const QList<editor::core::Selection> current = getSelections();
    event.selection = current.isEmpty() ? getSelection() : current.first();
    for (int i = 1; i < current.size(); ++i)
        event.secondarySelections.append(current.at(i));
    if (!m_lastEmittedSelections.isEmpty())
    {
        QVector<editor::core::Selection> old;
        old.reserve(m_lastEmittedSelections.size());
        for (const editor::core::Selection &sel : m_lastEmittedSelections)
            old.append(sel);
        event.oldSelections = std::move(old);
    }
    event.modelVersionId = m_textModel ? m_textModel->getVersionId() : 0;
    event.source = QStringLiteral("api");
    // 更新快照基准：本次发出的选区成为下一次的 old（载体差异：基准由模型记账，本仓以发射点快照承载）。
    m_lastEmittedSelections.clear();
    for (const editor::core::Selection &sel : current)
        m_lastEmittedSelections.append(sel);
    if (m_lastEmittedSelections.isEmpty())
        m_lastEmittedSelections.append(event.selection);
    Q_EMIT cursorSelectionEvent(event);
}

editor::core::Position ScintillaEditorWidget::lineColumnFromPosition(int position) const
{
    const int clamped = qBound(0, position, static_cast<int>(send(SCI_GETLENGTH)));
    const sptr_t line = send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(clamped));
    const sptr_t lineStart = send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line));
    // 列按字符计（基准列号单位），UTF-8 多字节字符占一列。
    const sptr_t column = clamped > lineStart
                              ? send(SCI_COUNTCHARACTERS, static_cast<uptr_t>(lineStart), static_cast<sptr_t>(clamped))
                              : 0;
    return editor::core::Position{static_cast<int>(line) + 1, static_cast<int>(column) + 1};
}

int ScintillaEditorWidget::positionFromLineColumn(int lineNumber, int column) const
{
    const int lineCount = static_cast<int>(send(SCI_GETLINECOUNT));
    const int line = qBound(1, lineNumber, qMax(1, lineCount)) - 1;
    const sptr_t lineStart = send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line));
    const sptr_t lineEnd = send(SCI_GETLINEENDPOSITION, static_cast<uptr_t>(line));
    const int chars = qMax(0, column - 1);
    const sptr_t position =
        chars > 0 ? send(SCI_POSITIONRELATIVE, static_cast<uptr_t>(lineStart), static_cast<sptr_t>(chars)) : lineStart;
    return static_cast<int>(qBound<Scintilla::Position>(lineStart, position, lineEnd));
}

std::unique_ptr<base::IDisposable> ScintillaEditorWidget::onDidChangeCursorPosition(
    std::function<void(const editor::ICursorPositionChangedEvent &)> listener)
{
    // 订阅句柄：析构即断开连接（对位基准 Event 的 dispose，用 base::toDisposable 承载）。
    // 负载是 emit 时刻构造的快照，这里只转发，不在回调里回读 getter（对位 IL42CQ ⑦第7条）。
    const QMetaObject::Connection connection = connect(
        this, &ScintillaEditorWidget::cursorPositionEvent, this,
        [callback = std::move(listener)](const editor::ICursorPositionChangedEvent &event) { callback(event); });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

QString ScintillaEditorWidget::getValue() const
{
    // 对位 ICodeEditor.getValue()：整篇内容（modelValue 已保留内嵌 \0）。
    return QString::fromUtf8(modelValue());
}

void ScintillaEditorWidget::setValue(const QString &value)
{
    // 对位 setValue(value)（editorBrowser.ts:951）：整篇替换。基准走 model.setValue
    // （textModel.ts:484 → _setValueFromTextBuffer），撤销栈随整篇替换重置，故替换后清空撤销栈。
    applyModelText(value.toUtf8());
    send(SCI_EMPTYUNDOBUFFER);
}

std::unique_ptr<base::IDisposable>
ScintillaEditorWidget::onDidChangeModelContent(std::function<void(const editor::IModelContentChangedEvent &)> listener)
{
    const QMetaObject::Connection connection =
        connect(this, &ScintillaEditorWidget::modelContentEvent, this,
                [callback = std::move(listener)](const editor::IModelContentChangedEvent &event) { callback(event); });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

editor::core::Position ScintillaEditorWidget::getPosition() const
{
    return editor::core::Position{currentLine(), currentColumn()};
}

void ScintillaEditorWidget::setPosition(const editor::core::Position &position, const QString &source)
{
    // 对位 setPosition(position, source?)：光标移到指定行列并滚动可见（decision: 基准置位后 reveal 由
    // 调用方决定，本仓无「只置位不滚动」的承载手段，按 revealPosition 语义落地）。
    Q_UNUSED(source);
    revealPosition(position.lineNumber, position.column);
}

QList<editor::core::Selection> ScintillaEditorWidget::getSelections() const
{
    // 对位 getSelections()：主选区在前，其余按 Scintilla 多选集合顺序。
    const int count = static_cast<int>(send(SCI_GETSELECTIONS));
    if (count <= 1)
        return {getSelection()};

    QList<editor::core::Selection> selections;
    selections.reserve(count);
    for (int i = 0; i < count; ++i)
    {
        const auto start = lineColumnFromPosition(
            static_cast<Scintilla::Position>(send(SCI_GETSELECTIONNSTART, static_cast<uptr_t>(i))));
        const auto end = lineColumnFromPosition(
            static_cast<Scintilla::Position>(send(SCI_GETSELECTIONNEND, static_cast<uptr_t>(i))));
        selections.append(editor::core::Selection(start.lineNumber, start.column, end.lineNumber, end.column));
    }
    return selections;
}

void ScintillaEditorWidget::setSelections(const QList<editor::core::Selection> &selections, const QString &source)
{
    Q_UNUSED(source);
    if (selections.isEmpty())
        return;

    // 基准语义：列表首项为主选区，其余为附加选区。本仓附加选区由 CursorController 经
    // SCI_ADDSELECTION 组配（多光标命令面），契约面保证主选区正确、附加选区不残留。
    for (int i = static_cast<int>(send(SCI_GETSELECTIONS)) - 1; i >= 1; --i)
        send(SCI_DROPSELECTIONN, static_cast<uptr_t>(i));
    setSelection(selections.first());
}

std::unique_ptr<base::IDisposable> ScintillaEditorWidget::onDidChangeCursorSelection(
    std::function<void(const editor::ICursorSelectionChangedEvent &)> listener)
{
    // 事件源为 cursorSelectionEvent（见头注：SCI_SETSEL 不 arm idler，故置位与 updateUi 两路都发，
    // 两路各自构造快照后 emit，负载含 oldSelections）。
    const QMetaObject::Connection connection = connect(
        this, &ScintillaEditorWidget::cursorSelectionEvent, this,
        [callback = std::move(listener)](const editor::ICursorSelectionChangedEvent &event) { callback(event); });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

int ScintillaEditorWidget::getScrollWidth() const
{
    // 对位 editorBrowser.ts:961 getScrollWidth：内容宽度（像素）。SCI_GETSCROLLWIDTH 即该值
    // （未显式设置时 Scintilla 用默认滚动宽度，与基准由内容/视口推导的语义同向）。
    return static_cast<int>(send(SCI_GETSCROLLWIDTH));
}

int ScintillaEditorWidget::getScrollLeft() const
{
    // 对位 editorBrowser.ts:965 getScrollLeft：水平滚动像素量，Scintilla 的 X offset 即该值。
    return static_cast<int>(send(SCI_GETXOFFSET));
}

int ScintillaEditorWidget::getScrollHeight() const
{
    // 对位 editorBrowser.ts:975 getScrollHeight：内容高度（像素）= 行数 × 行高。
    // Scintilla 不直接暴露该像素值，按行高推导（与 getScrollTop 同一折算口径）。
    const int lineCount = static_cast<int>(send(SCI_GETLINECOUNT));
    return qMax(0, lineCount) * static_cast<int>(send(SCI_TEXTHEIGHT, 0));
}

int ScintillaEditorWidget::getScrollTop() const
{
    // 对位 editorBrowser.ts:979 getScrollTop：垂直滚动像素量（不是行号）。
    // Scintilla 的垂直滚动以行为单位（首可见行 = SCI_GETFIRSTVISIBLELINE，无亚行像素滚动），
    // 故像素量与行严格成比例：scrollTop = 首可见行 × 行高。行高按默认样式（行 0）取。
    const int firstVisibleLine = static_cast<int>(send(SCI_GETFIRSTVISIBLELINE));
    return qMax(0, firstVisibleLine) * static_cast<int>(send(SCI_TEXTHEIGHT, 0));
}

QList<editor::core::Range> ScintillaEditorWidget::getVisibleRanges() const
{
    // 对位 getVisibleRanges()：首可见行到屏内末行的一整段模型区间。
    const int lineCount = static_cast<int>(send(SCI_GETLINECOUNT));
    if (lineCount <= 0)
        return {};
    // 首可见行直接取内核行号（getScrollTop 现在是像素量，不能当行用）。
    const int firstVisible = static_cast<int>(send(SCI_GETFIRSTVISIBLELINE));
    const int linesOnScreen = qMax(1, static_cast<int>(send(SCI_LINESONSCREEN)));
    const int startLine = qBound(0, firstVisible, lineCount - 1);
    const int endLine = qBound(startLine, firstVisible + linesOnScreen - 1, lineCount - 1);
    const int endColumn = m_textModel ? m_textModel->getLineMaxColumn(endLine + 1) : 1;
    return {editor::core::Range(startLine + 1, 1, endLine + 1, qMax(1, endColumn))};
}

std::unique_ptr<base::IDisposable>
ScintillaEditorWidget::onDidScrollChange(std::function<void(const editor::IScrollEvent &)> listener)
{
    const QMetaObject::Connection connection =
        connect(this, &ScintillaEditorWidget::scrollEvent, this,
                [callback = std::move(listener)](const editor::IScrollEvent &event) { callback(event); });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

bool ScintillaEditorWidget::executeEdits(const QString &source, const QList<editor::core::ISingleEditOperation> &edits,
                                         const std::optional<QList<editor::core::Selection>> &endCursorState)
{
    Q_UNUSED(source);
    if (edits.isEmpty())
        return false;

    // 对位 executeEdits(source, edits)：批次内各区间替换按顺序落地，整批为单个撤销单元。
    pushUndoStop();
    for (const editor::core::ISingleEditOperation &edit : edits)
    {
        const Scintilla::Position start = positionFromLineColumn(edit.range.startLineNumber, edit.range.startColumn);
        const Scintilla::Position end = positionFromLineColumn(edit.range.endLineNumber, edit.range.endColumn);
        const QByteArray text = edit.text.has_value() ? edit.text->toUtf8() : QByteArray();
        send(SCI_SETTARGETSTART, static_cast<uptr_t>(start));
        send(SCI_SETTARGETEND, static_cast<uptr_t>(end));
        send(SCI_REPLACETARGET, static_cast<uptr_t>(text.size()), reinterpret_cast<sptr_t>(text.constData()));
    }
    popUndoStop();
    // 第三参对位基准 Selection[] 分支：整批结束后把多光标终态一次设定到位（一个撤销单元内）。
    if (endCursorState.has_value() && !endCursorState->isEmpty())
        setSelections(*endCursorState);
    return true;
}

bool ScintillaEditorWidget::pushUndoStop()
{
    // 对位 pushUndoStop()（基准 model.pushStackElement）：开一个撤销动作单元。
    send(SCI_BEGINUNDOACTION);
    return true;
}

bool ScintillaEditorWidget::popUndoStop()
{
    // 对位 popUndoStop()（基准 model.popStackElement）：闭合撤销动作单元。
    send(SCI_ENDUNDOACTION);
    return true;
}

// ---- 装饰承载（对位 ICodeEditor 装饰面）----

void ScintillaEditorWidget::applyDecorationHighlight(const QString & /*id*/, const editor::core::Range &range, bool add)
{
    // 载体差异：统一用独立 indicator 槽位承载可见高亮（对位基准由贡献侧各自下推多槽位）。
    const Scintilla::Position start = positionFromLineColumn(range.startLineNumber, range.startColumn);
    const Scintilla::Position end = positionFromLineColumn(range.endLineNumber, range.endColumn);
    send(SCI_SETINDICATORCURRENT, static_cast<uptr_t>(kDecorationIndicator));
    if (add)
        send(SCI_INDICATORFILLRANGE, static_cast<uptr_t>(start), static_cast<uptr_t>(end - start));
    else
        send(SCI_INDICATORCLEARRANGE, static_cast<uptr_t>(start), static_cast<uptr_t>(end - start));
}

QString ScintillaEditorWidget::wholeLineColorToken(const QString &className)
{
    // 映射表 1:1 取自基准 CSS 变量：workbench/contrib/debug/browser/media/callStackEditorContribution.css
    //   .debug-top-stack-frame-line      → var(--vscode-editor-stackFrameHighlightBackground)
    //   .debug-focused-stack-frame-line  → var(--vscode-editor-focusedStackFrameHighlightBackground)
    if (className == QLatin1String("debug-top-stack-frame-line"))
        return QStringLiteral("editor.stackFrameHighlightBackground");
    if (className == QLatin1String("debug-focused-stack-frame-line"))
        return QStringLiteral("editor.focusedStackFrameHighlightBackground");
    return {};
}

void ScintillaEditorWidget::applyWholeLineDecoration(const editor::IModelDecorationOptions &options,
                                                     const editor::core::Range &range, bool add)
{
    if (!options.isWholeLine || options.className.isEmpty())
        return;
    const QString token = wholeLineColorToken(options.className);
    if (token.isEmpty())
        return; // 未登记的类名：本仓无 CSS 层，不画（载体差异见头注）

    auto it = m_wholeLineMarkers.find(options.className);
    int marker = 0;
    if (it != m_wholeLineMarkers.end())
        marker = it.value();
    else if (add)
    {
        marker = m_nextGlyphMarginMarker++;
        m_wholeLineMarkers.insert(options.className, marker);
        send(SCI_MARKERDEFINE, static_cast<uptr_t>(marker), SC_MARK_BACKGROUND);
        const QColor color = m_theme ? m_theme->color(token) : QColor();
        if (color.isValid())
            send(SCI_MARKERSETBACK, static_cast<uptr_t>(marker), colorToScintilla(color));
    }
    else
        return;

    const int firstLine = qMax(0, range.startLineNumber - 1);
    const int lastLine = qMax(firstLine, range.endLineNumber - 1);
    const int lines = static_cast<int>(send(SCI_GETLINECOUNT));
    for (int line = firstLine; line <= lastLine && line < lines; ++line)
    {
        if (add)
            send(SCI_MARKERADD, static_cast<uptr_t>(line), static_cast<sptr_t>(marker));
        else
            send(SCI_MARKERDELETE, static_cast<uptr_t>(line), static_cast<sptr_t>(marker));
    }
}

void ScintillaEditorWidget::applyGlyphMarginDecoration(const editor::IModelDecorationOptions &options,
                                                       const editor::core::Range &range, bool add)
{
    // 对位 viewParts/glyphMargin：装饰的 glyphMarginClassName 决定 glyph margin 图元，
    // 整行装饰在范围内每一行都画（基准按 lanes 渲染，本仓单 lane）。
    // 载体差异：基准类名指向 CSS 图标（codicon 字体），本仓无图标字体，按类名映射到内核 marker 图元。
    if (options.glyphMarginClassName.isEmpty())
        return;
    auto it = m_glyphMarginMarkers.find(options.glyphMarginClassName);
    int marker = 0;
    if (it != m_glyphMarginMarkers.end())
        marker = it.value();
    else if (add)
    {
        // 两个预留图元：断点圆点 / 暂停行箭头；其余类名各分配一个新编号，画圆点。
        const QString className = options.glyphMarginClassName;
        if (className.contains(QLatin1String("debug-breakpoint")))
            marker = kBreakpointMarker;
        else if (className.contains(QLatin1String("debug-stackframe")))
            marker = kDebugLineMarker;
        else
            marker = m_nextGlyphMarginMarker++;
        m_glyphMarginMarkers.insert(className, marker);
        if (marker >= kFirstDecorationMarker)
        {
            send(SCI_MARKERDEFINE, static_cast<uptr_t>(marker), SC_MARK_CIRCLE);
            // 通用图元取 info 色；主题未登记该 token 时用兜底色（getColor 返回 optional）。
            const QColor info = m_theme ? m_theme->color(QStringLiteral("editorInfo.foreground")) : QColor();
            send(SCI_MARKERSETFORE, static_cast<uptr_t>(marker),
                 colorToScintilla(info.isValid() ? info : QColor(0x75, 0xBE, 0xFF)));
        }
    }
    else
        return; // 未登记过的类名没有图元可撤

    const int firstLine = qMax(0, range.startLineNumber - 1);
    const int lastLine = qMax(firstLine, range.endLineNumber - 1);
    const int lines = static_cast<int>(send(SCI_GETLINECOUNT));
    for (int line = firstLine; line <= lastLine && line < lines; ++line)
    {
        if (add)
            send(SCI_MARKERADD, static_cast<uptr_t>(line), static_cast<sptr_t>(marker));
        else
            send(SCI_MARKERDELETE, static_cast<uptr_t>(line), static_cast<sptr_t>(marker));
    }
}

std::unique_ptr<base::IDisposable> ScintillaEditorWidget::onDidChangeModelDecorations(
    std::function<void(const editor::IModelDecorationsChangedEvent &)> listener)
{
    const QMetaObject::Connection connection = connect(
        this, &ScintillaEditorWidget::decorationsEvent, this,
        [callback = std::move(listener)](const editor::IModelDecorationsChangedEvent &event) { callback(event); });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

QList<editor::IModelDecoration> ScintillaEditorWidget::getLineDecorations(int lineNumber) const
{
    QList<editor::IModelDecoration> result;
    for (auto it = m_decorations.constBegin(); it != m_decorations.constEnd(); ++it)
    {
        const HeldDecoration &held = it.value();
        if (lineNumber < held.range.startLineNumber || lineNumber > held.range.endLineNumber)
            continue;
        editor::IModelDecoration decoration;
        decoration.id = it.key();
        decoration.ownerId = held.ownerId;
        decoration.range = held.range;
        decoration.options = &held.options;
        result.append(decoration);
    }
    return result;
}

QList<editor::IModelDecoration> ScintillaEditorWidget::getDecorationsInRange(const editor::core::Range &range) const
{
    QList<editor::IModelDecoration> result;
    for (auto it = m_decorations.constBegin(); it != m_decorations.constEnd(); ++it)
    {
        const HeldDecoration &held = it.value();
        // 相交判定：两区间在行/列上重叠即命中（对位 getDecorationsInRange 过滤区间装饰）。
        const bool disjoint =
            held.range.endLineNumber < range.startLineNumber || held.range.startLineNumber > range.endLineNumber ||
            (held.range.endLineNumber == range.startLineNumber && held.range.endColumn < range.startColumn) ||
            (held.range.startLineNumber == range.endLineNumber && held.range.startColumn > range.endColumn);
        if (disjoint)
            continue;
        editor::IModelDecoration decoration;
        decoration.id = it.key();
        decoration.ownerId = held.ownerId;
        decoration.range = held.range;
        decoration.options = &held.options;
        result.append(decoration);
    }
    return result;
}

QList<editor::IModelDecoration> ScintillaEditorWidget::getAllDecorationsForModel() const
{
    // ITextModel 装饰查询的只读全量快照（IL43YG）：按 id→装饰表逐项投影，不改表、不重绘。
    QList<editor::IModelDecoration> result;
    result.reserve(m_decorations.size());
    for (auto it = m_decorations.constBegin(); it != m_decorations.constEnd(); ++it)
    {
        const HeldDecoration &held = it.value();
        editor::IModelDecoration decoration;
        decoration.id = it.key();
        decoration.ownerId = held.ownerId;
        decoration.range = held.range;
        decoration.options = &held.options;
        result.append(decoration);
    }
    return result;
}

namespace {

// 对位 textModel.ts:2662-2665 ModelDecorationsChangedEvent.checkAffectedAndFire 的四类判据：
//   affectsMinimap     ||= !!options.minimap?.position
//   affectsOverviewRuler ||= !!options.overviewRuler?.color
//   affectsGlyphMargin ||= !!options.glyphMarginClassName
//   affectsLineNumber  ||= !!options.lineNumberClassName
// 注意：只认 className 系列字段，不认 glyphMargin 选项对象本身（基准口径）。
void accumulateDecorationEffect(editor::IModelDecorationsChangedEvent &affected,
                                const editor::IModelDecorationOptions &options)
{
    // 基准 `!!options.minimap?.position`：present 且 position 非 0。MinimapPosition 只有
    // Inline=1 / Gutter=2（model.ts:78-83），故 present 即真。
    affected.affectsMinimap = affected.affectsMinimap || options.minimap.has_value();
    affected.affectsOverviewRuler =
        affected.affectsOverviewRuler || (options.overviewRuler.has_value() && !options.overviewRuler->color.isEmpty());
    affected.affectsGlyphMargin = affected.affectsGlyphMargin || !options.glyphMarginClassName.isEmpty();
    affected.affectsLineNumber = affected.affectsLineNumber || !options.lineNumberClassName.isEmpty();
}

} // namespace

QStringList ScintillaEditorWidget::applyDelta(const QStringList &oldDecorations,
                                              const QList<editor::IModelDeltaDecoration> &newDecorations,
                                              bool emitSignal)
{
    // 对位 deltaDecorations(oldIds, newDeltas)：先回收旧 id，再按 newDeltas 建装饰，返回新 id 列表。
    bool changed = false;
    editor::IModelDecorationsChangedEvent affected = m_decorationEventAccum;
    for (const QString &id : oldDecorations)
    {
        auto it = m_decorations.find(id);
        if (it == m_decorations.end())
            continue;
        applyDecorationHighlight(id, it.value().range, false);
        applyGlyphMarginDecoration(it.value().options, it.value().range, false);
        applyWholeLineDecoration(it.value().options, it.value().range, false);
        accumulateDecorationEffect(affected, it.value().options);
        m_decorations.erase(it);
        changed = true;
    }
    QStringList ids;
    ids.reserve(newDecorations.size());
    for (const editor::IModelDeltaDecoration &delta : newDecorations)
    {
        const QString id = QStringLiteral("deco-%1").arg(m_nextDecorationId++);
        HeldDecoration held;
        held.range = delta.range;
        held.options = delta.options;
        held.ownerId = QStringLiteral("editor");
        affected.affectsMinimap = affected.affectsMinimap || held.options.minimap.has_value();
        affected.affectsOverviewRuler = affected.affectsOverviewRuler || (held.options.overviewRuler.has_value() &&
                                                                          !held.options.overviewRuler->color.isEmpty());
        affected.affectsGlyphMargin = affected.affectsGlyphMargin || !held.options.glyphMarginClassName.isEmpty();
        affected.affectsLineNumber = affected.affectsLineNumber || !held.options.lineNumberClassName.isEmpty();
        m_decorations.insert(id, held);
        applyDecorationHighlight(id, held.range, true);
        applyGlyphMarginDecoration(held.options, held.range, true);
        applyWholeLineDecoration(held.options, held.range, true);
        ids.append(id);
        changed = true;
    }
    // 累积器落库（对位 textModel.ts 的 _decorationEventAccum 成员）：本批影响面并进成员，
    // 未发事件时继续累积到下一批（changeDecorations 批次末尾统一 doFire）。
    m_decorationEventAccum = affected;
    // 幂等：无实际增删（如重复删除不存在的 id）不发事件。
    if (emitSignal && changed)
    {
        Q_EMIT decorationsChanged();
        // 负载口径：本次增删影响的四类面，随事件一次带出（不在订阅回调里回读表）。
        Q_EMIT decorationsEvent(affected);
        // 对位 textModel.ts:2694-2697 doFire 的复位口径：只复位 minimap/overviewRuler/glyphMargin
        // 三项，affectsLineNumber 基准不复位（一旦置真，后续事件持续报真）——照抄以保持 1:1。
        // 本函数按局部 affected 计算负载（不直接改累加器），须把本次 affectsLineNumber 终值
        // 写回累加器，基准 doFire 的"一旦置真后续持续报真"口径方能成立。
        m_decorationEventAccum.affectsLineNumber = affected.affectsLineNumber;
        m_decorationEventAccum.affectsMinimap = false;
        m_decorationEventAccum.affectsOverviewRuler = false;
        m_decorationEventAccum.affectsGlyphMargin = false;
    }
    return ids;
}

QStringList ScintillaEditorWidget::deltaDecorations(const QStringList &oldDecorations,
                                                    const QList<editor::IModelDeltaDecoration> &newDecorations)
{
    return applyDelta(oldDecorations, newDecorations, true);
}

namespace {
// 对位 codeEditorWidget.ts:2431 class EditorDecorationsCollection implements IEditorDecorationsCollection。
// 只持自己那批 id；set/append 期间置 _isChangingDecorations，自身引起的变更不回调订阅者（基准 :2495-2518）。
class EditorDecorationsCollection final : public editor::IEditorDecorationsCollection
{
public:
    EditorDecorationsCollection(ScintillaEditorWidget *editor, const QList<editor::IModelDeltaDecoration> &decorations)
        : m_editor(editor)
    {
        if (!decorations.isEmpty())
            set(decorations);
    }

    std::unique_ptr<base::IDisposable>
    onDidChange(std::function<void(const editor::IModelDecorationsChangedEvent &)> listener) override
    {
        return m_editor->onDidChangeModelDecorations(
            [this, callback = std::move(listener)](const editor::IModelDecorationsChangedEvent &event) {
                if (m_isChangingDecorations)
                    return;
                callback(event);
            });
    }

    int length() const override { return m_decorationIds.size(); }

    std::optional<editor::core::Range> getRange(int index) const override
    {
        if (!m_editor->hasModel() || index < 0 || index >= m_decorationIds.size())
            return std::nullopt;
        for (const editor::IModelDecoration &decoration : m_editor->getAllDecorationsForModel())
            if (decoration.id == m_decorationIds.at(index))
                return decoration.range;
        return std::nullopt;
    }

    QList<editor::core::Range> getRanges() const override
    {
        QList<editor::core::Range> result;
        if (!m_editor->hasModel())
            return result;
        const QList<editor::IModelDecoration> all = m_editor->getAllDecorationsForModel();
        for (const QString &id : m_decorationIds)
            for (const editor::IModelDecoration &decoration : all)
                if (decoration.id == id)
                {
                    result.append(decoration.range);
                    break;
                }
        return result;
    }

    bool has(const editor::IModelDecoration &decoration) const override
    {
        return m_decorationIds.contains(decoration.id);
    }

    void clear() override
    {
        if (m_decorationIds.isEmpty())
            return;
        set({});
    }

    QStringList set(const QList<editor::IModelDeltaDecoration> &newDecorations) override
    {
        m_isChangingDecorations = true;
        const QStringList previous = m_decorationIds;
        m_editor->changeDecorations(
            [this, &newDecorations, &previous](editor::IModelDecorationsChangeAccessor &accessor) {
                m_decorationIds = accessor.deltaDecorations(previous, newDecorations);
            });
        m_isChangingDecorations = false;
        return m_decorationIds;
    }

    QStringList append(const QList<editor::IModelDeltaDecoration> &newDecorations) override
    {
        m_isChangingDecorations = true;
        QStringList added;
        m_editor->changeDecorations([this, &newDecorations, &added](editor::IModelDecorationsChangeAccessor &accessor) {
            added = accessor.deltaDecorations({}, newDecorations);
            m_decorationIds.append(added);
        });
        m_isChangingDecorations = false;
        return added;
    }

private:
    ScintillaEditorWidget *m_editor;
    QStringList m_decorationIds;
    bool m_isChangingDecorations = false;
};
} // namespace

std::unique_ptr<editor::IEditorDecorationsCollection>
ScintillaEditorWidget::createDecorationsCollection(const QList<editor::IModelDeltaDecoration> &decorations)
{
    // 对位 codeEditorWidget.ts:1330：new EditorDecorationsCollection(this, decorations)。
    return std::make_unique<EditorDecorationsCollection>(this, decorations);
}

void ScintillaEditorWidget::changeDecorations(
    const std::function<void(editor::IModelDecorationsChangeAccessor &)> &callback)
{
    // 对位 changeDecorations(callback)：经 accessor 批量增删，整批完成后发一次 onDidChangeModelDecorations。
    // 本仓 accessor 复用 model 层 IModelDecorationsChangeAccessor 类型，各操作转回本类表且不各自发事件。
    struct LocalAccessor final : editor::IModelDecorationsChangeAccessor
    {
        explicit LocalAccessor(ScintillaEditorWidget *owner) : m_owner(owner) {}
        QString addDecoration(const editor::IModelDeltaDecoration &decoration) override
        {
            return m_owner->applyDelta({}, {decoration}, false).value(0);
        }
        void removeDecoration(const QString &id) override { m_owner->applyDelta({id}, {}, false); }
        void changeDecoration(const QString &id, const editor::IModelDeltaDecoration &decoration) override
        {
            m_owner->applyDelta({id}, {decoration}, false);
        }
        QStringList deltaDecorations(const QStringList &remove,
                                     const QList<editor::IModelDeltaDecoration> &add) override
        {
            return m_owner->applyDelta(remove, add, false);
        }

    private:
        ScintillaEditorWidget *m_owner;
    } accessor(this);
    // 对位 changeDecorations 的 beginDeferredEmit/endDeferredEmit：累加器沿用当前态（不预清），
    // 批次结束按 doFire 口径发一次并复位三项（affectsLineNumber 不复位，见 applyDelta 注记）。
    if (callback)
        callback(accessor);
    Q_EMIT decorationsChanged();
    Q_EMIT decorationsEvent(m_decorationEventAccum);
    m_decorationEventAccum.affectsMinimap = false;
    m_decorationEventAccum.affectsOverviewRuler = false;
    m_decorationEventAccum.affectsGlyphMargin = false;
}

// ---- 选项面（对位 ICodeEditor 委托 IEditorConfiguration.options；载体差异见头注）----

std::unique_ptr<base::IDisposable> ScintillaEditorWidget::onDidChangeConfiguration(
    std::function<void(const editor::config::ConfigurationChangedEvent &)> listener)
{
    const QMetaObject::Connection connection = connect(
        this, &ScintillaEditorWidget::configurationEvent, this,
        [callback = std::move(listener)](const editor::config::ConfigurationChangedEvent &event) { callback(event); });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

void ScintillaEditorWidget::syncEditorReadonlyKey()
{
    // 对位 codeEditorWidget.ts:2266 `this._editorReadonly.set(options.get(EditorOption.readOnly))`：
    // 键值取 computed options 的 readOnly（不取 ITextModel::isReadonly，基准两者是不同概念）。
    // 本仓键表只有工作台全局 IContextKeyService（per-editor scoped service 未承载），故写全局层。
    const std::any readOnly = getOption(editor::config::EditorOption::readOnly);
    const bool isReadonly = readOnly.has_value() && std::any_cast<bool>(readOnly);
    // 键本身只存 readOnly；取反（writable）在消费侧做，与基准 editorContextKeys.ts:48 一致。
    nextpilot::plotscope::editor::editorReadonlyKey().setValue(nextpilot::plotscope::commands::contextKeyService(),
                                                               isReadonly);
}

const editor::config::IComputedEditorOptions &ScintillaEditorWidget::getOptions() const { return m_computedOptions; }

std::any ScintillaEditorWidget::getOption(editor::config::EditorOption id) const
{
    // std::any 作为 get 的键：与 IComputedEditorOptions::get 的约定一致（EditorOption 枚举装箱）。
    return m_computedOptions.get(id);
}

editor::config::IEditorOptions ScintillaEditorWidget::getRawOptions() const
{
    // 对位 getRawOptions()：返回未校验、未补默认值的原始选项（仅本单经 updateOptions 合入的项）。
    return m_rawOptions;
}

void ScintillaEditorWidget::updateOptions(const editor::config::IEditorOptions &newOptions)
{
    // 对位 updateOptions(newOptions)：把传入项合入 raw 快照、刷新 computed 生效值，
    // 并把真实可落地的项作用到 Scintilla，最后发一次 onDidChangeConfiguration。
    // 变化标志按 EditorOption 逐项记（对位 ConfigurationChangedEvent._values）。
    std::vector<bool> changed(static_cast<std::size_t>(editor::config::EditorOption::multiCursorModifierFromString) + 1,
                              false);
    if (newOptions.readOnly.has_value())
    {
        m_rawOptions.readOnly = newOptions.readOnly;
        m_computedOptions.set(editor::config::EditorOption::readOnly, *newOptions.readOnly);
        changed[static_cast<std::size_t>(editor::config::EditorOption::readOnly)] = true;
        send(SCI_SETREADONLY, *newOptions.readOnly ? 1 : 0);
        // 对位 codeEditorWidget.ts:2266：readOnly 变更后刷新 editorReadonly 上下文键。
        syncEditorReadonlyKey();
    }
    if (newOptions.ariaLabel.has_value())
    {
        m_rawOptions.ariaLabel = newOptions.ariaLabel;
        m_computedOptions.set(editor::config::EditorOption::ariaLabel, *newOptions.ariaLabel);
        changed[static_cast<std::size_t>(editor::config::EditorOption::ariaLabel)] = true;
        setAccessibleName(*newOptions.ariaLabel);
    }
    if (newOptions.lineNumbers.has_value())
    {
        m_rawOptions.lineNumbers = newOptions.lineNumbers;
        m_computedOptions.set(editor::config::EditorOption::lineNumbers, *newOptions.lineNumbers);
        changed[static_cast<std::size_t>(editor::config::EditorOption::lineNumbers)] = true;
    }
    if (newOptions.glyphMargin.has_value())
    {
        m_rawOptions.glyphMargin = newOptions.glyphMargin;
        m_computedOptions.set(editor::config::EditorOption::glyphMargin, *newOptions.glyphMargin);
        changed[static_cast<std::size_t>(editor::config::EditorOption::glyphMargin)] = true;
    }
    Q_EMIT configurationChanged();
    // 负载口径：本次真正改动的 EditorOption 逐项置位（对位 fire(new ConfigurationChangedEvent(values))）。
    Q_EMIT configurationEvent(editor::config::ConfigurationChangedEvent(std::move(changed)));
}

// ---- 滚动/布局面（对位 ICodeEditor onDidLayoutChange/setScrollPosition/getLayoutInfo）----

std::unique_ptr<base::IDisposable>
ScintillaEditorWidget::onDidLayoutChange(std::function<void(const editor::config::EditorLayoutInfo &)> listener)
{
    const QMetaObject::Connection connection =
        connect(this, &ScintillaEditorWidget::layoutEvent, this,
                [callback = std::move(listener)](const editor::config::EditorLayoutInfo &event) { callback(event); });
    return base::toDisposable([connection]() { QObject::disconnect(connection); });
}

void ScintillaEditorWidget::setScrollPosition(const editor::INewScrollPosition &position, editor::ScrollType scrollType)
{
    // 对位 setScrollPosition(position, scrollType)（editorBrowser.ts:992）：按字段委派给
    // setScrollLeft / setScrollTop（基准同样逐字段调用）。
    if (position.scrollLeft.has_value())
        setScrollLeft(*position.scrollLeft, scrollType);
    if (position.scrollTop.has_value())
        setScrollTop(*position.scrollTop, scrollType);
}

void ScintillaEditorWidget::setScrollLeft(int newScrollLeft, editor::ScrollType scrollType)
{
    // 对位 editorBrowser.ts:984 setScrollLeft：像素 → SCI_SETXOFFSET（水平本即像素滚动）。
    send(SCI_SETXOFFSET, static_cast<uptr_t>(qMax(0, newScrollLeft)));
    if (scrollType == editor::ScrollType::Immediate && m_scintilla)
        m_scintilla->update();
}

void ScintillaEditorWidget::setScrollTop(int newScrollTop, editor::ScrollType scrollType)
{
    // 对位 editorBrowser.ts:988 setScrollTop：像素 → 首可见行。
    // Scintilla 垂直滚动只到行边界，故像素必须取整到行（与 getScrollTop 的 ×行高 互为逆映射）；
    // 这正是 Scintilla 内核的能力边界，不引入自造滚动实现。
    const int lineCount = static_cast<int>(send(SCI_GETLINECOUNT));
    const int lineHeight = static_cast<int>(send(SCI_TEXTHEIGHT, 0));
    const int pixelTop = qMax(0, newScrollTop);
    const int target = lineHeight > 0 ? qBound(0, pixelTop / lineHeight, qMax(0, lineCount - 1))
                                      : qBound(0, pixelTop, qMax(0, lineCount - 1));
    send(SCI_SETFIRSTVISIBLELINE, static_cast<uptr_t>(target));
    if (scrollType == editor::ScrollType::Immediate && m_scintilla)
        m_scintilla->update();
}

editor::config::EditorLayoutInfo ScintillaEditorWidget::getLayoutInfo() const
{
    // 对位 getLayoutInfo()（editorBrowser.ts:1102），与 onDidLayoutChange 同源取值。
    // 载体差异逐字段登记（EditorLayoutInfo 共 19 字段）：
    //   width/height/viewportColumn —— 从控件尺寸与 SCI_LINESONSCREEN/SCI_TEXTHEIGHT 折算（已落地）；
    //   glyphMargin*/lineNumbers*/decorations*/contentLeft/contentWidth —— 本仓 Scintilla margin/indicator
    //     布局与基准 view 层不同，不单独暴露这些像素几何，留零值（无消费者）；
    //   minimap/overviewRuler/isWordWrapMinified/isViewportWrapping/wrappingColumn/
    //     verticalScrollbarWidth/horizontalScrollbarHeight —— 本仓未计算，留默认（std::any 空 / 0 / false）。
    editor::config::EditorLayoutInfo info{};
    info.width = static_cast<double>(width());
    // height 对位基准 EditorLayoutInfo.height = 内容区真实像素高（editorBrowser.ts:1102）：
    // 直接取 viewport 的像素高（与 viewportOrigin() 同假定：承载构造后 viewport 恒非空）。
    // 不用 lineHeight × SCI_LINESONSCREEN 的整行折算值——后者丢掉末行不足一行的高度，
    // 令依赖真实可用高度的消费者（zoneWidget _getMaximumHeightInLines）少算 sash 上限。
    const int lines = qMax(1, static_cast<int>(send(SCI_LINESONSCREEN)));
    info.height = static_cast<double>(viewport()->height());
    info.viewportColumn = static_cast<double>(lines);
    return info;
}

void ScintillaEditorWidget::notifyStatusChanged()
{
    // 对位 VSCode codeEditorWidget 落在 onDidChangeCursorPosition / onDidChangeModel 上的事件：
    // 编辑器只发事件，取数与写状态栏归 workbench 侧的编辑器状态贡献。
    Q_EMIT statusChanged();
    // 契约事件负载：光标位置在事件时刻的快照（对位基准 fire(e)）。
    editor::ICursorPositionChangedEvent event;
    event.position = getPosition();
    const QList<editor::core::Selection> selections = getSelections();
    for (int i = 1; i < selections.size(); ++i)
    {
        const editor::core::Selection &sel = selections.at(i);
        event.secondaryPositions.append(editor::core::Position{sel.positionLineNumber(), sel.positionColumn()});
    }
    Q_EMIT cursorPositionEvent(event);
}

void ScintillaEditorWidget::onCharAdded(int ch)
{
    // 括号自动闭合（对位 VSCode editor.autoClosingBrackets 的默认 languageDefined）：
    // 输入开括号补上配对并把光标留在中间；输入闭括号且下一个字符已是同字符时只跳过。
    // 基准该行为不做字符串/注释排除，这里保持同口径。
    if (const char closing = autoClosingFor(ch); closing != '\0')
    {
        const Scintilla::Position pos = send(SCI_GETCURRENTPOS);
        // SCI_INSERTTEXT 的 lParam 按 NUL 结尾 C 字符串读取：单 char 无结尾会读越界。
        const char text[2] = {closing, '\0'};
        send(SCI_INSERTTEXT, static_cast<uptr_t>(pos), reinterpret_cast<sptr_t>(text));
        // INSERTTEXT 会把插入点移到插入文本之后，显式拉回到两侧括号之间（对位基准光标留中间）。
        send(SCI_GOTOPOS, static_cast<uptr_t>(pos));
        return;
    }
    if (ch == ')' || ch == ']' || ch == '}')
    {
        const Scintilla::Position pos = send(SCI_GETCURRENTPOS);
        if (pos > 0 && send(SCI_GETCHARAT, static_cast<uptr_t>(pos)) == ch)
        {
            // 已存在同一闭括号：删掉刚输入的那个，光标前移到原括号之后（对位"越过"语义）。
            send(SCI_DELETERANGE, static_cast<uptr_t>(pos - 1), 1);
            send(SCI_GOTOPOS, static_cast<uptr_t>(pos));
        }
        return;
    }
    // 智能缩进仅在回车时处理：继承上一行缩进，按语言块结构加/减一级。
    if (ch != '\n' && ch != '\r')
        return;
    const Scintilla::Position pos = send(SCI_GETCURRENTPOS);
    const int line = static_cast<int>(send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(pos)));
    if (line <= 0)
        return;
    const int prevLine = line - 1;
    int indent = static_cast<int>(send(SCI_GETLINEINDENTATION, static_cast<uptr_t>(prevLine)));
    // 取上一行正文（不含行尾符）：SCI_GETLINE 会把 NUL 一并写入缓冲，直接用会污染 endsWith 判据。
    const Scintilla::Position lineStart = send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(prevLine));
    const Scintilla::Position lineEnd = send(SCI_GETLINEENDPOSITION, static_cast<uptr_t>(prevLine));
    QByteArray prev(static_cast<int>(lineEnd - lineStart) + 1, '\0');
    Sci_TextRange prevRange{};
    prevRange.chrg.cpMin = static_cast<Sci_Position>(lineStart);
    prevRange.chrg.cpMax = static_cast<Sci_Position>(lineEnd);
    prevRange.lpstrText = prev.data();
    send(SCI_GETTEXTRANGE, 0, reinterpret_cast<sptr_t>(&prevRange));
    const QByteArray trimmed = QByteArray(prev.constData()).trimmed();

    const bool python = isPython(m_languageId);
    // 上一行开启新块 → 缩进加一级：Python 以 ':' 结尾；Lua 以 then/do/function/repeat/else/elseif 结尾。
    const bool opensBlock =
        python ? trimmed.endsWith(':')
               : (trimmed.endsWith("then") || trimmed.endsWith("do") || trimmed.endsWith("function") ||
                  trimmed.endsWith("repeat") || trimmed.endsWith("else") || trimmed.endsWith("elseif"));
    // 上一行闭合块 → 新行缩进减一级：Lua 的 end/until/else/elseif 开头。
    const bool closesBlock = !python && (trimmed.startsWith("end") || trimmed.startsWith("until") ||
                                         trimmed.startsWith("elseif") || trimmed.startsWith("else"));

    if (opensBlock)
        indent += 4;
    if (closesBlock)
        indent = qMax(0, indent - 4);
    send(SCI_SETLINEINDENTATION, static_cast<uptr_t>(line), static_cast<sptr_t>(indent));
}

bool ScintillaEditorWidget::handleEditorKeyPress(QKeyEvent *event)
{
    // 对位 TabFocus 语义（tabFocus.ts:29-33）：tabFocusMode 为真时 Tab/Shift+Tab 不插入
    // 缩进、交还焦点导航链（editor.action.toggleTabFocusMode 切换；载体差异见 tabFocus.h 2）。
    if (nextpilot::plotscope::editor::TabFocus::getTabFocusMode() &&
        (event->key() == Qt::Key_Tab || event->key() == Qt::Key_Backtab))
    {
        event->ignore();
        return true;
    }
    return handleSurroundKeystroke(event);
}

bool ScintillaEditorWidget::event(QEvent *event)
{
    // Qt 承载差异（登记于 docs/design/vscode-alignment.md）：基准 CodeEditorWidget.dispose
    // 由宿主显式调用；Qt 侧页签关闭走 deleteLater，投递的 DeferredDelete 是「对象仍完整、
    // 删除尚未发生」的唯一挂点，在此对齐 dispose 时机——析构期契约子对象虚表已回退。
    if (event->type() == QEvent::DeferredDelete)
        dispose();
    // 对位 VSCode：Tab/Backtab 是编辑器的普通按键，由按键处理链消费，而不是被
    // Qt 默认的焦点导航截走。组合式承载下 offscreen/合成键不走焦点导航，故在此
    // 把 Tab/Backtab 交回本类 keyPressEvent，与真实键盘路径同构（1:1）。
    if (event->type() == QEvent::KeyPress)
    {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Tab || keyEvent->key() == Qt::Key_Backtab)
        {
            keyPressEvent(keyEvent);
            return true;
        }
    }
    return QWidget::event(event);
}

void ScintillaEditorWidget::keyPressEvent(QKeyEvent *event)
{
    // tabFocus 开启时 Tab/Backtab 交还焦点导航链（对位 toggleTabFocusMode）。
    if (handleEditorKeyPress(event))
        return;
    // 焦点归编辑器本身（不设 focus proxy）：按键经标准事件链转交内部承载 face，
    // 由 Scintilla 的 KeyDown(SCK_TAB/SCK_BACKTAB) 原生处理缩进，与真实键盘同路径。
    if (m_scintilla)
        QCoreApplication::sendEvent(m_scintilla, event);
}

bool ScintillaEditorWidget::handleSurroundKeystroke(QKeyEvent *event)
{
    // 只拦无修饰键（或 Shift，用于输入 ( 等）的单字符开括号；其余键交给内核。
    if (event->modifiers() != Qt::NoModifier && event->modifiers() != Qt::ShiftModifier)
        return false;
    const QString text = event->text();
    if (text.size() != 1)
        return false;
    const char closing = autoClosingFor(text.at(0).toLatin1());
    if (closing == '\0')
        return false;
    const Scintilla::Position anchor = send(SCI_GETANCHOR);
    const Scintilla::Position caret = send(SCI_GETCURRENTPOS);
    if (anchor == caret)
        return false; // 无选区：交给内核插入开括号，配对由 onCharAdded 补
    const Scintilla::Position start = qMin(anchor, caret);
    const Scintilla::Position end = qMax(anchor, caret);
    // 取原文 → 用括号包裹 → 重新选中原文（对位 VSCode 的 surround 结果）。
    QByteArray buffer(static_cast<int>(end - start) + 1, Qt::Uninitialized);
    Sci_TextRange range{};
    range.chrg.cpMin = static_cast<Sci_Position>(start);
    range.chrg.cpMax = static_cast<Sci_Position>(end);
    range.lpstrText = buffer.data();
    send(SCI_GETTEXTRANGE, 0, reinterpret_cast<sptr_t>(&range));
    const QString selected = QString::fromUtf8(buffer.constData());
    if (selected.isEmpty())
        return false;
    const QByteArray wrapped = (QString(text.at(0)) + selected + QLatin1Char(closing)).toUtf8();
    send(SCI_SETTARGETRANGE, static_cast<uptr_t>(start), static_cast<sptr_t>(end));
    send(SCI_REPLACETARGET, static_cast<uptr_t>(wrapped.size()), reinterpret_cast<sptr_t>(wrapped.constData()));
    send(SCI_SETSELECTIONSTART, static_cast<uptr_t>(start + 1));
    send(SCI_SETSELECTIONEND, static_cast<uptr_t>(end + 1));
    return true;
}

void ScintillaEditorWidget::onUpdateUi()
{
    // 括号匹配高亮已让位 contrib/bracketMatching 的 BracketMatchingController
    // （对位 VSCode bracketMatchingController——基准中该职责全在贡献侧；此处
    // 原自造 SCI_BRACEHIGHLIGHT 段随贡献落地移除，避免双高亮，登记于头注差异 7）。
    // 可视区首行变化 → 对位 ICodeEditor.onDidScrollChange（SCN_UPDATEUI 是承载侧唯一滚动通知面）。
    const int firstVisibleLine = static_cast<int>(send(SCI_GETFIRSTVISIBLELINE));
    if (firstVisibleLine != m_lastFirstVisibleLine)
    {
        m_lastFirstVisibleLine = firstVisibleLine;
        Q_EMIT scrolled();
        // 契约事件负载：滚动量在事件时刻的快照（全部为像素，与 getScrollTop/getScrollLeft 同源）。
        editor::IScrollEvent event;
        event.scrollTop = getScrollTop();
        event.scrollLeft = getScrollLeft();
        event.scrollWidth = getScrollWidth();
        event.scrollHeight = getScrollHeight();
        event.scrollTopChanged = true;
        Q_EMIT scrollEvent(event);
    }
}

void ScintillaEditorWidget::applyTheme()
{
    auto colorOr = [this](const char *token, const char *fallback) -> QColor {
        QColor c = m_theme ? m_theme->color(QString::fromLatin1(token)) : QColor();
        return c.isValid() ? c : QColor(QString::fromLatin1(fallback));
    };

    const QColor fg = colorOr("editor.foreground", "#D4D4D4");
    const QColor bg = colorOr("editor.background", "#1E1E1E");
    send(SCI_STYLESETFORE, STYLE_DEFAULT, colorToScintilla(fg));
    send(SCI_STYLESETBACK, STYLE_DEFAULT, colorToScintilla(bg));
    send(SCI_STYLECLEARALL);
    send(SCI_SETMARGINBACKN, 0, colorToScintilla(bg));
    send(SCI_SETMARGINBACKN, 1, colorToScintilla(bg));
    send(SCI_SETMARGINBACKN, kGlyphMargin, colorToScintilla(bg));
    // 行号区背景：Scintilla 的 SC_MARGIN_NUMBER 走 STYLE_LINENUMBER.back 绘制，
    // 不读 SCI_SETMARGINBACKN（见 MarginView::PaintMargin）。必须显式设成 editor.background
    // 才能与编辑区同底色（对齐 VSCode gutter），否则是 Scintilla 默认浅灰 #F3F3F3。
    send(SCI_STYLESETBACK, STYLE_LINENUMBER, colorToScintilla(bg));
    send(SCI_STYLESETFORE, STYLE_LINENUMBER, colorToScintilla(colorOr("editorLineNumber.foreground", "#858585")));
    // 断点/暂停 marker 用已登记 token：断点取错误色，暂停行取选区色。
    send(SCI_MARKERSETFORE, kBreakpointMarker, colorToScintilla(colorOr("editorError.foreground", "#F44747")));
    send(SCI_MARKERSETBACK, kBreakpointMarker, colorToScintilla(bg));
    send(SCI_MARKERSETFORE, kDebugLineMarker, colorToScintilla(colorOr("editor.selectionBackground", "#264F78")));
    send(SCI_MARKERSETBACK, kDebugLineMarker, colorToScintilla(bg));
    // 整行背景装饰（对位 view-overlays 的类名底色）随主题重取色。
    for (auto it = m_wholeLineMarkers.cbegin(); it != m_wholeLineMarkers.cend(); ++it)
    {
        const QString token = wholeLineColorToken(it.key());
        if (token.isEmpty())
            continue;
        const QColor color = m_theme ? m_theme->color(token) : QColor();
        if (color.isValid())
            send(SCI_MARKERSETBACK, static_cast<uptr_t>(it.value()), colorToScintilla(color));
    }
    // 折叠 marker 与括号高亮随主题。只用本仓 registry 已登记的 token——
    // 未登记 token 会返回洋红哨兵 #FF00FF（isValid 为真会被误用），故不写未登记名。
    const QColor foldFg = colorOr("tree.indentGuidesStroke", "#585858");
    for (int i = 0; i < editor::scintillaEdit::foldMarkerCount(); ++i)
    {
        const int marker = editor::scintillaEdit::foldMarkerIds()[i];
        send(SCI_MARKERSETFORE, static_cast<uptr_t>(marker), static_cast<sptr_t>(colorToScintilla(foldFg)));
        send(SCI_MARKERSETBACK, static_cast<uptr_t>(marker), static_cast<sptr_t>(colorToScintilla(bg)));
    }
    send(SCI_STYLESETFORE, STYLE_BRACELIGHT, colorToScintilla(colorOr("editor.selectionBackground", "#264F78")));
    send(SCI_STYLESETBOLD, STYLE_BRACELIGHT, 1);
    send(SCI_STYLESETFORE, STYLE_BRACEBAD, colorToScintilla(colorOr("editorError.foreground", "#F44747")));
    send(SCI_SETINDENTATIONGUIDES, SC_IV_REAL);
    send(SCI_SETCARETLINEVISIBLE, 1);
    send(SCI_SETCARETLINEBACK, colorToScintilla(colorOr("editor.lineHighlightBackground", "#2A2A2A")));

    // 按 languageId 取该 lexer 的配色表（VSCode Dark+ 语义色，随主题切换）。
    const StyleTable styleTable = styleTableFor(m_languageId);
    for (int i = 0; i < styleTable.count; ++i)
    {
        const StyleRule &rule = styleTable.rules[i];
        send(SCI_STYLESETFORE, rule.style, colorToScintilla(colorOr(rule.token, rule.fallback)));
    }
    // 主题切换后 minimap 的 style 色缓存失效，下一帧重建（底色取 BACK 不取 FORE）。
    if (m_minimap)
        m_minimap->invalidateStyleColors();
    // 括号高亮色池随主题重取（对位基准 registerThemingParticipant 重算 colorValues）。
    // 构造期 applyTheme 早于 applyBracketColorizationConfig：此时仅重设 indicator 样式，
    // 真正的启用/刷新由后者接手；主题运行期切换则就地重设并重绘。
    setupBracketIndicators();
    refreshBracketColorization();
}

void ScintillaEditorWidget::updateCursorStatus()
{
    // 文件信息项随内容/光标变化实时刷新。打字与光标移动走本函数（不走
    // notifyStatusChanged）。对位基准 editorStatus.ts：info 项随 ITextModel 内容变化实时更新。
    // 完整快照一次上报，呈现顺序（info 先、selection 后）由装配层的状态栏回调保证。
    notifyStatusChanged();
}

void ScintillaEditorWidget::onFileChanged(const QString &path)
{
    if (path != m_ref.resource)
        return;
    // 自保存写盘触发的通知：以内容比对判定，避免 Windows 上被合并的通知
    // 落在时间窗内而吞掉真正外部变更。读不到文件时保守放过，不误报。
    QFile currentFile(path);
    if (!currentFile.open(QIODevice::ReadOnly))
        return;
    const QByteArray current = currentFile.readAll();
    if (m_hasKnownContent && current == m_knownContent)
    {
        rewatchFile(path);
        return; // 自写或重复通知
    }
    // 内容已变：更新已知内容，使同一外部变更的重复通知不再重复提示。
    m_knownContent = current;
    m_hasKnownContent = true;
    if (m_dirty)
        return; // 有未保存改动时不提示，避免用户在外改与本地脏态冲突时被误导。
    Q_EMIT statusMessage(QStringLiteral("文件已在外部变更：%1").arg(QFileInfo(path).fileName()));
    rewatchFile(path);
}

void ScintillaEditorWidget::rewatchFile(const QString &path, const QString &oldPath)
{
    if (m_fileService)
    {
        // 契约路径：另存为换目标时重建 watch（旧句柄撤销），原子替换也靠重建覆盖。
        if (oldPath.isEmpty() || oldPath == path)
        {
            // 同 setFileService：句柄捕获的 provider 寿命不保证长于本 widget，只 reset 不 dispose。
            m_fileWatchHandle.reset();
            m_fileWatchHandle = m_fileService->watch(foundation::URI::file(path), files::IWatchOptions{});
        }
        else
        {
            // oldPath 与 path 不同（另存为）：m_ref 已由 saveAs 更新，完整重装监听。
            files::IFileService *service = m_fileService;
            m_fileWatchHandle.reset();
            m_fileChangeSubscription.reset();
            m_fileService = nullptr;
            setFileService(service);
        }
        return;
    }
    // 回退路径：另存为换了目标文件，移除旧路径监听，避免旧文件外部变更误报到新视图。
    if (!oldPath.isEmpty() && m_fileWatcher && m_fileWatcher->files().contains(oldPath))
        m_fileWatcher->removePath(oldPath);
    // 外部原子替换（如编辑器另存覆盖）会让 Qt 停止监听原 inode，须重新挂载。
    if (m_fileWatcher && !m_fileWatcher->files().contains(path))
        m_fileWatcher->addPath(path);
}

void ScintillaEditorWidget::markDirty(bool dirty)
{
    if (m_dirty == dirty)
        return;
    m_dirty = dirty;
    if (m_dirtyCallback)
        m_dirtyCallback(dirty);
}

bool ScintillaEditorWidget::writeTo(const QString &path)
{
    sptr_t length = 0;
    length = send(SCI_GETLENGTH);
    QByteArray buffer(static_cast<int>(length) + 1, '\0');
    send(SCI_GETTEXT, static_cast<uptr_t>(length) + 1, reinterpret_cast<sptr_t>(buffer.data()));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    // 按 SCI_GETLENGTH 的字节数显式写入，不依赖 NUL 截断（文档可能含 \0）。
    if (file.write(buffer.constData(), static_cast<qint64>(length)) != length)
        return false;
    // 写盘成功后记录实际落地内容：异步 fileChanged 到达时据此区分自写与外部变更。
    m_knownContent = buffer.left(static_cast<int>(length));
    m_hasKnownContent = true;
    return true;
}

bool ScintillaEditorWidget::save()
{
    if (!writeTo(m_ref.resource))
        return false;
    send(SCI_SETSAVEPOINT);
    markDirty(false);
    return true;
}

bool ScintillaEditorWidget::saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref)
{
    const QString oldPath = m_ref.resource;
    if (!writeTo(ref.resource))
        return false;
    m_ref = ref;
    // 另存为换了资源身份——语言可能变（.lua→.py），须重建 lexer 与折叠层级；
    // 文件监听须从旧路径改挂新路径，否则新文件外部变更永不提示、旧 lexer 残留。
    const QString firstLine = firstLineOf(content());
    const QString newLanguageId =
        m_languages ? m_languages->guessLanguageIdByFilepathOrFirstLine(m_ref.resource, firstLine) : QString();
    if (newLanguageId != m_languageId)
    {
        configureLexer(firstLine);
        m_foldingController->onModelChanged();
        applyTheme();
    }
    rewatchFile(m_ref.resource, oldPath);
    send(SCI_SETSAVEPOINT);
    markDirty(false);
    return true;
}

bool ScintillaEditorWidget::dirty() const { return m_dirty; }

QByteArray ScintillaEditorWidget::content()
{
    const sptr_t length = send(SCI_GETLENGTH);
    // SCI_GETTEXT 写入 length+1 字节（含结尾 NUL）：缓冲区须留 length+1，否则末尾被截断/内容为空。
    QByteArray buffer(static_cast<int>(length) + 1, Qt::Uninitialized);
    send(SCI_GETTEXT, static_cast<uptr_t>(length) + 1, reinterpret_cast<sptr_t>(buffer.data()));
    buffer.resize(static_cast<int>(length));
    return buffer;
}

void ScintillaEditorWidget::applyModelText(const QByteArray &text)
{
    // SCI_SETTEXT 会改保存点；先灌文本再置保存点，避免把"载入模型"误判为脏。
    // 期间置 m_internalUpdate：装载文本是模型 → 视图的单向写入，不能回调内容变更（否则把旧内容回灌模型）。
    m_internalUpdate = true;
    send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>(text.constData()));
    send(SCI_SETSAVEPOINT);
    m_internalUpdate = false;
    markDirty(false);
}

QPair<int, int> ScintillaEditorWidget::byteSelection() const
{
    // 对位 QTextCursor 的选区两端（start/end）：保留两处位置，保持一致。
    const int start = static_cast<int>(send(SCI_GETSELECTIONSTART));
    const int end = static_cast<int>(send(SCI_GETSELECTIONEND));
    return {start, end};
}

void ScintillaEditorWidget::setByteSelection(QPair<int, int> sel)
{
    const sptr_t length = send(SCI_GETLENGTH);
    const int start = static_cast<int>(qMin(static_cast<sptr_t>(sel.first), length));
    const int end = static_cast<int>(qMin(static_cast<sptr_t>(sel.second), length));
    send(SCI_SETSELECTIONSTART, static_cast<uptr_t>(start));
    send(SCI_SETSELECTIONEND, static_cast<uptr_t>(end));
}

void ScintillaEditorWidget::replaceContentPreservingUndo(const QByteArray &text)
{
    // 对位 QTextCursor 局部替换保留 undo 栈：整段设为 target 后 REPLACETARGET。
    // SCI_SETTEXT 会清空 undo 栈，跨视图同步不能用它，否则其它视图的历史被抹掉。
    const sptr_t length = send(SCI_GETLENGTH);
    // 同步写入同理：这是模型 → 视图的镜像，不回灌模型。
    m_internalUpdate = true;
    send(SCI_SETTARGETRANGE, 0, static_cast<sptr_t>(length));
    send(SCI_REPLACETARGET, static_cast<uptr_t>(text.size()), reinterpret_cast<sptr_t>(text.constData()));
    m_internalUpdate = false;
}

void ScintillaEditorWidget::markSaved()
{
    send(SCI_SETSAVEPOINT);
    markDirty(false);
}

void ScintillaEditorWidget::markUnsaved()
{
    // 崩溃恢复回填：文本由模型单向写入（replaceContentPreservingUndo 不动保存点），这里显式
    // 呈现未保存态。对位基准 workingCopy.resolve 后 working copy 处于 dirty。
    markDirty(true);
}

bool ScintillaEditorWidget::isWordWrap() const { return send(SCI_GETWRAPMODE) != SC_WRAP_NONE; }

bool ScintillaEditorWidget::toggleWordWrap()
{
    // 对位 VSCode editor.action.toggleWordWrap：on ↔ off（word 折行）。
    const bool now = isWordWrap();
    send(SCI_SETWRAPMODE, static_cast<uptr_t>(now ? SC_WRAP_NONE : SC_WRAP_WORD));
    return !now;
}

ScintillaEditorWidget *ScintillaEditorWidget::fromFocus(QWidget *focus)
{
    for (QWidget *w = focus; w != nullptr; w = w->parentWidget())
        if (auto *editor = dynamic_cast<ScintillaEditorWidget *>(w))
            return editor;
    return nullptr;
}

// ---- minimap（对位 VSCode editor/minimap.enabled）----

void ScintillaEditorWidget::syncMinimap()
{
    // 右侧留出 minimap 宽度（文本不钻到 minimap 底下）。禁用时收回 margin。
    constexpr int kMinimapWidth = 96;
    send(SCI_SETMARGINRIGHT, static_cast<uptr_t>(m_minimapEnabled ? kMinimapWidth + 4 : 0));

    if (!m_minimapEnabled)
    {
        if (m_minimap)
            m_minimap->hide();
        return;
    }
    if (!m_minimap)
    {
        m_minimap = new ScintillaMinimap(this, this);
        // 懒创建时把已读到的 editor.minimap.* 配置推给新实例（顺序无关：setter 各自 update）。
        m_minimap->setRenderCharacters(m_minimapRenderCharacters);
        m_minimap->setShowSliderMouseOver(m_minimapSliderMouseOver);
        m_minimap->setMaxColumn(m_minimapMaxColumn);
    }
    // 停靠在文本区右侧（viewport 右缘）；QAbstractScrollArea 的子控件坐标相对 viewport 之外的
    // 整个 widget，故用 width()/height() 定位到最右。
    m_minimap->setGeometry(width() - kMinimapWidth, 0, kMinimapWidth, height());
    m_minimap->raise();
    m_minimap->show();
    m_minimap->update();
}

void ScintillaEditorWidget::setMinimapEnabled(bool enabled)
{
    if (m_minimapEnabled == enabled)
        return;
    m_minimapEnabled = enabled;
    syncMinimap();
}

bool ScintillaEditorWidget::isMinimapEnabled() const { return m_minimapEnabled; }

void ScintillaEditorWidget::applyLineNumbersConfig()
{
    // 对位 EditorRenderLineNumbersOption（editorOptions.ts:4027）：读取值 → validate（枚举外回落默认）
    // → compute（'off'/'on'/'relative'/'interval' 各归其档）。本仓配置是用户可编辑 JSON，
    // 未经基准的 options schema 校验，故显式走 validate 再 compute。
    // 生效值口径：配置值先过 schema 的 enum 白名单（对位 editorOptions.ts:4034，枚举外按未设置处理），
    // 再进 validate（:4046，四档字符串/函数各归其档）。
    editor::config::LineNumbersType raw;
    if (m_configuration)
    {
        const QVariant value = m_configuration->getValue(QStringLiteral("editor.lineNumbers"));
        if (value.isValid() && editor::config::EditorRenderLineNumbersOption::enumValues().contains(value.toString()))
            raw = value.toString();
    }
    setRenderLineNumbers(editor::config::EditorRenderLineNumbersOption::validate(raw));
}

void ScintillaEditorWidget::setRenderLineNumbers(
    editor::config::InternalEditorRenderLineNumbersOptions renderLineNumbers)
{
    m_renderLineNumbers = std::move(renderLineNumbers);
    // 对位基准 lineNumbers.ts：off 整列不显示（prepareRender 直接置 null，:145-148）；
    // on 走 Scintilla 原生绝对行号；relative/interval 需逐行定制文本，切到 SC_MARGIN_TEXT 由
    // refreshLineNumbers 写入（基准逐 view 行渲染文本，承载差异见 lineNumbers.h 文件注）。
    if (m_renderLineNumbers.renderType == editor::config::RenderLineNumbersType::Off)
    {
        send(SCI_SETMARGINWIDTHN, 0, 0);
        return;
    }
    send(SCI_SETMARGINWIDTHN, 0, 42);
    if (m_renderLineNumbers.renderType == editor::config::RenderLineNumbersType::On)
        send(SCI_SETMARGINTYPEN, 0, SC_MARGIN_NUMBER);
    else
        send(SCI_SETMARGINTYPEN, 0, SC_MARGIN_TEXT);
    refreshLineNumbers();
}

void ScintillaEditorWidget::refreshLineNumbers()
{
    if (m_renderLineNumbers.renderType != editor::config::RenderLineNumbersType::Relative &&
        m_renderLineNumbers.renderType != editor::config::RenderLineNumbersType::Interval &&
        m_renderLineNumbers.renderType != editor::config::RenderLineNumbersType::Custom)
        return;
    const int current = currentLine();
    const int lineCount = static_cast<int>(send(SCI_GETLINECOUNT));
    for (int i = 0; i < lineCount; ++i)
    {
        const QString text = editor::getLineRenderLineNumber(m_renderLineNumbers, i + 1, current, lineCount);
        const QByteArray utf8 = text.toUtf8();
        send(SCI_MARGINSETTEXT, static_cast<uptr_t>(i), reinterpret_cast<sptr_t>(utf8.constData()));
    }
}

void ScintillaEditorWidget::setupBracketIndicators()
{
    // 对位 colorizedBracketPairsDecorationProvider.ts:106-125：6 个前景 token 取色后
    // 过滤透明色，得到动态色池；错误色走独立 token。foreground4/5/6 基准为透明，
    // 默认主题下有效池为 3 色，故第 4 层括号循环回第 1 色而非不着色。
    static const char *kTokens[editor::kBracketColorPoolSize] = {
        "editorBracketHighlight.foreground1", "editorBracketHighlight.foreground2",
        "editorBracketHighlight.foreground3", "editorBracketHighlight.foreground4",
        "editorBracketHighlight.foreground5", "editorBracketHighlight.foreground6",
    };
    m_bracketColors.clear();
    for (const char *token : kTokens)
    {
        const QColor c = m_theme ? m_theme->color(QString::fromLatin1(token)) : QColor();
        // 对位基准 .filter(c => !c.isTransparent())：跳过未登记/透明色。
        if (c.isValid() && c.alphaF() > 0.0)
            m_bracketColors.append(c);
    }
    // 主题服务未装配或色池全透明时，回退到基准 dark 默认不透明三色，保证功能真实可见。
    if (m_bracketColors.isEmpty())
        m_bracketColors = {QColor(QStringLiteral("#FFD700")), QColor(QStringLiteral("#DA70D6")),
                           QColor(QStringLiteral("#179FFF"))};
    for (int i = 0; i < m_bracketColors.size(); ++i)
    {
        send(SCI_INDICSETSTYLE, i, INDIC_TEXTFORE);
        send(SCI_INDICSETFORE, i, static_cast<uptr_t>(colorToScintilla(m_bracketColors.at(i))));
    }
    // 错误色 indicator 固定为池容量上界（kBracketColorPoolSize），避免与有效色 indicator 冲突。
    const QColor unexpected =
        m_theme ? m_theme->color(QStringLiteral("editorBracketHighlight.unexpectedBracket.foreground")) : QColor();
    const QColor errorColor = unexpected.isValid() && unexpected.alphaF() > 0.0 ? unexpected : QColor("#CCF21212");
    send(SCI_INDICSETSTYLE, editor::kBracketColorPoolSize, INDIC_TEXTFORE);
    send(SCI_INDICSETFORE, editor::kBracketColorPoolSize, static_cast<uptr_t>(colorToScintilla(errorColor)));
}

void ScintillaEditorWidget::applyBracketColorizationConfig()
{
    // 配置状态归 ColorizedBracketPairsDecorationProvider（对位基准模型层 provider）；
    // widget 只负责接线与 view 端重绘。
    bool enabled = true;
    bool independent = false;
    if (m_configuration)
    {
        const QJsonValue ev = m_configuration->getValue(QStringLiteral("editor.bracketPairColorization.enabled"));
        if (ev.isBool())
            enabled = ev.toBool();
        const QJsonValue iv = m_configuration->getValue(
            QStringLiteral("editor.bracketPairColorization.independentColorPoolPerBracketType"));
        if (iv.isBool())
            independent = iv.toBool();
    }
    setBracketColorization(enabled, independent);
}

void ScintillaEditorWidget::setBracketColorization(bool enabled, bool independentPool)
{
    m_bracketColorizationProvider->setEnabled(enabled);
    m_bracketColorizationProvider->setIndependentColorPoolPerBracketType(independentPool);
    if (enabled)
        setupBracketIndicators();
    refreshBracketColorization();
}

bool ScintillaEditorWidget::isBracketColorizationEnabled() const { return m_bracketColorizationProvider->isEnabled(); }

bool ScintillaEditorWidget::isBracketIndependentPool() const
{
    return m_bracketColorizationProvider->independentColorPoolPerBracketType();
}

void ScintillaEditorWidget::refreshBracketColorization()
{
    // 先清全文所有 indicator 槽位（固定 6 色上界 + 1 错误色），再按当前文本重算（关闭时也走清理）。
    constexpr int kIndicatorCount = editor::kBracketColorPoolSize + 1;
    const sptr_t docLen = send(SCI_GETLENGTH);
    for (int i = 0; i < kIndicatorCount; ++i)
    {
        send(SCI_SETINDICATORCURRENT, i);
        send(SCI_INDICATORCLEARRANGE, 0, docLen);
    }
    if (m_bracketColors.isEmpty())
        return;

    // 装饰序列由模型层 provider 产出（对位基准 ColorizedBracketPairsDecorationProvider），
    // view 端按有效池大小取模绘制（基准 colorValues[level % colorValues.length]）。
    const int poolSize = m_bracketColors.size();
    const QByteArray text = modelValue();
    const QVector<editor::BracketSpan> spans = m_bracketColorizationProvider->computeDecorations(text);
    for (const editor::BracketSpan &span : spans)
    {
        const int indicator = span.unmatched ? editor::kBracketColorPoolSize : (span.level % poolSize);
        send(SCI_SETINDICATORCURRENT, indicator);
        send(SCI_INDICATORFILLRANGE, span.position, 1);
    }
}

void ScintillaEditorWidget::setStickyScroll(bool enabled, int maxLineCount)
{
    // 配置与 sticky 作用域链归 StickyScrollController（对位基准 stickyScrollController.ts:50）。
    m_stickyController->setEnabled(enabled, maxLineCount);
}

void ScintillaEditorWidget::setStickyModel(const QString &model) { m_stickyController->setModel(model); }

void ScintillaEditorWidget::refreshStickyScroll()
{
    // 顶部让位由组内容容器（面包屑槽位）完成，编辑器内部坐标系从 0 起。
    m_stickyController->onDidResize(0);
}

void ScintillaEditorWidget::setCodeLens(bool enabled) { m_codeLensContribution->setEnabled(enabled); }

void ScintillaEditorWidget::refreshCodeLens() { m_codeLensContribution->onModelChange(); }

bool ScintillaEditorWidget::isCodeLensEnabled() const { return m_codeLensContribution->isEnabled(); }

bool ScintillaEditorWidget::isStickyScrollEnabled() const { return m_stickyController->isEnabled(); }

int ScintillaEditorWidget::stickyScrollMaxLineCount() const { return m_stickyController->maxLineCount(); }

QString ScintillaEditorWidget::stickyModel() const { return m_stickyController->model(); }

editor::IEditorContribution *ScintillaEditorWidget::getContribution(const QString &id)
{
    // 对位 ICodeEditor.getContribution（codeEditorWidget.ts:1086）：转包装配件的 get。
    return m_contributions->get(id);
}

void ScintillaEditorWidget::focusInEvent(QFocusEvent *event)
{
    // 对位基准每编辑器一份 scoped 键服务（codeEditorWidget.ts:2237 bindTo 自身服务），
    // 键值天然只反映当前编辑器；本仓键表是全局一份，故在焦点进入时按本编辑器刷新。
    syncEditorReadonlyKey();
    QWidget::focusInEvent(event);
}

void ScintillaEditorWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_scintilla)
        m_scintilla->setGeometry(rect());
    syncMinimap();
    // 对位 VSCode .find-widget 固定在编辑器右上角：窗口缩放时同步重定位，避免浮层错位。
    if (m_findWidget && m_findWidget->isVisible())
    {
        const int w = qMin(560, width() - 24);
        m_findWidget->setGeometry(width() - w - 12, 8, w, m_findWidget->sizeHint().height());
    }
    // sticky scroll 位于面包屑下方，横向铺满（承载在 StickyScrollController，惰性创建）。
    if (m_stickyController && m_stickyController->stickyScroll())
    {
        scintillaeditor::StickyScrollWidget *sticky = m_stickyController->stickyScroll();
        sticky->setGeometry(0, 0, width(), sticky->height());
    }
    // 对位 ICodeEditor.onDidLayoutChange：视口尺寸变化后发一次。
    Q_EMIT layoutChanged();
    // 契约事件负载 fire(layoutInfo)：在事件时刻取快照。期间若再发生一次布局，
    // 前一次回调持有的仍是此刻快照（值传递），而非回读最新 layoutInfo。
    Q_EMIT layoutEvent(getLayoutInfo());
}

void ScintillaEditorWidget::showEditorContextMenu(const QPoint &screenPos)
{
    // 对位 VSCode editor.onContextMenu（codeEditorWidget.ts:179/1986）+ 基准
    // contextmenu.ts:81 的 _onContextMenu：右键先聚焦本编辑器，再交给工作台
    // 按 MenuId.EditorContext 弹菜单，使撤销/重做/剪贴/全选作用于本编辑器。
    if (m_contextMenuHandler)
    {
        setFocus();
        m_contextMenuHandler(screenPos);
    }
}

bool ScintillaEditorWidget::handleEditorContextMenu(QContextMenuEvent *event)
{
    // 有 handler 时走工作台菜单（对位基准 ContextMenuController.showContextMenu），
    // 并接受事件避免再弹 Scintilla 原生菜单；无 handler 回退原生右键（兜底）。
    if (m_contextMenuHandler)
    {
        showEditorContextMenu(event->globalPos());
        event->accept();
        return true;
    }
    return false;
}

void ScintillaEditorWidget::contextMenuEvent(QContextMenuEvent *event)
{
    if (handleEditorContextMenu(event))
        return;
    if (m_scintilla)
        QCoreApplication::sendEvent(m_scintilla, event);
}

QString ScintillaEditorWidget::selectedText() const
{
    const sptr_t len = send(SCI_GETSELTEXT);
    QByteArray buffer(static_cast<int>(len) + 1, Qt::Uninitialized);
    send(SCI_GETSELTEXT, 0, reinterpret_cast<sptr_t>(buffer.data()));
    buffer.resize(static_cast<int>(len));
    return QString::fromUtf8(buffer);
}

bool ScintillaEditorWidget::find(const QString &query, bool previous, int flags, int scopeStart, int scopeEnd)
{
    if (query.isEmpty())
        return false;
    const QByteArray needle = query.toUtf8();
    const sptr_t docLen = send(SCI_GETLENGTH);
    // scopeStart/scopeEnd 对位基准 FindState.searchScope："在选中内容中查找"时把
    // 搜索区间收缩到该范围，回绕也只在该范围内（不越过选区边界）。无效则全文。
    const bool scoped = scopeStart >= 0 && scopeEnd > scopeStart;
    const Sci_PositionCR lo = scoped ? static_cast<Sci_PositionCR>(scopeStart) : 0;
    const Sci_PositionCR hi = scoped ? qMin(static_cast<Sci_PositionCR>(scopeEnd), static_cast<Sci_PositionCR>(docLen))
                                     : static_cast<Sci_PositionCR>(docLen);
    const Scintilla::Position anchor = send(SCI_GETANCHOR);
    const Scintilla::Position caret = send(SCI_GETCURRENTPOS);
    // 对位 VSCode FindController 的 next/previous：向前从 caret、向后从 anchor 继续。
    // Scintilla Document::FindText 以 cpMin<=cpMax 判方向（Editor.cxx:4290 转发），
    // 故 previous 用 cpMin=start, cpMax=lo 触发真正的反向搜索；先前版本只换起点仍向前，
    // 使"上一个"名存实亡。回绕时 previous 从区间末端反向、next 从区间首端正向。
    const Sci_PositionCR start = qBound(lo, static_cast<Sci_PositionCR>(previous ? anchor : caret), hi);
    Sci_TextToFind ttf{};
    ttf.chrg.cpMin = start;
    ttf.chrg.cpMax = static_cast<Sci_PositionCR>(previous ? lo : hi);
    ttf.lpstrText = needle.constData();
    const sptr_t pos = send(SCI_FINDTEXT, static_cast<uptr_t>(flags), reinterpret_cast<sptr_t>(&ttf));
    if (pos < 0)
    {
        // 查找到边界后回绕（对位 VSCode wrapAround：previous 从区间末端、next 从区间首端）。
        ttf.chrg.cpMin = static_cast<Sci_PositionCR>(previous ? hi : lo);
        ttf.chrg.cpMax = static_cast<Sci_PositionCR>(previous ? lo : hi);
        if (send(SCI_FINDTEXT, static_cast<uptr_t>(flags), reinterpret_cast<sptr_t>(&ttf)) < 0)
            return false;
    }
    const Sci_Position found = ttf.chrgText.cpMin;
    send(SCI_SETSELECTIONSTART, static_cast<uptr_t>(found));
    send(SCI_SETSELECTIONEND, static_cast<uptr_t>(ttf.chrgText.cpMax));
    send(SCI_SCROLLCARET);
    return true;
}

bool ScintillaEditorWidget::replaceSelection(const QString &replacement)
{
    const QByteArray bytes = replacement.toUtf8();
    const sptr_t start = send(SCI_GETSELECTIONSTART);
    const sptr_t end = send(SCI_GETSELECTIONEND);
    if (start == end)
        return false;
    send(SCI_SETTARGETRANGE, static_cast<uptr_t>(start), static_cast<sptr_t>(end));
    send(SCI_REPLACETARGET, static_cast<uptr_t>(bytes.size()), reinterpret_cast<sptr_t>(bytes.constData()));
    return true;
}

int ScintillaEditorWidget::replaceAll(const QString &query, const QString &replacement, int flags, int scopeStart,
                                      int scopeEnd)
{
    if (query.isEmpty())
        return 0;
    const QByteArray needle = query.toUtf8();
    const QByteArray repl = replacement.toUtf8();
    const bool scoped = scopeStart >= 0 && scopeEnd > scopeStart;
    const Sci_PositionCR lo = scoped ? static_cast<Sci_PositionCR>(scopeStart) : 0;
    // Scintilla 无 SCI_REPLACEALL 消息：逐个 SCI_FINDTEXT + 局部 REPLACETARGET，
    // 从替换后位置继续，避免空替换死循环（对位 VSCode replaceAll 全量替换）。
    // 全文模式每次重读 docLen（保留原行为）；scope 模式按累计长度差顺延区间末端，
    // 使"在选中内容中查找"的替换始终作用于原选区翻译后的位置。
    int count = 0;
    Sci_PositionCR from = lo;
    Sci_PositionCR accumulatedDelta = 0;
    while (true)
    {
        const Sci_PositionCR docLen = static_cast<Sci_PositionCR>(send(SCI_GETLENGTH));
        const Sci_PositionCR end = scoped ? static_cast<Sci_PositionCR>(scopeEnd) + accumulatedDelta : docLen;
        if (from > end)
            break;
        Sci_TextToFind ttf{};
        ttf.chrg.cpMin = from;
        ttf.chrg.cpMax = end;
        ttf.lpstrText = needle.constData();
        if (send(SCI_FINDTEXT, static_cast<uptr_t>(flags), reinterpret_cast<sptr_t>(&ttf)) < 0)
            break;
        send(SCI_SETTARGETRANGE, static_cast<uptr_t>(ttf.chrgText.cpMin), static_cast<sptr_t>(ttf.chrgText.cpMax));
        send(SCI_REPLACETARGET, static_cast<uptr_t>(repl.size()), reinterpret_cast<sptr_t>(repl.constData()));
        ++count;
        const Sci_PositionCR delta =
            static_cast<Sci_PositionCR>(repl.size()) - (ttf.chrgText.cpMax - ttf.chrgText.cpMin);
        accumulatedDelta += delta;
        from = ttf.chrgText.cpMin + static_cast<Sci_PositionCR>(repl.size());
        if (repl.isEmpty() && from <= ttf.chrgText.cpMin)
            from = ttf.chrgText.cpMax + 1;
    }
    return count;
}

FindWidget *ScintillaEditorWidget::findWidget(bool create)
{
    if (!create && !m_findWidget)
        return nullptr;
    if (!m_findWidget)
    {
        m_findWidget = new FindWidget(this, this);
        // 对位 VSCode .find-widget：右上角固定宽度浮层，不占正文布局。
        const int w = qMin(560, width() - 24);
        m_findWidget->setGeometry(width() - w - 12, 8, w, m_findWidget->sizeHint().height());
    }
    return m_findWidget;
}

void ScintillaEditorWidget::revealFind(bool withReplace) { findWidget(true)->reveal(withReplace); }

int ScintillaEditorWidget::matchesCount(const QString &query, int flags, int scopeStart, int scopeEnd) const
{
    if (query.isEmpty())
        return 0;
    const QByteArray needle = query.toUtf8();
    const bool scoped = scopeStart >= 0 && scopeEnd > scopeStart;
    const Sci_PositionCR lo = scoped ? static_cast<Sci_PositionCR>(scopeStart) : 0;
    const Sci_PositionCR hi =
        scoped ? static_cast<Sci_PositionCR>(scopeEnd) : static_cast<Sci_PositionCR>(send(SCI_GETLENGTH));
    int count = 0;
    Sci_PositionCR from = lo;
    Sci_TextToFind ttf{};
    ttf.lpstrText = needle.constData();
    while (from <= hi)
    {
        ttf.chrg.cpMin = from;
        ttf.chrg.cpMax = hi;
        if (send(SCI_FINDTEXT, static_cast<uptr_t>(flags), reinterpret_cast<sptr_t>(&ttf)) < 0)
            break;
        ++count;
        from = ttf.chrgText.cpMax > ttf.chrgText.cpMin ? ttf.chrgText.cpMax : ttf.chrgText.cpMin + 1;
    }
    return count;
}

// ---- ICodeEditor 查找契约面：基准 matchCase/wholeWord/isRegex → 承载 SCFIND_* 位 ----
namespace {
int toFindFlags(bool matchCase, bool wholeWord, bool isRegex)
{
    return editor::scintillaEdit::findFlags(matchCase, wholeWord, isRegex);
}
} // namespace

bool ScintillaEditorWidget::findText(const QString &query, bool previous, bool matchCase, bool wholeWord, bool isRegex,
                                     int scopeStart, int scopeEnd)
{
    return find(query, previous, toFindFlags(matchCase, wholeWord, isRegex), scopeStart, scopeEnd);
}

bool ScintillaEditorWidget::replaceSelectionText(const QString &replacement) { return replaceSelection(replacement); }

int ScintillaEditorWidget::replaceAllText(const QString &query, const QString &replacement, bool matchCase,
                                          bool wholeWord, bool isRegex, int scopeStart, int scopeEnd)
{
    return replaceAll(query, replacement, toFindFlags(matchCase, wholeWord, isRegex), scopeStart, scopeEnd);
}

int ScintillaEditorWidget::matchesCountText(const QString &query, bool matchCase, bool wholeWord, bool isRegex,
                                            int scopeStart, int scopeEnd) const
{
    return matchesCount(query, toFindFlags(matchCase, wholeWord, isRegex), scopeStart, scopeEnd);
}

} // namespace nextpilot::plotscope::scintillaeditor

// 工厂实现（声明见 codeEditorService.h）：唯一 new 具体承载编辑器处。
namespace nextpilot::plotscope::editor {
ICodeEditor *createTextCodeEditor(const workbench::IResourceEditorInput &ref, QWidget *parent,
                                  workbench::IThemeService *theme, workbench::ILanguageService *languages,
                                  workbench::IConfigurationService *configuration)
{
    return new scintillaeditor::ScintillaEditorWidget(theme, ref, parent, languages, configuration);
}
} // namespace nextpilot::plotscope::editor
