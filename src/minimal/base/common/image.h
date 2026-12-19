#pragma once

// 对位 VSCode `src/vs/base/common/image.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `IImageDimensions`（:9）、`detectImageMimeType`（:19）、`readImageDimensions`（:38），
// 以及模块私有的 `readJpegDimensions`（:66）、`readPngDimensions`（:113）、
// `readGifDimensions`（:128）、`readWebPDimensions`（:137）。
//
// 语言映射：
//   - `Uint8Array` → `QByteArray`（与 buffer.h 的承载口径一致）；字节取值一律按 `quint8` 解出，
//     避免 `QByteArray::operator[]` 的 char 符号性把 0xFF 读成 -1。
//   - `number | undefined` 返回 → `std::optional`；`IImageDimensions` 的 readonly 字段按普通成员承载。
//   - 基准的 `bytes[i] << 24 | ...` 组合取值按 `quint32` 运算后再截取，语义与 JS 的 32 位位运算一致。

#include "base/common/buffer.h"

#include <QByteArray>
#include <QString>

#include <optional>

namespace nextpilot::plotscope::base {

// 对位 image.ts:9 IImageDimensions。
struct IImageDimensions
{
    int width = 0;
    int height = 0;
};

namespace {

// 按无符号字节取值（对位 `bytes[i]`）。
inline quint8 byteAt(const QByteArray &bytes, int index) { return static_cast<quint8>(bytes.at(index)); }

// 对位 image.ts:73 readJpegDimensions。
std::optional<IImageDimensions> readJpegDimensions(const QByteArray &bytes)
{
    int i = 2;
    while (i < bytes.size() - 9)
    {
        // 跳过 marker 前的填充字节 0xFF
        while (i < bytes.size() && byteAt(bytes, i) == 0xFF)
        {
            i++;
        }
        if (i >= bytes.size())
        {
            return std::nullopt;
        }
        const quint8 marker = byteAt(bytes, i);
        i++;
        // 无长度字段的独立 marker
        if (marker == 0xD8 || marker == 0xD9 || marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7))
        {
            continue;
        }
        if (i + 1 >= bytes.size())
        {
            return std::nullopt;
        }
        const int segLength = (byteAt(bytes, i) << 8) | byteAt(bytes, i + 1);
        // 2 字节长度字段含自身，小于 2 即损坏
        if (segLength < 2)
        {
            return std::nullopt;
        }
        // SOFn（0xC0..0xCF）携带帧尺寸，DHT(0xC4) / JPG(0xC8) / DAC(0xCC) 除外
        if (marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC)
        {
            if (i + 6 >= bytes.size())
            {
                return std::nullopt;
            }
            const int height = (byteAt(bytes, i + 3) << 8) | byteAt(bytes, i + 4);
            const int width = (byteAt(bytes, i + 5) << 8) | byteAt(bytes, i + 6);
            return IImageDimensions{width, height};
        }
        i += segLength;
    }
    return std::nullopt;
}

// 对位 image.ts:113 readPngDimensions。
std::optional<IImageDimensions> readPngDimensions(const QByteArray &bytes)
{
    // IHDR 紧跟在 8 字节签名后：4 字节长度、4 字节类型 "IHDR"，随后大端宽高
    if (bytes.size() < 24 || byteAt(bytes, 12) != 0x49 || byteAt(bytes, 13) != 0x48 || byteAt(bytes, 14) != 0x44 ||
        byteAt(bytes, 15) != 0x52)
    {
        return std::nullopt;
    }
    const quint32 width = (static_cast<quint32>(byteAt(bytes, 16)) << 24) |
                          (static_cast<quint32>(byteAt(bytes, 17)) << 16) |
                          (static_cast<quint32>(byteAt(bytes, 18)) << 8) | static_cast<quint32>(byteAt(bytes, 19));
    const quint32 height = (static_cast<quint32>(byteAt(bytes, 20)) << 24) |
                           (static_cast<quint32>(byteAt(bytes, 21)) << 16) |
                           (static_cast<quint32>(byteAt(bytes, 22)) << 8) | static_cast<quint32>(byteAt(bytes, 23));
    return IImageDimensions{static_cast<int>(width), static_cast<int>(height)};
}

// 对位 image.ts:123 readGifDimensions。
std::optional<IImageDimensions> readGifDimensions(const QByteArray &bytes)
{
    // 逻辑屏幕宽高在 6..9 字节，小端
    if (bytes.size() < 10)
    {
        return std::nullopt;
    }
    const int width = byteAt(bytes, 6) | (byteAt(bytes, 7) << 8);
    const int height = byteAt(bytes, 8) | (byteAt(bytes, 9) << 8);
    return IImageDimensions{width, height};
}

// 对位 image.ts:133 readWebPDimensions。
std::optional<IImageDimensions> readWebPDimensions(const QByteArray &bytes)
{
    // 12..15 字节的 chunk 头区分 WebP 变体
    if (bytes.size() < 30)
    {
        return std::nullopt;
    }
    // RIFF chunk 载荷长度在 16..19 字节（小端），必须足以容纳各变体读取的字节且不越过缓冲区
    const quint32 chunkSize = static_cast<quint32>(byteAt(bytes, 16)) | (static_cast<quint32>(byteAt(bytes, 17)) << 8) |
                              (static_cast<quint32>(byteAt(bytes, 18)) << 16) |
                              (static_cast<quint32>(byteAt(bytes, 19)) << 24);
    if (chunkSize > static_cast<quint32>(bytes.size() - 20))
    {
        return std::nullopt;
    }
    // VP8（有损，"VP8 " 带尾随空格）：帧标签占 23..25，必须是 3 字节起始码 0x9D 0x01 0x2A
    if (byteAt(bytes, 12) == 0x56 && byteAt(bytes, 13) == 0x50 && byteAt(bytes, 14) == 0x38 &&
        byteAt(bytes, 15) == 0x20)
    {
        if (chunkSize < 10 || byteAt(bytes, 23) != 0x9D || byteAt(bytes, 24) != 0x01 || byteAt(bytes, 25) != 0x2A)
        {
            return std::nullopt;
        }
        const int width = (byteAt(bytes, 26) | (byteAt(bytes, 27) << 8)) & 0x3FFF;
        const int height = (byteAt(bytes, 28) | (byteAt(bytes, 29) << 8)) & 0x3FFF;
        return IImageDimensions{width, height};
    }
    // VP8L（无损）：码流从第 21 字节开始（0x2F 签名之后）。宽-1 占 0..13 位、高-1 占 14..27 位，小端
    if (byteAt(bytes, 12) == 0x56 && byteAt(bytes, 13) == 0x50 && byteAt(bytes, 14) == 0x38 &&
        byteAt(bytes, 15) == 0x4C)
    {
        if (chunkSize < 5 || byteAt(bytes, 20) != 0x2F)
        {
            return std::nullopt;
        }
        const int width = ((byteAt(bytes, 21) | (byteAt(bytes, 22) << 8)) & 0x3FFF) + 1;
        const int height =
            (((byteAt(bytes, 22) >> 6) | (byteAt(bytes, 23) << 2) | ((byteAt(bytes, 24) & 0x0F) << 10)) & 0x3FFF) + 1;
        return IImageDimensions{width, height};
    }
    // VP8X（扩展）
    if (byteAt(bytes, 12) == 0x56 && byteAt(bytes, 13) == 0x50 && byteAt(bytes, 14) == 0x38 &&
        byteAt(bytes, 15) == 0x58)
    {
        if (chunkSize < 10)
        {
            return std::nullopt;
        }
        const int width = ((byteAt(bytes, 24) | (byteAt(bytes, 25) << 8) | (byteAt(bytes, 26) << 16)) & 0xFFFFFF) + 1;
        const int height = ((byteAt(bytes, 27) | (byteAt(bytes, 28) << 8) | (byteAt(bytes, 29) << 16)) & 0xFFFFFF) + 1;
        return IImageDimensions{width, height};
    }
    return std::nullopt;
}

} // namespace

