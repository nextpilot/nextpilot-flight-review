#pragma once

#include <QColor>
#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QVector>

namespace nextpilot::plotscope::workbench {
class IThemeService;
}

namespace nextpilot::plotscope::workbench::files {

// 关键字级语法高亮。对位 VSCode 的 tokenization 最小面：
// 只做「看得见的着色」，不含语义分析；颜色随主题切换重算，规则集不变。
//
// 规则按扩展名选一套；不认识的扩展名保持不高亮，避免给纯文本加噪声。
class SyntaxHighlighter final : public QSyntaxHighlighter
{
public:
    // theme 为空时按应用 palette 判断主题、直接取 ThemeTokens；有线时经 IThemeService 取当前色。
    SyntaxHighlighter(QTextDocument *document, const QString &path, IThemeService *theme = nullptr);

    // 主题变更后重算格式并重刷（对位 VSCode tokenTheme 变更后的 re-tokenize）。
    void refreshTheme();

    // 该扩展名是否有规则；供 AbstractTextEditor 决定是否装配高亮器。
    static bool hasRulesFor(const QString &path);
    // 规则集名称（"cpp" / "json" / "markdown" / "ini"），无规则返回空串。
    static QString languageFor(const QString &path);

protected:
    void highlightBlock(const QString &text) override;

private:
    enum class Language
    {
        None,
        Code,
        Json,
        Markdown,
        Ini,
    };

    void initFormats();
    QColor colorOf(const QString &token) const;
    void highlightCode(const QString &text);
    void highlightJson(const QString &text);
    void highlightMarkdown(const QString &text);
    void highlightIni(const QString &text);

    IThemeService *m_theme = nullptr;
    Language m_language = Language::None;

    // 拼成一整条交替正则，避免按规则逐遍扫描整行。
    QRegularExpression m_codePattern;
    QRegularExpression m_jsonPattern;
    QRegularExpression m_markdownPattern;
    QRegularExpression m_iniPattern;

    QTextCharFormat m_keyword;
    QTextCharFormat m_string;
    QTextCharFormat m_number;
    QTextCharFormat m_comment;
    QTextCharFormat m_preproc;
    QTextCharFormat m_heading;
    QTextCharFormat m_emphasis;
    QTextCharFormat m_section;
};

} // namespace nextpilot::plotscope::workbench::files
