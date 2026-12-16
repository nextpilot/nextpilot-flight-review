#pragma once

// 对位 VSCode `src/vs/base/common/linkedText.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`ILink`（linkedText.ts:8-12）、`LinkedTextNode`（linkedText.ts:14）、
// `LinkedText`（linkedText.ts:16-24）、`LINK_REGEX`（linkedText.ts:26）、
// `parseLinkedText`（linkedText.ts:28-55）。
//
// 承载差异（如实标注）：
//   - 基准 `type LinkedTextNode = string | ILink` 用 `std::variant<QString, ILink>` 承载。
//   - 基准 `@memoize` 装饰器缓存 `toString()` 结果；C++ 用 `mutable std::optional<QString>` 承载
//     同一「首次求值后固定」语义（不引入 `decorators.h` 这个尚未搬的模块）。
//   - 基准正则 `gi` 标志用 `CaseInsensitiveOption` 承载，`\3` 反向引用由 PCRE2 语义支持。

#include <QRegularExpression>
#include <QString>

#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// linkedText.ts:8 `export interface ILink`
struct ILink
{
    const QString label;
    const QString href;
    const std::optional<QString> title;
};

// linkedText.ts:14 `export type LinkedTextNode = string | ILink`
using LinkedTextNode = std::variant<QString, ILink>;

// linkedText.ts:16 `export class LinkedText`
class LinkedText
{
private:
    mutable std::optional<QString> _memoizedToString;

public:
    const std::vector<LinkedTextNode> nodes;

    explicit LinkedText(std::vector<LinkedTextNode> nodes) : nodes(std::move(nodes)) {}

    // linkedText.ts:21 `toString(): string`（基准带 `@memoize`）
    const QString &toString() const
    {
        if (!_memoizedToString.has_value())
        {
            QString result;
            for (const LinkedTextNode &node : nodes)
            {
                if (const QString *text = std::get_if<QString>(&node))
                {
                    result += *text;
                }
                else
                {
                    result += std::get<ILink>(node).label;
                }
            }
            _memoizedToString = result;
        }
        return *_memoizedToString;
    }
};

// linkedText.ts:26 `const LINK_REGEX = /\[([^\]]+)\]\(((?:https?:\/\/|command:|file:)[^\)\s]+)(?: (["'])(.+?)(\3))?\)/gi`
inline const QRegularExpression LINK_REGEX{
    QStringLiteral(R"(\[([^\]]+)\]\(((?:https?://|command:|file:)[^)\s]+)(?: (["'])(.+?)(\3))?\))"),
    QRegularExpression::CaseInsensitiveOption};

// linkedText.ts:28 `export function parseLinkedText(text: string): LinkedText`
inline LinkedText parseLinkedText(const QString &text)
{
    std::vector<LinkedTextNode> result;

    int index = 0;
    QRegularExpressionMatchIterator it = LINK_REGEX.globalMatch(text);

    while (it.hasNext())
    {
        const QRegularExpressionMatch match = it.next();
        const int matchIndex = match.capturedStart(0);

        if (matchIndex - index > 0)
        {
            result.push_back(text.mid(index, matchIndex - index));
        }

        const QString label = match.captured(1);
        const QString href = match.captured(2);
        const QString title = match.captured(4);

        if (!title.isEmpty())
        {
            result.push_back(ILink{label, href, title});
        }
        else
        {
            result.push_back(ILink{label, href, std::nullopt});
        }

        index = matchIndex + match.capturedLength(0);
    }

    if (index < text.size())
    {
        result.push_back(text.mid(index));
    }

    return LinkedText(std::move(result));
}

} // namespace nextpilot::plotscope::base
