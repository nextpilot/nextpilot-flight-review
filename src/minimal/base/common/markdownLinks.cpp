// 对位 VSCode `src/vs/base/common/markdownLinks.ts`（1.148.0，commit 661626d0）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
//
// 成员与承载差异见 markdownLinks.h 的文件头。

#include "base/common/markdownLinks.h"

#include <QStringList>

#include <algorithm>
#include <utility>

namespace nextpilot::plotscope::base {

namespace {

// 对位基准 `marked.lexer(markdown)`：第三方词法器未搬（见 markdownLinks.h 文件头第 1 条），
// 入口以空 token 表承载；调用方据此原样返回文档，与基准 lexer 抛异常的分支同形。
std::vector<marked::Token> lexer(const QString &markdown)
{
    (void)markdown;
    return {};
}

} // namespace

// 对位 markdownLinks.ts:15。
bool isOpaque(const marked::Token &token)
{
    static const QStringList opaqueTypes = {QStringLiteral("code"), QStringLiteral("codespan"), QStringLiteral("html"),
                                            QStringLiteral("link"), QStringLiteral("image"),    QStringLiteral("def")};
    return opaqueTypes.contains(token.type);
}

// 对位 markdownLinks.ts:29。
std::vector<marked::Token> childrenOf(const marked::Token &token)
{
    if (!token.items.empty())
    {
        return token.items;
    }

    if (!token.header.empty() || !token.rows.empty())
    {
        std::vector<marked::Token> cells;
        for (const std::vector<marked::Token> &headerCell : token.header)
        {
            cells.insert(cells.end(), headerCell.begin(), headerCell.end());
        }
        for (const std::vector<std::vector<marked::Token>> &row : token.rows)
        {
            for (const std::vector<marked::Token> &rowCell : row)
            {
                cells.insert(cells.end(), rowCell.begin(), rowCell.end());
            }
        }
        return cells;
    }

    return token.tokens;
}

// 对位 markdownLinks.ts:48：只取 token 的 text（无则 raw），有子 token 则递归。
QString markdownTokensToPlainText(const std::vector<marked::Token> &tokens)
{
    QString text;
    for (const marked::Token &token : tokens)
    {
        text += token.tokens.empty() ? (token.text.isEmpty() ? token.raw : token.text)
                                     : markdownTokensToPlainText(token.tokens);
    }
    return text;
}

// 对位 markdownLinks.ts:84：定位用 `indexOf(raw, cursor)`，落在消费该源的那枚 token 上。
int collectEdits(const std::vector<marked::Token> &tokens, const QString &markdown, int cursor,
                 const IMarkdownRewriter &rewriter, std::vector<IMarkdownEdit> &edits, std::vector<IRange> &codeRanges,
                 std::vector<marked::Token> &unlocatable)
{
    for (const marked::Token &token : tokens)
    {
        if (!isOpaque(token))
        {
            const std::vector<marked::Token> children = childrenOf(token);
            if (!children.empty())
            {
                cursor = collectEdits(children, markdown, cursor, rewriter, edits, codeRanges, unlocatable);
                continue;
            }
        }

        const QString &raw = token.raw;
        if (raw.isEmpty())
        {
            continue;
        }

        const int start = markdown.indexOf(raw, cursor);
        if (start < 0)
        {
            if (token.type == QLatin1String("link") || token.type == QLatin1String("image"))
            {
                unlocatable.push_back(token);
            }
            continue;
        }

        const int end = start + raw.size();
        cursor = end;

        if (token.type == QLatin1String("code") || token.type == QLatin1String("codespan"))
        {
            codeRanges.push_back(IRange{start, end});
        }
        else if (token.type == QLatin1String("link") || token.type == QLatin1String("image"))
        {
            const std::optional<QString> replacement = rewriter.rewriteLink(token);
            if (replacement.has_value())
            {
                edits.push_back(IMarkdownEdit{start, end, *replacement});
            }
            else
            {
                // token 原样保留时，它内部嵌套的东西（链接里的图片之类）仍要遍历。
                collectEdits(childrenOf(token), markdown, start, rewriter, edits, codeRanges, unlocatable);
            }
        }
    }

    return cursor;
}

// 对位 markdownLinks.ts:136：词法器消费掉却没产出 token 的源，正是链接引用定义。
std::vector<IRange> findDefinitionRanges(const std::vector<marked::Token> &tokens, const QString &markdown)
{
    std::vector<IRange> ranges;
    int cursor = 0;

    for (const marked::Token &token : tokens)
    {
        const QString &raw = token.raw;
        const int start = raw.isEmpty() ? -1 : markdown.indexOf(raw, cursor);
        if (start < 0)
        {
            // 定位不到的一块会让它之后的全部源被读成一条巨大定义：宁可什么都不认领。
            return {};
        }

        if (start > cursor && !markdown.mid(cursor, start - cursor).trimmed().isEmpty())
        {
            ranges.push_back(IRange{cursor, start});
        }

        cursor = start + raw.size();
    }

    if (!markdown.mid(cursor).trimmed().isEmpty())
    {
        ranges.push_back(IRange{cursor, static_cast<int>(markdown.size())});
    }

    return ranges;
}

// 对位 markdownLinks.ts:167。
QString rewriteMarkdownLinks(const QString &markdown, const IMarkdownRewriter &rewriter)
{
    // 基准此处包 try/catch 兜词法器异常；本仓词法器入口不抛异常，分支结构保留以便换实现时照搬。
    const std::vector<marked::Token> tokens = lexer(markdown);

    std::vector<IMarkdownEdit> edits;
    std::vector<IRange> codeRanges;
    std::vector<marked::Token> unlocatable;
    collectEdits(tokens, markdown, 0, rewriter, edits, codeRanges, unlocatable);

    const IMarkdownRewriteContext context{codeRanges, findDefinitionRanges(tokens, markdown), unlocatable};
    std::vector<IMarkdownEdit> additional = rewriter.additionalEdits(markdown, context);
    edits.insert(edits.end(), std::make_move_iterator(additional.begin()), std::make_move_iterator(additional.end()));

    if (edits.empty())
    {
        return markdown;
    }

    std::sort(edits.begin(), edits.end(),
              [](const IMarkdownEdit &a, const IMarkdownEdit &b) { return a.start < b.start; });

    QString result;
    int position = 0;
    for (const IMarkdownEdit &edit : edits)
    {
        if (edit.start < position)
        {
            continue;
        }
        result += markdown.mid(position, edit.start - position) + edit.replacement;
        position = edit.end;
    }
    return result + markdown.mid(position);
}

} // namespace nextpilot::plotscope::base
