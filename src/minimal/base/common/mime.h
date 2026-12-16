#pragma once

// 对位 VSCode `src/vs/base/common/mime.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 承载 `Mimes`（mime.ts:7-15）、`mapExtToTextMimes`（:25）、`mapExtToMediaMimes`（:40）、
// `getMediaOrTextMime`（:102）、`getMediaMime`（:111）、`getExtensionForMimeType`（:117）、
// `normalizeMimeType`（:132）、`isTextStreamMime`（:147）。
//
// 语言映射：
//   - 基准 `export const Mimes = Object.freeze({...})` 是冻结对象字面量，此处用只含
//     静态常量的 `struct Mimes` 承载，成员名与取值一一对应。
//   - 基准 `MapExtToMediaMimes` 的索引签名取值为 `string | string[]`，此处统一收成
//     `QStringList` 承载：单值映射写成单元素列表，取值处沿用基准
//     `Array.isArray(mimeType) ? mimeType[0] : mimeType` 的语义。
//   - `normalizeMimeType` 的双重载（`strict: true` 时返回 `string | undefined`）在 C++
//     用第二参数区分：不带 `strict` 返回 `QString`，带 `strict` 返回 `std::optional<QString>`。

#include "base/common/path.h"

#include <QRegularExpression>
#include <QString>
#include <QStringList>

#include <map>
#include <optional>

