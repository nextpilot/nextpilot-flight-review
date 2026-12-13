#pragma once

// 对位 VSCode 1.148.0 settingsTreeModels.ts:1247-1330 的 parseQuery / IParsedQuery：
// 设置页搜索语法解析。纯逻辑层（header-only），可 headless 单测。
//
// 基准五条前缀正则（均支持 "..." 包裹的带空格值，逗号分隔多值）：
//   @tag: / @ext: / @feature: / @id: / @lang:；@modified 为独立 tag。
// 本仓语义映射（见 IL2GJ3 §④-B）：
//   @tag: → category；@ext: → owner 扩展 id；@feature: → key 前缀 feature.；
//   @id: → key 子串；@lang: → ILanguageService 语言 id；@modified → 改过的项。

#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workbench::settings {

struct ParsedSettingsQuery
{
    QStringList tags;             // @tag: → category 过滤词（逗号分隔）
    QStringList extensionFilters; // @ext: → 扩展 id 过滤词
    QStringList featureFilters;   // @feature: → feature 过滤词
    QStringList idFilters;        // @id: → key 过滤词
    QString languageFilter;       // @lang: 首个值（基准只取第一个）
    bool modified = false;        // @modified
    QString query;                // 去掉所有前缀后的自由文本
};

namespace detail {

// 提取前缀值：形如 @id:value 或 @id:"a b"，支持逗号分隔。
// 返回移除匹配后的剩余串，命中值追加到 out。对位 getTagsForType。
inline QString extractPrefix(const QString &text, const QString &prefix, QStringList &out)
{
    QString result;
    int i = 0;
    const int n = text.size();
    while (i < n)
    {
        // 前缀必须出现在串首或空白之后（对位基准 /(^|\s)@id:/）。
        const bool atBoundary = (i == 0) || text.at(i - 1).isSpace();
        if (atBoundary && text.mid(i, prefix.size()) == prefix)
        {
            int j = i + prefix.size();
            QString raw;
            if (j < n && text.at(j) == QLatin1Char('"'))
            {
                // 引号值："..." 内允许空格，取到右引号。
                const int end = text.indexOf(QLatin1Char('"'), j + 1);
                if (end >= 0)
                {
                    raw = text.mid(j + 1, end - j - 1);
                    j = end + 1;
                }
                else
                {
                    // 无闭合引号：取到串尾。
                    raw = text.mid(j + 1);
                    j = n;
                }
            }
            else
            {
                // 无引号：取到下一个空白（对位 [^"]\S*）。
                while (j < n && !text.at(j).isSpace())
                    ++j;
                raw = text.mid(i + prefix.size(), j - (i + prefix.size()));
            }
            // 逗号分隔逐项 trim、丢弃空白项（对位 split(',').map(trim).filter）。
            for (const QString &part : raw.split(QLatin1Char(',')))
            {
                const QString trimmed = part.trimmed();
                if (!trimmed.isEmpty())
                    out.append(trimmed);
            }
            i = j;
            continue;
        }
        result.append(text.at(i));
        ++i;
    }
    return result;
}

} // namespace detail

// 对位 parseQuery：按基准顺序依次剥离 @tag:/@modified/@ext:/@feature:/@id:/@lang:，
// 剩余为自由文本。不识别的前缀保留在自由文本里（基准行为：正则只认这五种）。
inline ParsedSettingsQuery parseSettingsQuery(const QString &input)
{
    ParsedSettingsQuery out;
    QString q = input;

    q = detail::extractPrefix(q, QStringLiteral("@tag:"), out.tags);

    // @modified：独立 token（对位 query.replace(/@modified/, ...)），从串中剥离。
    {
        QString result;
        int i = 0;
        const int n = q.size();
        while (i < n)
        {
            const bool atBoundary = (i == 0) || q.at(i - 1).isSpace();
            if (atBoundary && q.mid(i, 9) == QStringLiteral("@modified"))
            {
                out.modified = true;
                i += 9;
                continue;
            }
            result.append(q.at(i));
            ++i;
        }
        q = result;
    }

    q = detail::extractPrefix(q, QStringLiteral("@ext:"), out.extensionFilters);
    q = detail::extractPrefix(q, QStringLiteral("@feature:"), out.featureFilters);
    q = detail::extractPrefix(q, QStringLiteral("@id:"), out.idFilters);
    // @lang: 基准只取第一个语言过滤值（languageFilter: langs.length ? langs[0] : undefined）。
    QStringList langs;
    q = detail::extractPrefix(q, QStringLiteral("@lang:"), langs);
    if (!langs.isEmpty())
        out.languageFilter = langs.first();

    out.query = q.trimmed();
    return out;
}

} // namespace nextpilot::plotscope::workbench::settings
