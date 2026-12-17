#pragma once

// 对位 VSCode `src/vs/base/common/buffer.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 承载 `VSBuffer`（buffer.ts:35）、`binaryIndexOf`（:265）、`readUInt16LE`（:309）、
// `writeUInt16LE`（:316）、`readUInt32BE`（:322）、`writeUInt32BE`（:331）、`readUInt32LE`（:341）、
// `writeUInt32LE`（:350）、`readUInt8`（:360）、`writeUInt8`（:364）、`decodeBase64`（:424）、
// `encodeBase64`（:499）、`encodeHex`（:540）、`decodeHex`（:555），以及文件内的 `decodeHexChar`。
//
// 语言映射：
//   - `Uint8Array` 落成 `QByteArray`：`subarray` 对应 `mid`（同为写时复制的共享视图片段），
//     `readonly buffer` / `readonly byteLength` 由 `buffer` / `byteLength` 成员承载（C++ 无法把
//     成员声明成只读而不破坏可拷贝性，只读语义由注释表达）；`byteLength` 即 `buffer.size()`。
//   - 宿主没有 Node 的 `Buffer` 全局，`hasBuffer` 恒为 false：`alloc` 直接分配，`wrap` 零拷贝共享，
//     `fromString` 走 UTF-8 编码，`isNativeBuffer` 恒返回 false。
//   - 基准 `nodeBuffer` / `TextEncoder.encodeInto` / `Uint8Array.fromBase64` 三条运行时快速路径
//     都不可用，`fromString` / `toString` / `decodeBase64` / `encodeHex` 一律走基准里的通用分支
//     （算法与基准逐行一致）。
//   - `readUInt32BE` 等在基准用无符号 32 位运算（`>>> 0`），此处统一返回 `quint32`。
//   - 基准的静态方法 `VSBuffer.byteLength(source)` 与实例只读属性 `byteLength` 同名，C++ 不允许
//     同一类内静态函数与数据成员重名，故静态方法落成同名的命名空间函数 `byteLength(source)`
//     （名字仍是基准名，调用点从 `VSBuffer::byteLength(s)` 变为 `byteLength(s)`）。
//   - `VSBufferReadable` / `VSBufferReadableStream` / `VSBufferWriteableStream` /
//     `VSBufferReadableBufferedStream` 与 `readableToBuffer` 等流桥接函数依赖尚未承载的 `stream.ts`，
//     待 stream 落地后再接。

#include <QByteArray>
#include <QString>

#include <algorithm>
#include <array>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <vector>

namespace nextpilot::plotscope::base {

class VSBuffer;

inline int binaryIndexOf(const QByteArray &haystack, const QByteArray &needle, int offset = 0);
inline quint16 readUInt16LE(const QByteArray &source, int offset);
inline void writeUInt16LE(QByteArray &destination, quint16 value, int offset);
inline quint32 readUInt32BE(const QByteArray &source, int offset);
inline void writeUInt32BE(QByteArray &destination, quint32 value, int offset);
inline quint32 readUInt32LE(const QByteArray &source, int offset);
inline void writeUInt32LE(QByteArray &destination, quint32 value, int offset);
inline quint8 readUInt8(const QByteArray &source, int offset);
inline int byteLength(const QString &source);
inline void writeUInt8(QByteArray &destination, quint8 value, int offset);

class VSBuffer
{
public:
    /**
     * 对位 buffer.ts:41 `VSBuffer.alloc(byteLength)`。
     */
    static VSBuffer alloc(int byteLength);

    /**
     * 对位 buffer.ts:54 `VSBuffer.wrap(actual)`：以共享方式包装既有字节容器。
     */
    static VSBuffer wrap(const QByteArray &actual);

    /**
     * 对位 buffer.ts:67 `VSBuffer.fromString(source, options)`：UTF-8 编码。
     */
    static VSBuffer fromString(const QString &source);

    /**
     * 对位 buffer.ts:101 `VSBuffer.fromByteArray(source)`。
     */
    static VSBuffer fromByteArray(const std::vector<int> &source);