namespace nextpilot::plotscope::base {

struct Mimes
{
    static inline const QString text = QStringLiteral("text/plain");
    static inline const QString binary = QStringLiteral("application/octet-stream");
    static inline const QString unknown = QStringLiteral("application/unknown");
    static inline const QString markdown = QStringLiteral("text/markdown");
    static inline const QString latex = QStringLiteral("text/latex");
    static inline const QString uriList = QStringLiteral("text/uri-list");
    static inline const QString html = QStringLiteral("text/html");
};

namespace {

inline const std::map<QString, QString> mapExtToTextMimes{
    {QStringLiteral(".css"), QStringLiteral("text/css")},
    {QStringLiteral(".csv"), QStringLiteral("text/csv")},
    {QStringLiteral(".htm"), QStringLiteral("text/html")},
    {QStringLiteral(".html"), QStringLiteral("text/html")},
    {QStringLiteral(".ics"), QStringLiteral("text/calendar")},
    {QStringLiteral(".js"), QStringLiteral("text/javascript")},
    {QStringLiteral(".json"), QStringLiteral("application/json")},
    {QStringLiteral(".map"), QStringLiteral("application/json")},
    {QStringLiteral(".mjs"), QStringLiteral("text/javascript")},
    {QStringLiteral(".txt"), QStringLiteral("text/plain")},
    {QStringLiteral(".xml"), QStringLiteral("text/xml")},
};

// Known media mimes that we can handle
inline const std::map<QString, QStringList> mapExtToMediaMimes{
    {QStringLiteral(".aac"), {QStringLiteral("audio/x-aac")}},
    {QStringLiteral(".avi"), {QStringLiteral("video/x-msvideo")}},
    {QStringLiteral(".avif"), {QStringLiteral("image/avif")}},
    {QStringLiteral(".bmp"), {QStringLiteral("image/bmp")}},
    {QStringLiteral(".flv"), {QStringLiteral("video/x-flv")}},
    {QStringLiteral(".gif"), {QStringLiteral("image/gif")}},
    {QStringLiteral(".ico"), {QStringLiteral("image/x-icon")}},
    {QStringLiteral(".jpe"), {QStringLiteral("image/jpg"), QStringLiteral("image/jpeg")}},
    {QStringLiteral(".jpeg"), {QStringLiteral("image/jpg"), QStringLiteral("image/jpeg")}},
    {QStringLiteral(".jpg"), {QStringLiteral("image/jpg"), QStringLiteral("image/jpeg")}},
    {QStringLiteral(".m1v"), {QStringLiteral("video/mpeg")}},
    {QStringLiteral(".m2a"), {QStringLiteral("audio/mpeg")}},
    {QStringLiteral(".m2v"), {QStringLiteral("video/mpeg")}},
    {QStringLiteral(".m3a"), {QStringLiteral("audio/mpeg")}},
    {QStringLiteral(".mid"), {QStringLiteral("audio/midi")}},
    {QStringLiteral(".midi"), {QStringLiteral("audio/midi")}},
    {QStringLiteral(".mk3d"), {QStringLiteral("video/x-matroska")}},
    {QStringLiteral(".mks"), {QStringLiteral("video/x-matroska")}},
    {QStringLiteral(".mkv"), {QStringLiteral("video/x-matroska")}},
    {QStringLiteral(".mov"), {QStringLiteral("video/quicktime")}},
    {QStringLiteral(".movie"), {QStringLiteral("video/x-sgi-movie")}},
    {QStringLiteral(".mp2"), {QStringLiteral("audio/mpeg")}},
    {QStringLiteral(".mp2a"), {QStringLiteral("audio/mpeg")}},
    {QStringLiteral(".mp3"), {QStringLiteral("audio/mpeg")}},
    {QStringLiteral(".mp4"), {QStringLiteral("video/mp4")}},
    {QStringLiteral(".mp4a"), {QStringLiteral("audio/mp4")}},
    {QStringLiteral(".mp4v"), {QStringLiteral("video/mp4")}},
    {QStringLiteral(".mpe"), {QStringLiteral("video/mpeg")}},
    {QStringLiteral(".mpeg"), {QStringLiteral("video/mpeg")}},
    {QStringLiteral(".mpg"), {QStringLiteral("video/mpeg")}},
    {QStringLiteral(".mpg4"), {QStringLiteral("video/mp4")}},
    {QStringLiteral(".mpga"), {QStringLiteral("audio/mpeg")}},
    {QStringLiteral(".oga"), {QStringLiteral("audio/ogg")}},
    {QStringLiteral(".ogg"), {QStringLiteral("audio/ogg")}},
    {QStringLiteral(".opus"), {QStringLiteral("audio/opus")}},
    {QStringLiteral(".ogv"), {QStringLiteral("video/ogg")}},
    {QStringLiteral(".otf"), {QStringLiteral("font/otf")}},
    {QStringLiteral(".pdf"), {QStringLiteral("application/pdf")}},
    {QStringLiteral(".png"), {QStringLiteral("image/png")}},
    {QStringLiteral(".psd"), {QStringLiteral("image/vnd.adobe.photoshop")}},
    {QStringLiteral(".qt"), {QStringLiteral("video/quicktime")}},
    {QStringLiteral(".spx"), {QStringLiteral("audio/ogg")}},
    {QStringLiteral(".svg"), {QStringLiteral("image/svg+xml")}},
    {QStringLiteral(".tga"), {QStringLiteral("image/x-tga")}},
    {QStringLiteral(".tif"), {QStringLiteral("image/tiff")}},
    {QStringLiteral(".tiff"), {QStringLiteral("image/tiff")}},
    {QStringLiteral(".ttf"), {QStringLiteral("font/ttf")}},
    {QStringLiteral(".wasm"), {QStringLiteral("application/wasm")}},
    {QStringLiteral(".wav"), {QStringLiteral("audio/x-wav")}},
    {QStringLiteral(".webm"), {QStringLiteral("video/webm")}},
    {QStringLiteral(".webp"), {QStringLiteral("image/webp")}},
    {QStringLiteral(".wma"), {QStringLiteral("audio/x-ms-wma")}},
    {QStringLiteral(".wmv"), {QStringLiteral("video/x-ms-wmv")}},
    {QStringLiteral(".woff"), {QStringLiteral("application/font-woff")}},
    {QStringLiteral(".woff2"), {QStringLiteral("font/woff2")}},
};

} // namespace

inline std::optional<QString> getMediaMime(const QString &path);

inline std::optional<QString> getMediaOrTextMime(const QString &path)
{
    const QString ext = foundation::path::extname(path);
    const auto textMime = mapExtToTextMimes.find(ext.toLower());
    if (textMime != mapExtToTextMimes.end())
    {
        return textMime->second;
    }
    else
    {
        return getMediaMime(path);
    }
}

inline std::optional<QString> getMediaMime(const QString &path)
{
    const QString ext = foundation::path::extname(path);
    const auto mimeType = mapExtToMediaMimes.find(ext.toLower());
    if (mimeType == mapExtToMediaMimes.end())
    {
        return std::nullopt;
    }
    return mimeType->second.front();
}

inline std::optional<QString> getExtensionForMimeType(const QString &mimeType)
{
    for (const auto &entry : mapExtToTextMimes)
    {
        if (entry.second == mimeType)
        {
            return entry.first;
        }
    }
    for (const auto &entry : mapExtToMediaMimes)
    {
        if (entry.second.contains(mimeType))
        {
            return entry.first;
        }
    }

    return std::nullopt;
}

inline const QRegularExpression _simplePattern(QStringLiteral("^(.+)\\/(.+?)(;.+)?$"));

inline QString normalizeMimeType(const QString &mimeType);
inline std::optional<QString> normalizeMimeType(const QString &mimeType, bool strict);

inline QString normalizeMimeType(const QString &mimeType)
{
    const QRegularExpressionMatch match = _simplePattern.match(mimeType);
    if (!match.hasMatch())
    {
        return mimeType;
    }
    // https://datatracker.ietf.org/doc/html/rfc2045#section-5.1
    // media and subtype must ALWAYS be lowercase, parameter not
    return match.captured(1).toLower() + QStringLiteral("/") + match.captured(2).toLower() + match.captured(3);
}

inline std::optional<QString> normalizeMimeType(const QString &mimeType, bool strict)
{
    const QRegularExpressionMatch match = _simplePattern.match(mimeType);
    if (!match.hasMatch())
    {
        return strict ? std::optional<QString>() : std::optional<QString>(mimeType);
    }
    // https://datatracker.ietf.org/doc/html/rfc2045#section-5.1
    // media and subtype must ALWAYS be lowercase, parameter not
    return match.captured(1).toLower() + QStringLiteral("/") + match.captured(2).toLower() + match.captured(3);
}

/**
 * Whether the provided mime type is a text stream like `stdout`, `stderr`.
 */
inline bool isTextStreamMime(const QString &mimeType)
{
    const QStringList textStreamMimes{QStringLiteral("application/vnd.code.notebook.stdout"),
                                      QStringLiteral("application/vnd.code.notebook.stderr")};
    return textStreamMimes.contains(mimeType);
}

} // namespace nextpilot::plotscope::base
