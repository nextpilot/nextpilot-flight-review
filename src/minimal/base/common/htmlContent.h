#pragma once

// 对位 VSCode base/common/htmlContent.ts：IMarkdownString 及其具名契约。
// 基准里的 MarkdownString 是 IMarkdownString 的实现类，供平台各层以富文本消息承载。
// C++ 承载：string→QString；UriComponents→foundation::UriComponents（见 base/common/uri.h）；
// { [href]: UriComponents }→QHash<QString, foundation::UriComponents>。方法名逐字对齐基准。

#include "base/common/uri.h"

#include <QHash>
#include <QString>
#include <QStringList>

#include <optional>

namespace nextpilot::plotscope::base {

// 对位基准 htmlContent.ts:12 MarkdownStringTrustedOptions。
struct MarkdownStringTrustedOptions
{
    QStringList enabledCommands; // 基准 readonly enabledCommands: readonly string[]
};

// 对位基准 htmlContent.ts:16 IMarkdownString。
struct IMarkdownString
{
    QString value;                                              // 基准 readonly value: string
    std::optional<bool> isTrusted;                              // 基准 boolean | MarkdownStringTrustedOptions
    std::optional<MarkdownStringTrustedOptions> trustedOptions; // isTrusted 为对象形态时的承载
    bool supportThemeIcons = false;                             // 基准 readonly supportThemeIcons?: boolean
    bool supportHtml = false;                                   // 基准 readonly supportHtml?: boolean
    bool supportAlertSyntax = false;                  // 基准 readonly supportAlertSyntax?: boolean（@internal）
    std::optional<foundation::UriComponents> baseUri; // 基准 readonly baseUri?: UriComponents
    std::optional<QHash<QString, foundation::UriComponents>> uris; // 基准 uris?: { [href: string]: UriComponents }
};

// 对位基准 htmlContent.ts:27 MarkdownStringTextNewlineStyle（const enum）。
enum class MarkdownStringTextNewlineStyle
{
    Paragraph = 0,
    Break = 1,
};

// 对位基准 htmlContent.ts:32 MarkdownString implements IMarkdownString。
// 构造对位基准 constructor(value: string = '', isTrustedOrOptions = false)：
// isTrusted 为 bool 时直接置位并把三个支持开关置 false；为 options 时逐字段承载。
class MarkdownString : public IMarkdownString
{
public:
    MarkdownString() = default;

    explicit MarkdownString(const QString &value, bool isTrusted = false)
        : IMarkdownString{value, isTrusted, {}, false, false, false, {}, {}}
    {
    }

    MarkdownString(const QString &value, const MarkdownStringTrustedOptions &options, bool supportThemeIcons = false,
                   bool supportHtml = false, bool supportAlertSyntax = false)
        : IMarkdownString{value, {}, options, supportThemeIcons, supportHtml, supportAlertSyntax, {}, {}}
    {
    }

    // 对位基准 MarkdownString.lift(dto: IMarkdownString): MarkdownString。
    static MarkdownString lift(const IMarkdownString &dto)
    {
        MarkdownString result(dto.value);
        result.isTrusted = dto.isTrusted;
        result.trustedOptions = dto.trustedOptions;
        result.supportThemeIcons = dto.supportThemeIcons;
        result.supportHtml = dto.supportHtml;
        result.supportAlertSyntax = dto.supportAlertSyntax;
        result.baseUri = dto.baseUri;
        result.uris = dto.uris;
        return result;
    }
};

} // namespace nextpilot::plotscope::base
