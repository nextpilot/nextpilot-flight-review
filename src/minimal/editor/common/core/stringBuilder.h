#pragma once

// 对位 VSCode src/vs/editor/common/core/stringBuilder.ts。
// C++ 承载：QString 本身即 UTF-16，基准 StringBuilder 的 Uint16Array 缓冲 + 分段
// _completedStrings 机制是 JS 字符串拼接的性能优化（stringBuilder.ts:56-146），
// Qt/QString 侧由 QString 原生缓冲承载——保留同名类与同名方法面，缓冲实现为
// std::u16string（16 位码元，与基准 Uint16Array 同语义）。
// 载体差异登记：
//   - getUTF16LE/BE_TextDecoder / getPlatformTextDecoder / decodeUTF16LE /
//     compatDecodeUTF16LE（stringBuilder.ts:46-54）为 DOM TextDecoder 与 BOM 兜底，
//     C++ 侧 decodeUTF16LE 以 QString::fromUtf16 直转（BOM 保留为 U+FEFF，不吞）。
//   - appendCharCode/appendASCIICharCode 的「缓冲满即 flush」分段策略等价保留
//     （flush 即 QString 追加，见 build()）。
//   - StringBuilder.constructor（:64）/ reset（:72）/ build（:77）/
//     appendCharCode（:108）/ appendASCIICharCode（:123）/ appendString（:131）

#include <QString>

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace nextpilot::plotscope::editor::core {

// 对位 StringBuilder（stringBuilder.ts:56）。
class StringBuilder
{
public:
    // 对位 constructor(capacity)（stringBuilder.ts:64）。
    explicit StringBuilder(int capacity) : _capacity(capacity | 0), _buffer(_capacity, u'\0') {}

    // 对位 reset()（stringBuilder.ts:72）。
    void reset()
    {
        _completedStrings.clear();
        _bufferLength = 0;
    }

    // 对位 build()（stringBuilder.ts:77）：有分段先 flush 再拼合。
    QString build()
    {
        if (!_completedStrings.empty())
        {
            _flushBuffer();
            QString result;
            for (const std::u16string &s : _completedStrings)
            {
                result += QString::fromStdU16String(s);
            }
            return result;
        }
        return _buildBuffer();
    }

    // 对位 appendCharCode(charCode)（stringBuilder.ts:108）：追加 <2^16 的码元。
    void appendCharCode(int charCode)
    {
        if (charCode < 0 || charCode > 0xFFFF)
        {
            throw std::out_of_range("charCode must be < 2^16");
        }
        const int remainingSpace = _capacity - _bufferLength;
        if (remainingSpace <= 1)
        {
            if (remainingSpace == 0 || isHighSurrogate(charCode))
            {
                _flushBuffer();
            }
        }
        _buffer[static_cast<size_t>(_bufferLength++)] = static_cast<char16_t>(charCode);
    }

    // 对位 appendASCIICharCode(charCode)（stringBuilder.ts:123）：追加 <2^8 的 ASCII 码元。
    void appendASCIICharCode(int charCode)
    {
        if (_bufferLength == _capacity)
        {
            _flushBuffer();
        }
        _buffer[static_cast<size_t>(_bufferLength++)] = static_cast<char16_t>(charCode);
    }

    // 对位 appendString(str)（stringBuilder.ts:131）：放不进剩余缓冲则整段入分段队列。
    void appendString(const QString &str)
    {
        const int strLen = str.size();
        if (_bufferLength + strLen >= _capacity)
        {
            _flushBuffer();
            _completedStrings.push_back(str.toStdU16String());
            return;
        }
        for (int i = 0; i < strLen; i++)
        {
            _buffer[static_cast<size_t>(_bufferLength++)] = static_cast<char16_t>(str.at(i).unicode());
        }
    }

    // 对位 decodeUTF16LE(source, offset, len)（stringBuilder.ts:34）。载体差异：基准
    // source 为字节缓冲（Uint8Array，offset 按字节），C++ 侧以 char16_t 数组承载
    // （offset 按码元）；BOM 不吞、原样保留（与基准 compatDecodeUTF16LE 路径一致）。
    static QString decodeUTF16LE(const char16_t *source, int offset, int len)
    {
        if (len > 0 && (source[offset] == u'\uFEFF' || source[offset] == u'\uFFFE'))
        {
            // UTF16 sometimes starts with a BOM — 与基准同款手动解码路径。
            std::u16string result;
            result.reserve(static_cast<size_t>(len));
            for (int i = 0; i < len; i++)
            {
                result.push_back(source[offset + i]);
            }
            return QString::fromStdU16String(result);
        }
        return QString::fromUtf16(source + offset, len);
    }

private:
    // 对位 _buildBuffer()（stringBuilder.ts:82）。
    QString _buildBuffer() const
    {
        if (_bufferLength == 0)
        {
            return QString();
        }
        return QString::fromUtf16(reinterpret_cast<const char16_t *>(_buffer.data()), _bufferLength);
    }

    // 对位 _flushBuffer()（stringBuilder.ts:92）。
    void _flushBuffer()
    {
        QString bufferString = _buildBuffer();
        _bufferLength = 0;
        _completedStrings.push_back(bufferString.toStdU16String());
    }

    // 对位 strings.isHighSurrogate（base/common/strings.ts）。
    static bool isHighSurrogate(int charCode) { return charCode >= 0xD800 && charCode <= 0xDBFF; }

    int _capacity = 0;
    std::u16string _buffer;
    int _bufferLength = 0;
    std::vector<std::u16string> _completedStrings;
};

} // namespace nextpilot::plotscope::editor::core
