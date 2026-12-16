#pragma once

// 对位 VSCode `src/vs/base/common/zip.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 承载 `createZip`（zip.ts:24），以及文件内的 `crcTable` 与 `crc32`。
//
// 语言映射：
//   - 基准入参是匿名结构 `{ readonly path: string; readonly contents: VSBuffer }[]`，C++ 需要具名
//     类型而基准没有该名字，此处用 `std::vector<std::pair<QString, VSBuffer>>`（first=path、
//     second=contents）承载。
//   - `crcTable` 的 `Lazy(() => Uint32Array...)` 用 lazy.h 的 `Lazy<std::array<quint32, 256>>` 承载，
//     表体按基准同式（多项式 0xedb88320）逐项生成。
//   - 基准 `throw new Error(...)` 落成 `std::runtime_error`；错误文案与基准逐字一致。
//   - ZIP64 不支持、条目数上限 `0xffff`、总长上限 `0xffffffff`、路径相对性与去重规则均按基准保留。

#include "base/common/buffer.h"
#include "base/common/lazy.h"

#include <QDateTime>
#include <QSet>
#include <QString>
#include <QStringList>

#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

namespace {

inline Lazy<std::array<quint32, 256>> crcTable([] {
    std::array<quint32, 256> table{};
    for (int index = 0; index < 256; index++)
    {
        quint32 value = static_cast<quint32>(index);
        for (int bit = 0; bit < 8; bit++)
        {
            value = (value & 1) ? (0xedb88320u ^ (value >> 1)) : (value >> 1);
        }
        table[static_cast<size_t>(index)] = value;
    }
    return table;
});

inline quint32 crc32(const VSBuffer &contents)
{
    const std::array<quint32, 256> &table = crcTable.value();
    quint32 crc = 0xffffffffu;
    for (const char byte : contents.buffer)
    {
        crc = table[(crc ^ static_cast<quint32>(static_cast<quint8>(byte))) & 0xff] ^ (crc >> 8);
    }
    return (crc ^ 0xffffffffu);
}

} // namespace

/** Creates an uncompressed ZIP for in-memory files, without requiring Node.js. ZIP64 is not supported. */
inline VSBuffer createZip(const std::vector<std::pair<QString, VSBuffer>> &files)
{
    if (files.size() >= 0xffff)
    {
        throw std::runtime_error("Too many files for a ZIP archive without ZIP64 support.");
    }

    QSet<QString> paths;
    qint64 totalLength = 22;
    std::vector<std::pair<VSBuffer, VSBuffer>> entries;
    entries.reserve(files.size());
    for (const auto &file : files)
    {
        const QString &path = file.first;
        const VSBuffer &contents = file.second;
        const QStringList segments = path.split(QLatin1Char('/'));
        bool invalidSegment = false;
        for (const QString &segment : segments)
        {
            if (segment.isEmpty() || segment == QStringLiteral(".") || segment == QStringLiteral(".."))
            {
                invalidSegment = true;
                break;
            }
        }
        if (path.contains(QLatin1Char('\\')) || path.contains(QLatin1Char(':')) || path.contains(QChar(0)) ||
            invalidSegment)
        {
            throw std::runtime_error("ZIP entries must have relative file paths.");
        }
        if (paths.contains(path))
        {
            throw std::runtime_error("ZIP entries must have unique paths.");
        }
        paths.insert(path);
        const VSBuffer name = VSBuffer::fromString(path);
        if (name.byteLength > 0xffff)
        {
            throw std::runtime_error("ZIP entry path is too long.");
        }
        totalLength += 30 + 46 + 2 * name.byteLength + contents.byteLength;
        if (totalLength >= 0xffffffffLL)
        {
            throw std::runtime_error("ZIP archive is too large without ZIP64 support.");
        }
        entries.emplace_back(name, contents);
    }

    const QDateTime now = QDateTime::currentDateTime();
    const int year = std::max(1980, std::min(2107, now.date().year()));
    const quint16 modifiedDate =
        static_cast<quint16>(((year - 1980) << 9) | ((now.date().month()) << 5) | now.date().day());
    const quint16 modifiedTime =
        static_cast<quint16>((now.time().hour() << 11) | (now.time().minute() << 5) | (now.time().second() >> 1));
    std::vector<VSBuffer> localFiles;
    std::vector<VSBuffer> centralDirectory;
    quint32 offset = 0;
    quint32 centralDirectoryLength = 0;
    for (const auto &entry : entries)
    {
        const VSBuffer &name = entry.first;
        const VSBuffer &contents = entry.second;
        VSBuffer header = VSBuffer::wrap(QByteArray(30, '\0'));
        header.writeUInt32LE(0x04034b50u, 0);
        writeUInt16LE(header.buffer, 20, 4);
        writeUInt16LE(header.buffer, 0x0800, 6); // UTF-8 filenames.
        writeUInt16LE(header.buffer, modifiedTime, 10);
        writeUInt16LE(header.buffer, modifiedDate, 12);
        header.writeUInt32LE(crc32(contents), 14);
        header.writeUInt32LE(static_cast<quint32>(contents.byteLength), 18);
        header.writeUInt32LE(static_cast<quint32>(contents.byteLength), 22);
        writeUInt16LE(header.buffer, static_cast<quint16>(name.byteLength), 26);
        localFiles.push_back(header);
        localFiles.push_back(name);
        localFiles.push_back(contents);

        VSBuffer centralHeader = VSBuffer::wrap(QByteArray(46, '\0'));
        centralHeader.writeUInt32LE(0x02014b50u, 0);
        writeUInt16LE(centralHeader.buffer, 20, 4);
        centralHeader.set(header.slice(4, 28), 6);
        centralHeader.writeUInt32LE(offset, 42);
        centralDirectory.push_back(centralHeader);
        centralDirectory.push_back(name);
        centralDirectoryLength += static_cast<quint32>(centralHeader.byteLength + name.byteLength);
        offset += static_cast<quint32>(header.byteLength + name.byteLength + contents.byteLength);
    }

    VSBuffer end = VSBuffer::wrap(QByteArray(22, '\0'));
    end.writeUInt32LE(0x06054b50u, 0);
    writeUInt16LE(end.buffer, static_cast<quint16>(files.size()), 8);
    writeUInt16LE(end.buffer, static_cast<quint16>(files.size()), 10);
    end.writeUInt32LE(centralDirectoryLength, 12);
    end.writeUInt32LE(offset, 16);
    std::vector<VSBuffer> all;
    all.reserve(localFiles.size() + centralDirectory.size() + 1);
    all.insert(all.end(), localFiles.begin(), localFiles.end());
    all.insert(all.end(), centralDirectory.begin(), centralDirectory.end());
    all.push_back(end);
    return VSBuffer::concat(all, static_cast<int>(totalLength));
}

} // namespace nextpilot::plotscope::base
