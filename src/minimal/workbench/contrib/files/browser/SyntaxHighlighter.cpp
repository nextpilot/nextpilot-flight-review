#include "SyntaxHighlighter.h"

#include "platform/theme/common/ThemeTokens.h"
#include "platform/theme/common/TokenTheme.h"
#include "workbench/common/include/IThemeService.h"

#include <QApplication>
#include <QFileInfo>
#include <QFont>
#include <QPalette>
#include <QStringList>

namespace nextpilot::plotscope::workbench::files {

namespace {

// 一份够用的 C/C++ 关键字表。只覆盖保留字，不维护类型名与标准库符号：
// 高亮不需要语义，多一层类型表只会带来维护负担。
// 注意：此处**不带**外层括号，拼接时由 `\b(?:%1)\b` 统一包裹。
const char *const kCodeKeywords =
    R"(alignas|alignof|asm|auto|bitand|bitor|bool|break|case|catch|char|char16_t|char32_t|class|compl|concept|const|consteval|constexpr|constinit|const_cast|continue|co_await|co_return|co_yield|decltype|default|delete|do|double|dynamic_cast|else|enum|explicit|export|extern|false|float|for|friend|goto|if|inline|int|long|mutable|namespace|new|noexcept|nullptr|operator|or|private|protected|public|register|reinterpret_cast|requires|return|short|signed|sizeof|static|static_assert|static_cast|struct|switch|template|this|thread_local|throw|true|try|typedef|typeid|typename|union|unsigned|using|virtual|void|volatile|while|xor)";

const QString kCommentGroup = QStringLiteral("comment");
const QString kStringGroup = QStringLiteral("string");
const QString kPreprocGroup = QStringLiteral("preproc");
const QString kKeywordGroup = QStringLiteral("keyword");
const QString kNumberGroup = QStringLiteral("number");
const QString kSectionGroup = QStringLiteral("section");
const QString kHeadingGroup = QStringLiteral("heading");
const QString kEmphasisGroup = QStringLiteral("emphasis");

bool isDarkPalette() { return QApplication::palette().color(QPalette::Window).lightness() < 128; }

} // namespace

SyntaxHighlighter::SyntaxHighlighter(QTextDocument *document, const QString &path, IThemeService *theme)
    : QSyntaxHighlighter(document), m_theme(theme)
{
    const QString language = languageFor(path);
    if (language == QStringLiteral("cpp"))
        m_language = Language::Code;
    else if (language == QStringLiteral("json"))
        m_language = Language::Json;
    else if (language == QStringLiteral("markdown"))
        m_language = Language::Markdown;
    else if (language == QStringLiteral("ini"))
        m_language = Language::Ini;
    else
        m_language = Language::None;

    initFormats();

    // 每条分支用原始字符串单独写，再拼起来：命名组多、转义多，
    // 混在一个字面量里最容易出现括号或反斜杠错配。
    // 原始字符串不能塞进 QStringLiteral（它是宏，参数会被 QT_UNICODE_LITERAL
    // 再套一层），所以走 QString::fromUtf8；拼好的串先落到局部变量，
    // 不要把整段拼接直接写进 QRegularExpression 的参数位。
    const QString keywordAlternation = QString::fromLatin1(kCodeKeywords);

    const QString codePattern =
        QString::fromUtf8(R"((?<comment>//[^\n]*))") +
        QString::fromUtf8(R"(|(?<string>"(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*'))") +
        QString::fromUtf8(R"(|(?<preproc>^[ \t]*#[^\n]*))") +
        QString::fromUtf8(R"(|(?<keyword>\b(?:%1)\b))").arg(keywordAlternation) +
        QString::fromUtf8(R"(|(?<number>\b(?:0[xX][0-9a-fA-F]+|\d+(?:\.\d+)?(?:[uUlLfF]+)?)\b))");
    m_codePattern = QRegularExpression(codePattern);

    const QString jsonPattern = QString::fromUtf8(R"((?<section>"(?:[^"\\]|\\.)*"[ \t]*:))") +
                                QString::fromUtf8(R"(|(?<string>"(?:[^"\\]|\\.)*"))") +
                                QString::fromUtf8(R"(|(?<number>-?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?))") +
                                QString::fromUtf8(R"(|(?<preproc>\b(?:true|false|null)\b))");
    m_jsonPattern = QRegularExpression(jsonPattern);

    const QString markdownPattern = QString::fromUtf8(R"((?<heading>^#{1,6}[ \t]+[^\n]*))") +
                                    QString::fromUtf8(R"(|(?<emphasis>\*\*[^*\n]+\*\*))") +
                                    QString::fromUtf8(R"(|(?<string>`[^`\n]+`))") +
                                    QString::fromUtf8(R"(|(?<comment>^[ \t]*>[ \t]?[^\n]*))") +
                                    QString::fromUtf8(R"(|(?<keyword>\[[^\]\n]*\]\([^)\n]*\)))");
    m_markdownPattern = QRegularExpression(markdownPattern);

    const QString iniPattern = QString::fromUtf8(R"((?<comment>^[ \t]*[;#][^\n]*))") +
                               QString::fromUtf8(R"(|(?<section>^[ \t]*\[[^\]\n]*\]))") +
                               QString::fromUtf8(R"(|(?<keyword>^[ \t]*[^=:\n;]+)[=:])");
    m_iniPattern = QRegularExpression(iniPattern);
}

void SyntaxHighlighter::initFormats()
{
    using nextpilot::plotscope::theme::TokenTheme;

    auto formatFor = [this](TokenTheme::Scope scope) {
        QTextCharFormat format;
        format.setForeground(colorOf(TokenTheme::token(scope)));
        if (TokenTheme::bold(scope))
            format.setFontWeight(QFont::Bold);
        if (TokenTheme::italic(scope))
            format.setFontItalic(true);
        return format;
    };

    m_keyword = formatFor(TokenTheme::Scope::Keyword);
    m_string = formatFor(TokenTheme::Scope::String);
    m_number = formatFor(TokenTheme::Scope::Number);
    m_comment = formatFor(TokenTheme::Scope::Comment);
    m_preproc = formatFor(TokenTheme::Scope::Preprocessor);
    m_heading = formatFor(TokenTheme::Scope::Heading);
    m_emphasis = formatFor(TokenTheme::Scope::Emphasis);
    m_section = formatFor(TokenTheme::Scope::Section);
}

QColor SyntaxHighlighter::colorOf(const QString &token) const
{
    if (m_theme)
        return m_theme->color(token);
    // 没有主题服务时按 palette 推断当前主题；取色仍只走 ThemeTokens。
    using nextpilot::plotscope::theme::ThemeTokens;
    const ThemeTokens::Theme theme = isDarkPalette() ? ThemeTokens::Theme::Dark : ThemeTokens::Theme::Light;
    return ThemeTokens::color(theme, token);
}

void SyntaxHighlighter::refreshTheme()
{
    initFormats();
    rehighlight();
}

QString SyntaxHighlighter::languageFor(const QString &path)
{
    if (path.isEmpty())
        return {};
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == QStringLiteral("c") || suffix == QStringLiteral("cc") || suffix == QStringLiteral("cpp") ||
        suffix == QStringLiteral("cxx") || suffix == QStringLiteral("h") || suffix == QStringLiteral("hh") ||
        suffix == QStringLiteral("hpp") || suffix == QStringLiteral("hxx") || suffix == QStringLiteral("inl") ||
        suffix == QStringLiteral("ipp"))
        return QStringLiteral("cpp");
    if (suffix == QStringLiteral("json"))
        return QStringLiteral("json");
    if (suffix == QStringLiteral("md") || suffix == QStringLiteral("markdown") || suffix == QStringLiteral("mdx"))
        return QStringLiteral("markdown");
    if (suffix == QStringLiteral("ini") || suffix == QStringLiteral("conf") || suffix == QStringLiteral("cfg") ||
        suffix == QStringLiteral("toml") || suffix == QStringLiteral("env") || suffix == QStringLiteral("properties"))
        return QStringLiteral("ini");
    return {};
}

bool SyntaxHighlighter::hasRulesFor(const QString &path) { return !languageFor(path).isEmpty(); }

void SyntaxHighlighter::highlightBlock(const QString &text)
{
    setCurrentBlockState(0);
    switch (m_language)
    {
        case Language::Code: highlightCode(text); break;
        case Language::Json: highlightJson(text); break;
        case Language::Markdown: highlightMarkdown(text); break;
        case Language::Ini: highlightIni(text); break;
        default: break;
    }
}

void SyntaxHighlighter::highlightCode(const QString &text)
{
    // 块注释跨行：上一行停在注释态时，本行从行首到 `*/` 全按注释着色。
    QVector<QPair<int, int>> commentRanges;
    int scanFrom = 0;
    if (previousBlockState() == 1)
    {
        const int end = text.indexOf(QStringLiteral("*/"));
        if (end < 0)
        {
            setFormat(0, text.length(), m_comment);
            setCurrentBlockState(1);
            return;
        }
        setFormat(0, end + 2, m_comment);
        commentRanges.append(qMakePair(0, end + 2));
        scanFrom = end + 2;
    }

    // 行内从 `/*` 找配对的 `*/`；找不到就把本行余下部分标注释并置跨行态。
    int open = text.indexOf(QStringLiteral("/*"), scanFrom);
    while (open >= 0)
    {
        const int close = text.indexOf(QStringLiteral("*/"), open + 2);
        if (close < 0)
        {
            setFormat(open, text.length() - open, m_comment);
            commentRanges.append(qMakePair(open, text.length()));
            setCurrentBlockState(1);
            break;
        }
        setFormat(open, close + 2 - open, m_comment);
        commentRanges.append(qMakePair(open, close + 2));
        open = text.indexOf(QStringLiteral("/*"), close + 2);
    }

    const auto inComment = [&commentRanges](int pos) {
        for (const auto &range : commentRanges)
            if (pos >= range.first && pos < range.second)
                return true;
        return false;
    };

    auto it = m_codePattern.globalMatch(text);
    while (it.hasNext())
    {
        const QRegularExpressionMatch match = it.next();
        if (inComment(match.capturedStart()))
            continue;

        auto apply = [&match, this](const QString &group, const QTextCharFormat &format) {
            const QStringView view(group);
            const int start = match.capturedStart(view);
            if (start >= 0)
                setFormat(start, match.capturedLength(view), format);
        };

        apply(kCommentGroup, m_comment);
        apply(kStringGroup, m_string);
        apply(kPreprocGroup, m_preproc);
        apply(kKeywordGroup, m_keyword);
        apply(kNumberGroup, m_number);
    }
}

void SyntaxHighlighter::highlightJson(const QString &text)
{
    auto it = m_jsonPattern.globalMatch(text);
    while (it.hasNext())
    {
        const QRegularExpressionMatch match = it.next();
        auto apply = [&match, this](const QString &group, const QTextCharFormat &format) {
            const QStringView view(group);
            const int start = match.capturedStart(view);
            if (start >= 0)
                setFormat(start, match.capturedLength(view), format);
        };
        apply(kSectionGroup, m_section);
        apply(kStringGroup, m_string);
        apply(kNumberGroup, m_number);
        apply(kPreprocGroup, m_keyword);
    }
}

void SyntaxHighlighter::highlightMarkdown(const QString &text)
{
    auto it = m_markdownPattern.globalMatch(text);
    while (it.hasNext())
    {
        const QRegularExpressionMatch match = it.next();
        auto apply = [&match, this](const QString &group, QTextCharFormat format) {
            const QStringView view(group);
            const int start = match.capturedStart(view);
            if (start >= 0)
                setFormat(start, match.capturedLength(view), format);
        };

        QTextCharFormat heading = m_heading;
        heading.setFontWeight(QFont::Bold);
        apply(kHeadingGroup, heading);

        QTextCharFormat emphasis = m_emphasis;
        emphasis.setFontWeight(QFont::Bold);
        apply(kEmphasisGroup, emphasis);

        apply(kStringGroup, m_string);
        apply(kCommentGroup, m_comment);
        apply(kKeywordGroup, m_keyword);
    }
}

void SyntaxHighlighter::highlightIni(const QString &text)
{
    auto it = m_iniPattern.globalMatch(text);
    while (it.hasNext())
    {
        const QRegularExpressionMatch match = it.next();
        auto apply = [&match, this](const QString &group, const QTextCharFormat &format) {
            const QStringView view(group);
            const int start = match.capturedStart(view);
            if (start >= 0)
                setFormat(start, match.capturedLength(view), format);
        };
        apply(kCommentGroup, m_comment);
        apply(kSectionGroup, m_section);
        apply(kKeywordGroup, m_keyword);
    }
}

} // namespace nextpilot::plotscope::workbench::files
