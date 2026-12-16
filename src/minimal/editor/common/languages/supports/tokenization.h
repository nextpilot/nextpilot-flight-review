#pragma once

#include <QMap>
#include <QString>
#include <QVector>

#include <optional>

namespace nextpilot::plotscope::theme {

// 语法高亮的 token 样式表：scope -> 取色 token 名 + 字形。
// 对位 VSCode `TokenTheme`（`vs/editor/common/languages/supports/tokenization.ts`）：
// VSCode 的 TokenTheme 由 ColorMap 构造、对外只给 colorId 与 metadata；
// 本类给出 token 名与字形，实色由调用方经 IThemeService 解析，本类不持有颜色。
class TokenTheme
{
public:
    enum class Scope
    {
        Comment,
        String,
        Preprocessor,
        Keyword,
        Number,
        Heading,
        Emphasis,
        Section,
    };

    static QString token(Scope scope);
    static bool bold(Scope scope);
    static bool italic(Scope scope);
};

} // namespace nextpilot::plotscope::theme

namespace nextpilot::plotscope::editor {

// ==================== tokenization.ts 具名契约 ====================
// FontStyle/ColorId/MetadataConsts 等编码常量本仓无具名承载，以 int 承载；
// 颜色以 QString（#RRGGBB）承载。

// 对位 ITokenThemeRule（tokenization.ts:11）。
struct ITokenThemeRule
{
    QString token;                     // :12
    std::optional<QString> foreground; // :13
    std::optional<QString> background; // :14
    std::optional<QString> fontStyle;  // :15
};

// 对位 ParsedTokenThemeRule（tokenization.ts:18）：解析后的 token 主题规则。
struct ParsedTokenThemeRule
{
    ParsedTokenThemeRule(QString token, int index, int fontStyle, std::optional<QString> foreground,
                         std::optional<QString> background)
        : token(std::move(token)), index(index), fontStyle(fontStyle), foreground(std::move(foreground)),
          background(std::move(background))
    {
    }
    QString token;                     // :21
    int index = 0;                     // :22
    int fontStyle = -1;                // :27 -1 if not set
    std::optional<QString> foreground; // :28
    std::optional<QString> background; // :29
};

// 对位 ThemeTrieElementRule（tokenization.ts:278）：主题 trie 节点的样式规则。
struct ThemeTrieElementRule
{
    ThemeTrieElementRule(int fontStyle, int foreground, int background)
        : fontStyle(fontStyle), foreground(foreground), background(background)
    {
    }
    // 对位 clone（:297）。
    ThemeTrieElementRule clone() const { return ThemeTrieElementRule(fontStyle, foreground, background); }
    // 对位 acceptOverwrite（:301）：非默认值覆盖。
    void acceptOverwrite(int newFontStyle, int newForeground, int newBackground)
    {
        if (newFontStyle != -1)
            fontStyle = newFontStyle;
        if (newForeground != 0)
            foreground = newForeground;
        if (newBackground != 0)
            background = newBackground;
    }
    int fontStyle = -1;        // :281
    int foreground = 0;        // :282 ColorId
    int background = 0;        // :283 ColorId
    unsigned int metadata = 0; // :284
};

// 对位 ExternalThemeTrieElement（tokenization.ts:319）：可序列化的 trie 节点。
struct ExternalThemeTrieElement
{
    explicit ExternalThemeTrieElement(ThemeTrieElementRule mainRule) : mainRule(std::move(mainRule)) {}
    ThemeTrieElementRule mainRule;                    // :321
    QMap<QString, ExternalThemeTrieElement> children; // :322
};

// 对位 ThemeTrieElement（tokenization.ts:340）：主题 trie 内部节点。
struct ThemeTrieElement
{
    explicit ThemeTrieElement(ThemeTrieElementRule mainRule) : mainRule(std::move(mainRule)) {}
    // 对位 toExternalThemeTrieElement（:354）。
    ExternalThemeTrieElement toExternalThemeTrieElement() const
    {
        ExternalThemeTrieElement ext(mainRule);
        for (auto it = children.cbegin(); it != children.cend(); ++it)
            ext.children.insert(it.key(), it.value().toExternalThemeTrieElement());
        return ext;
    }
    // 对位 match（:362）：按 token 的 dot 分段匹配，返回最具体规则。
    ThemeTrieElementRule match(const QString &token) const
    {
        if (token.isEmpty())
            return mainRule;
        const int dotIndex = token.indexOf(QLatin1Char('.'));
        const QString head = dotIndex == -1 ? token : token.left(dotIndex);
        const QString tail = dotIndex == -1 ? QString() : token.mid(dotIndex + 1);
        auto it = children.constFind(head);
        if (it == children.cend())
            return mainRule;
        return it.value().match(tail);
    }
    ThemeTrieElementRule mainRule;            // :343
    QMap<QString, ThemeTrieElement> children; // :344
};

// 对位 ColorMap（tokenization.ts:157）：颜色字符串 ↔ colorId 双向映射。
class ColorMap
{
public:
    // 对位 getId（:169）：null → 0；颜色按大写规范化分配递增 id。
    int getId(const std::optional<QString> &color)
    {
        if (!color)
            return 0;
        const QString key = color->trimmed().toUpper();
        auto it = m_color2id.constFind(key);
        if (it != m_color2id.cend())
            return it.value();
        const int value = ++m_lastColorId;
        m_color2id.insert(key, value);
        m_id2color.append(key);
        return value;
    }
    // 对位 getColor（:196）：按 id 取回颜色字符串。
    QString getColor(int colorId) const
    {
        if (colorId < 0 || colorId >= m_id2color.size())
            return QString();
        return m_id2color.at(colorId);
    }

private:
    int m_lastColorId = 0;         // :159
    QVector<QString> m_id2color;   // :160
    QMap<QString, int> m_color2id; // :161
};

} // namespace nextpilot::plotscope::editor