    /**
     * 对位 buffer.ts:113 `VSBuffer.concat(buffers, totalLength)`。
     */
    static VSBuffer concat(const std::vector<VSBuffer> &buffers, std::optional<int> totalLength = std::nullopt);

    static bool isNativeBuffer(const VSBuffer &buffer);

    // 基准 `readonly buffer: Uint8Array` / `readonly byteLength: number`：C++ 里只读语义由注释表达，
    // 成员保持可写以支持 `set`/`clone` 与容器拷贝。
    QByteArray buffer;
    int byteLength;

private:
    explicit VSBuffer(const QByteArray &buffer) : buffer(buffer), byteLength(buffer.size()) {}

public:
    VSBuffer(const VSBuffer &other) = default;
    VSBuffer &operator=(const VSBuffer &other) = default;

    /**
     * 对位 buffer.ts:177 `clone()`。
     */
    VSBuffer clone() const;

    QString toString() const;

    VSBuffer slice(std::optional<int> start = std::nullopt, std::optional<int> end = std::nullopt) const;

    void set(const VSBuffer &array, int offset = 0);
    void set(const QByteArray &array, int offset = 0);

    quint32 readUInt32BE(int offset) const;
    void writeUInt32BE(quint32 value, int offset);
    quint32 readUInt32LE(int offset) const;
    void writeUInt32LE(quint32 value, int offset);
    quint8 readUInt8(int offset) const;
    void writeUInt8(quint8 value, int offset);

    int indexOf(const VSBuffer &subarray, int offset = 0) const;
    int indexOf(const QByteArray &subarray, int offset = 0) const;

