#pragma once

// 对位 VSCode `src/vs/base/common/media.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件搬两张候选表：
//   - `supportedVideoFormats`（media.ts:11-14）
//   - `supportedAudioFormats`（media.ts:16-22）
//
// 语言承载差异（如实标注）：基准每项是匿名对象 `{ mimeType, label, extension }`；
// C++ 无匿名结构类型，用 `std::tuple` 按同序承载三个字段
// （下标 0 = mimeType、1 = label、2 = extension），元素顺序与基准逐条一致。

#include <QString>

#include <tuple>
#include <vector>

namespace nextpilot::plotscope::base {

/**
 * Approved video codec/container candidates, ordered by recording preference.
 * Consumers must still query recording and playback support in the current runtime.
 */
inline const std::vector<std::tuple<QString, QString, QString>> supportedVideoFormats{
    {QStringLiteral("video/mp4;codecs=avc1.42001E"), QStringLiteral("MP4"), QStringLiteral("mp4")},
    {QStringLiteral("video/webm;codecs=vp8"), QStringLiteral("WebM"), QStringLiteral("webm")},
};

/** Approved audio codec/container candidates; availability must be checked at runtime. */
inline const std::vector<std::tuple<QString, QString, QString>> supportedAudioFormats{
    {QStringLiteral("audio/ogg;codecs=vorbis"), QStringLiteral("Ogg"), QStringLiteral("ogg")},
    {QStringLiteral("audio/webm;codecs=vorbis"), QStringLiteral("WebM"), QStringLiteral("webm")},
    {QStringLiteral("audio/flac"), QStringLiteral("FLAC"), QStringLiteral("flac")},
    {QStringLiteral("audio/mpeg"), QStringLiteral("MP3"), QStringLiteral("mp3")},
    {QStringLiteral("audio/wav;codecs=1"), QStringLiteral("WAV"), QStringLiteral("wav")},
};

} // namespace nextpilot::plotscope::base