// 对位 image.ts:19 detectImageMimeType(bytes)：按 magic number 判定 JPEG / PNG / GIF / WebP。
inline std::optional<QString> detectImageMimeType(const QByteArray &bytes)
{
    if (bytes.size() >= 3 && byteAt(bytes, 0) == 0xFF && byteAt(bytes, 1) == 0xD8 && byteAt(bytes, 2) == 0xFF)
    {
        return QStringLiteral("image/jpeg");
    }
    if (bytes.size() >= 8 && byteAt(bytes, 0) == 0x89 && byteAt(bytes, 1) == 0x50 && byteAt(bytes, 2) == 0x4E &&
        byteAt(bytes, 3) == 0x47 && byteAt(bytes, 4) == 0x0D && byteAt(bytes, 5) == 0x0A && byteAt(bytes, 6) == 0x1A &&
        byteAt(bytes, 7) == 0x0A)
    {
        return QStringLiteral("image/png");
    }
    if (bytes.size() >= 6 && byteAt(bytes, 0) == 0x47 && byteAt(bytes, 1) == 0x49 && byteAt(bytes, 2) == 0x46 &&
        byteAt(bytes, 3) == 0x38 && (byteAt(bytes, 4) == 0x37 || byteAt(bytes, 4) == 0x39) && byteAt(bytes, 5) == 0x61)
    {
        return QStringLiteral("image/gif");
    }
    if (bytes.size() >= 12 && byteAt(bytes, 0) == 0x52 && byteAt(bytes, 1) == 0x49 && byteAt(bytes, 2) == 0x46 &&
        byteAt(bytes, 3) == 0x46 && byteAt(bytes, 8) == 0x57 && byteAt(bytes, 9) == 0x45 && byteAt(bytes, 10) == 0x42 &&
        byteAt(bytes, 11) == 0x50)
    {
        return QStringLiteral("image/webp");
    }
    return std::nullopt;
}