    bool equals(const VSBuffer &other) const;
};

/**
 * Like String.indexOf, but works on byte arrays.
 * Uses the boyer-moore-horspool algorithm to be reasonably speedy.
 */
inline int binaryIndexOf(const QByteArray &haystack, const QByteArray &needle, int offset)
{
    const int needleLen = needle.size();
    const int haystackLen = haystack.size();

    if (needleLen == 0)
    {
        return 0;
    }

    if (needleLen == 1)
    {
        return haystack.indexOf(needle.at(0), offset);
    }

    if (needleLen > haystackLen - offset)
    {
        return -1;
    }

    // find index of the subarray using boyer-moore-horspool algorithm
    std::array<quint8, 256> table{};
    table.fill(static_cast<quint8>(needleLen));
    for (int i = 0; i < needleLen; i++)
    {
        table[static_cast<quint8>(needle.at(i))] = static_cast<quint8>(needleLen - i - 1);
    }

    int i = offset + needleLen - 1;
    int j = i;
    int result = -1;

    while (i < haystackLen)
    {
        if (static_cast<quint8>(haystack.at(i)) == static_cast<quint8>(needle.at(j)))
        {
            if (j == 0)
            {
                result = i;
                break;
            }

            i--;
            j--;
        }
        else
        {
            i += std::max(needleLen - j, static_cast<int>(table[static_cast<quint8>(haystack.at(i))]));
            j = needleLen - 1;
        }
    }

    return result;
}

inline quint16 readUInt16LE(const QByteArray &source, int offset)
{
    return static_cast<quint16>((static_cast<quint16>(static_cast<quint8>(source.at(offset + 0))) << 0) |
                                (static_cast<quint16>(static_cast<quint8>(source.at(offset + 1))) << 8));
}

inline void writeUInt16LE(QByteArray &destination, quint16 value, int offset)
{
    destination[offset + 0] = static_cast<char>(value & 0xff);
    value = static_cast<quint16>(value >> 8);
    destination[offset + 1] = static_cast<char>(value & 0xff);
}

inline quint32 readUInt32BE(const QByteArray &source, int offset)
{
    return static_cast<quint32>((static_cast<quint32>(static_cast<quint8>(source.at(offset))) * 16777216u) +
                                (static_cast<quint32>(static_cast<quint8>(source.at(offset + 1))) << 16) +
                                (static_cast<quint32>(static_cast<quint8>(source.at(offset + 2))) << 8) +
                                (static_cast<quint32>(static_cast<quint8>(source.at(offset + 3)))));
}

inline void writeUInt32BE(QByteArray &destination, quint32 value, int offset)
{
    destination[offset + 3] = static_cast<char>(value & 0xff);
    value = value >> 8;
    destination[offset + 2] = static_cast<char>(value & 0xff);
    value = value >> 8;
    destination[offset + 1] = static_cast<char>(value & 0xff);
    value = value >> 8;
    destination[offset + 0] = static_cast<char>(value & 0xff);
}

inline quint32 readUInt32LE(const QByteArray &source, int offset)
{
    return static_cast<quint32>((static_cast<quint32>(static_cast<quint8>(source.at(offset + 0))) << 0) |
                                (static_cast<quint32>(static_cast<quint8>(source.at(offset + 1))) << 8) |
                                (static_cast<quint32>(static_cast<quint8>(source.at(offset + 2))) << 16) |
                                (static_cast<quint32>(static_cast<quint8>(source.at(offset + 3))) << 24));
}

inline void writeUInt32LE(QByteArray &destination, quint32 value, int offset)
{
    destination[offset + 0] = static_cast<char>(value & 0xff);
    value = value >> 8;
    destination[offset + 1] = static_cast<char>(value & 0xff);
    value = value >> 8;
    destination[offset + 2] = static_cast<char>(value & 0xff);
    value = value >> 8;
    destination[offset + 3] = static_cast<char>(value & 0xff);
}

inline quint8 readUInt8(const QByteArray &source, int offset) { return static_cast<quint8>(source.at(offset)); }

inline void writeUInt8(QByteArray &destination, quint8 value, int offset)
{
    destination[offset] = static_cast<char>(value);
}

inline VSBuffer VSBuffer::alloc(int byteLength) { return VSBuffer(QByteArray(byteLength, '\0')); }

inline VSBuffer VSBuffer::wrap(const QByteArray &actual) { return VSBuffer(actual); }

inline VSBuffer VSBuffer::fromString(const QString &source) { return VSBuffer(source.toUtf8()); }

inline VSBuffer VSBuffer::fromByteArray(const std::vector<int> &source)
{
    VSBuffer result = VSBuffer::alloc(static_cast<int>(source.size()));
    for (size_t i = 0; i < source.size(); i++)
    {
        result.buffer[static_cast<int>(i)] = static_cast<char>(source[i]);
    }
    return result;
}

inline VSBuffer VSBuffer::concat(const std::vector<VSBuffer> &buffers, std::optional<int> totalLength)
{
    if (!totalLength.has_value())
    {
        int sum = 0;
        for (const VSBuffer &element : buffers)
        {
            sum += element.byteLength;
        }
        totalLength = sum;
    }

    VSBuffer result = VSBuffer::alloc(*totalLength);
    int offset = 0;
    for (const VSBuffer &element : buffers)
    {
        result.set(element, offset);
        offset += element.byteLength;
    }

    return result;
}

inline bool VSBuffer::isNativeBuffer(const VSBuffer &)
{
    // 宿主没有 Node 的 Buffer 全局（基准 hasBuffer 为 false）。
    return false;
}

/**
 * Computes the UTF-8 byte length of `source` without allocating a backing buffer.
 */
inline int byteLength(const QString &source) { return source.toUtf8().size(); }

inline VSBuffer VSBuffer::clone() const { return VSBuffer(QByteArray(buffer)); }

inline QString VSBuffer::toString() const { return QString::fromUtf8(buffer); }

inline VSBuffer VSBuffer::slice(std::optional<int> start, std::optional<int> end) const
{
    // IMPORTANT: 用 QByteArray::mid 保持与基准 subarray 相同的共享视图语义（写时复制，不生成浅拷贝副本）。
    const int startIndex = start.has_value() ? *start : 0;
    if (!end.has_value())
    {
        return VSBuffer(buffer.mid(startIndex));
    }
    return VSBuffer(buffer.mid(startIndex, *end - startIndex));
}

inline void VSBuffer::set(const VSBuffer &array, int offset)
{
    memcpy(buffer.data() + offset, array.buffer.constData(), static_cast<size_t>(array.byteLength));
}

inline void VSBuffer::set(const QByteArray &array, int offset)
{
    memcpy(buffer.data() + offset, array.constData(), static_cast<size_t>(array.size()));
}

inline quint32 VSBuffer::readUInt32BE(int offset) const
{
    return nextpilot::plotscope::base::readUInt32BE(this->buffer, offset);
}

inline void VSBuffer::writeUInt32BE(quint32 value, int offset)
{
    nextpilot::plotscope::base::writeUInt32BE(this->buffer, value, offset);
}

inline quint32 VSBuffer::readUInt32LE(int offset) const
{
    return nextpilot::plotscope::base::readUInt32LE(this->buffer, offset);
}

inline void VSBuffer::writeUInt32LE(quint32 value, int offset)
{
    nextpilot::plotscope::base::writeUInt32LE(this->buffer, value, offset);
}

inline quint8 VSBuffer::readUInt8(int offset) const
{
    return nextpilot::plotscope::base::readUInt8(this->buffer, offset);
}

inline void VSBuffer::writeUInt8(quint8 value, int offset)
{
    nextpilot::plotscope::base::writeUInt8(this->buffer, value, offset);
}

inline int VSBuffer::indexOf(const VSBuffer &subarray, int offset) const
{
    return binaryIndexOf(buffer, subarray.buffer, offset);
}

inline int VSBuffer::indexOf(const QByteArray &subarray, int offset) const
{
    return binaryIndexOf(buffer, subarray, offset);
}

inline bool VSBuffer::equals(const VSBuffer &other) const
{
    if (this == &other)
    {
        return true;
    }

    if (byteLength != other.byteLength)
    {
        return false;
    }

    return buffer == other.buffer;
}

/** Decodes base64 to a byte array. URL-encoded and unpadded base64 is allowed. */
inline VSBuffer decodeBase64(const QString &encoded)
{
    int building = 0;
    int remainder = 0;
    int bufi = 0;

    // 基准 buffer.ts:424 `VSBuffer.alloc(encoded.length / 4 * 3)`：TS 是浮点乘除后取整，
    // 而 C++ 整数除法先除后乘在 len 非 4 倍数时会少算容量，故容量按 len*3/4 申请；
    // 末尾 `while (remainder > 0) append(0)` 的补位字节由下方 slice(0, unpadded) 裁掉，容量多留 3 字节。
    // 同时基准的 Uint8Array 越界写在 JS 中静默忽略、bufi 仍递增，C++ 的 write 显式判断承载同一语义。
    QByteArray buffer(static_cast<int>(static_cast<qint64>(encoded.length()) * 3 / 4) + 3, '\0');
    const auto append = [&buffer, &building, &remainder, &bufi](int value) {
        const auto write = [&buffer, &bufi](char byte) {
            if (bufi < buffer.size())
                buffer[bufi] = byte;
            bufi++;
        };
        switch (remainder)
        {
            case 3:
                write(static_cast<char>(building | value));
                remainder = 0;
                break;
            case 2:
                write(static_cast<char>(building | (value >> 2)));
                building = value << 6;
                remainder = 3;
                break;
            case 1:
                write(static_cast<char>(building | (value >> 4)));
                building = value << 4;
                remainder = 2;
                break;
            default: building = value << 2; remainder = 1;
        }
    };

    for (int i = 0; i < encoded.length(); i++)
    {
        const int code = encoded.at(i).unicode();
        // See https://datatracker.ietf.org/doc/html/rfc4648#section-4
        if (code >= 65 && code <= 90)
        {
            append(code - 65); // A-Z
        }
        else if (code >= 97 && code <= 122)
        {
            append(code - 97 + 26); // a-z
        }
        else if (code >= 48 && code <= 57)
        {
            append(code - 48 + 52); // 0-9
        }
        else if (code == 43 || code == 45)
        {
            append(62); // "+" or "-" for URLS
        }
        else if (code == 47 || code == 95)
        {
            append(63); // "/" or "_" for URLS
        }
        else if (code == 61)
        {
            break; // "="
        }
        else
        {
            throw std::runtime_error(QStringLiteral("Unexpected base64 character %1").arg(encoded.at(i)).toStdString());
        }
    }

    const int unpadded = bufi;
    while (remainder > 0)
    {
        append(0);
    }

    // slice 用于去掉填充导致的容量高估
    return VSBuffer::wrap(buffer).slice(0, unpadded);
}

/** Encodes a buffer to a base64 string. */
inline QString encodeBase64(const VSBuffer &buffer, bool padded = true, bool urlSafe = false)
{
    const QString base64Alphabet = QStringLiteral("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/");
    const QString base64UrlSafeAlphabet =
        QStringLiteral("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_");

    const QString &dictionary = urlSafe ? base64UrlSafeAlphabet : base64Alphabet;
    QString output;

    const int byteLength = buffer.byteLength;
    const int remainder = byteLength % 3;

    int i = 0;
    for (; i < byteLength - remainder; i += 3)
    {
        const int a = static_cast<quint8>(buffer.buffer.at(i + 0));
        const int b = static_cast<quint8>(buffer.buffer.at(i + 1));
        const int c = static_cast<quint8>(buffer.buffer.at(i + 2));

        output += dictionary.at(a >> 2);
        output += dictionary.at((a << 4 | b >> 4) & 0b111111);
        output += dictionary.at((b << 2 | c >> 6) & 0b111111);
        output += dictionary.at(c & 0b111111);
    }

    if (remainder == 1)
    {
        const int a = static_cast<quint8>(buffer.buffer.at(i + 0));
        output += dictionary.at(a >> 2);
        output += dictionary.at((a << 4) & 0b111111);
        if (padded)
        {
            output += QStringLiteral("==");
        }
    }
    else if (remainder == 2)
    {
        const int a = static_cast<quint8>(buffer.buffer.at(i + 0));
        const int b = static_cast<quint8>(buffer.buffer.at(i + 1));
        output += dictionary.at(a >> 2);
        output += dictionary.at((a << 4 | b >> 4) & 0b111111);
        output += dictionary.at((b << 2) & 0b111111);
        if (padded)
        {
            output += QStringLiteral("=");
        }
    }

    return output;
}

inline QString encodeHex(const VSBuffer &buffer)
{
    const QString hexChars = QStringLiteral("0123456789abcdef");

    QString result;
    for (int i = 0; i < buffer.buffer.length(); i++)
    {
        const int byte = static_cast<quint8>(buffer.buffer.at(i));
        result += hexChars.at(byte >> 4);
        result += hexChars.at(byte & 0x0f);
    }
    return result;
}

namespace {

inline int decodeHexChar(const QString &str, int position)
{
    const int s = str.at(position).unicode();
    if (s >= 48 && s <= 57)
    { // '0'-'9'
        return s - 48;
    }
    else if (s >= 97 && s <= 102)
    { // 'a'-'f'
        return s - 87;
    }
    else if (s >= 65 && s <= 70)
    { // 'A'-'F'
        return s - 55;
    }
    else
    {
        throw std::runtime_error(QStringLiteral("Invalid hex character at position %1").arg(position).toStdString());
    }
}

} // namespace

inline VSBuffer decodeHex(const QString &hex)
{
    if (hex.length() % 2 != 0)
    {
        throw std::runtime_error("Hex string must have an even length");
    }
    QByteArray out(hex.length() >> 1, '\0');
    // 基准 buffer.ts:566 写作 `out[i >> 1] = (decodeHexChar(hex, i++) << 4) | decodeHexChar(hex, i++)`；
    // TS 的求值顺序由规范保证（从左到右），而 C++ 同一表达式里两次 i++ 是未定义行为，
    // 极容易把高低半字节写反（实测 "616263" 解不回 "abc"），故按基准的顺序语义拆成两步。
    for (int i = 0; i < hex.length();)
    {
        const int outIndex = i >> 1;
        const int high = decodeHexChar(hex, i++);
        const int low = decodeHexChar(hex, i++);
        out[outIndex] = static_cast<char>((high << 4) | low);
    }
    return VSBuffer::wrap(out);
}

} // namespace nextpilot::plotscope::base