// 对位 image.ts:46 readImageDimensions(buffer)：按 magic number 判定格式后解析像素尺寸。
inline std::optional<IImageDimensions> readImageDimensions(const VSBuffer &buffer)
{
    const QByteArray &bytes = buffer.buffer;
    if (bytes.size() < 12)
    {
        return std::nullopt;
    }
    // JPEG: FF D8
    if (byteAt(bytes, 0) == 0xFF && byteAt(bytes, 1) == 0xD8)
    {
        return readJpegDimensions(bytes);
    }
    // PNG: 89 50 4E 47 0D 0A 1A 0A
    if (byteAt(bytes, 0) == 0x89 && byteAt(bytes, 1) == 0x50 && byteAt(bytes, 2) == 0x4E && byteAt(bytes, 3) == 0x47 &&
        byteAt(bytes, 4) == 0x0D && byteAt(bytes, 5) == 0x0A && byteAt(bytes, 6) == 0x1A && byteAt(bytes, 7) == 0x0A)
    {
        return readPngDimensions(bytes);
    }
    // GIF: "GIF87a" 或 "GIF89a"
    if (byteAt(bytes, 0) == 0x47 && byteAt(bytes, 1) == 0x49 && byteAt(bytes, 2) == 0x46 && byteAt(bytes, 3) == 0x38 &&
        (byteAt(bytes, 4) == 0x37 || byteAt(bytes, 4) == 0x39) && byteAt(bytes, 5) == 0x61)
    {
        return readGifDimensions(bytes);
    }
    // WebP: "RIFF" <size> "WEBP"
    if (byteAt(bytes, 0) == 0x52 && byteAt(bytes, 1) == 0x49 && byteAt(bytes, 2) == 0x46 && byteAt(bytes, 3) == 0x46 &&
        byteAt(bytes, 8) == 0x57 && byteAt(bytes, 9) == 0x45 && byteAt(bytes, 10) == 0x42 && byteAt(bytes, 11) == 0x50)
    {
        return readWebPDimensions(bytes);
    }
    return std::nullopt;
}

} // namespace nextpilot::plotscope::base
