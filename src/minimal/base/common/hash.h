// 对位基准 1.148.0 src/vs/base/common/hash.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/assert.h"
#include "base/common/strings.h"

#include <QString>
#include <QtEndian>

#include <algorithm>
#include <array>
#include <cstdint>

namespace nextpilot::plotscope::foundation {
namespace hash {

// 对位 hash.ts:44 numberHash(val, initialHashVal)：hashVal * 31 + val，保持 int32。
// 基准的 `| 0` 是截断到 int32；C++ 以无符号运算承载同一截断，避免有符号溢出。
inline int numberHash(int val, int initialHashVal)
{
    const unsigned int acc = (static_cast<unsigned int>(initialHashVal) << 5) -
                             static_cast<unsigned int>(initialHashVal) + static_cast<unsigned int>(val);
    return static_cast<int>(acc);
}

// 对位 hash.ts:48 booleanHash(b, initialHashVal)。
inline int booleanHash(bool b, int initialHashVal) { return numberHash(b ? 433 : 863, initialHashVal); }

// 对位 hash.ts:52 stringHash(s, hashVal)。
inline int stringHash(const QString &s, int hashVal)
{
    hashVal = numberHash(149417, hashVal);
    for (int i = 0, length = s.size(); i < length; i++)
    {
        hashVal = numberHash(s.at(i).unicode(), hashVal);
    }
    return hashVal;
}

// 对位 hash.ts:63 isStringInSample(value, samplePercentage)：字符串是否落在稳定的百分比抽样里。
inline bool isStringInSample(const QString &value, int samplePercentage)
{
    (assert)(samplePercentage >= 0 && samplePercentage <= 100,
             QStringLiteral("samplePercentage must be an integer between 0 and 100"));
    return static_cast<uint32_t>(stringHash(value, 0)) % 100u < static_cast<uint32_t>(samplePercentage);
}

// 对位 hash.ts:69 ConstantStringHash：把 stringHash 对固定串的仿射变换预计算成乘数 + 加数。
class ConstantStringHash
{
public:
    explicit ConstantStringHash(const QString &value)
    {
        int m = 31; // 计入 stringHash 的种子步
        for (int i = 0; i < value.size(); i++)
        {
            m = static_cast<int>(static_cast<unsigned int>(m) * 31u);
        }
        m_multiplier = m;
        m_addend = stringHash(value, 0);
    }

    // 对位 hash.ts:85 apply(hashVal)：等价于 stringHash(value, hashVal)，hashVal 为 int32。
    int apply(int hashVal) const
    {
        const unsigned int acc = static_cast<unsigned int>(hashVal) * static_cast<unsigned int>(m_multiplier) +
                                 static_cast<unsigned int>(m_addend);
        return static_cast<int>(acc);
    }

private:
    int m_multiplier;
    int m_addend;
};

// 对位 hash.ts:91 ARRAY_HASH_SEED / :94 OBJECT_HASH_SEED。
inline constexpr int ARRAY_HASH_SEED = 104579;
inline constexpr int OBJECT_HASH_SEED = 181387;

// 对位 hash.ts:18 hash(obj) 与 :22 doHash(obj, hashVal)。
// 基准按 typeof 分派；C++ 以重载承载同一分派（每个重载对应基准的一个分支）。
inline int doHash(std::nullptr_t, int hashVal) { return numberHash(349, hashVal); }
inline int doHash(const QString &obj, int hashVal) { return stringHash(obj, hashVal); }
inline int doHash(bool obj, int hashVal) { return booleanHash(obj, hashVal); }
inline int doHash(int obj, int hashVal) { return numberHash(obj, hashVal); }

inline int hash(const QString &obj) { return doHash(obj, 0); }
inline int hash(bool obj) { return doHash(obj, 0); }
inline int hash(int obj) { return doHash(obj, 0); }

// 对位 hash.ts:136 SHA1Constant。
namespace SHA1Constant {
enum : uint32_t
{
    BLOCK_SIZE = 64, // 512 / 8
    UNICODE_REPLACEMENT = 0xFFFD,
};
} // namespace SHA1Constant

// 对位 hash.ts:141 leftRotate(value, bits, totalBits)：左移 bits 位，右移的 delta 位按掩码取位。
inline uint32_t leftRotate(uint32_t value, int bits, int totalBits = 32)
{
    const int delta = totalBits - bits;

    // 低位 delta 位全零的掩码（基准 `~((1 << delta) - 1)`，JS 位运算固定 32 位）
    const uint32_t mask = ~((1u << delta) - 1u);

    return (value << bits) | ((mask & value) >> delta);
}

// 对位 hash.ts:152 toHexString(value, bitsize)：按 bitsize/4 位零填充的十六进制。
inline QString toHexString(uint32_t value, int bitsize = 32)
{
    return QString::number(value, 16).rightJustified(bitsize / 4, QLatin1Char('0'));
}

// 对位 hash.ts:167 StringSHA1：不额外分配的字符串 SHA-1。
class StringSHA1
{
public:
    StringSHA1() : _buffLen(0), _totalLen(0), _leftoverHighSurrogate(0), _finished(false) {}

    // 对位 hash.ts:192 update(str)。
    void update(const QString &str)
    {
        const int strLen = str.size();
        if (strLen == 0)
            return;

        auto &buff = _buff;
        int buffLen = _buffLen;
        uint32_t leftoverHighSurrogate = _leftoverHighSurrogate;
        uint32_t charCode;
        int offset;

        if (leftoverHighSurrogate != 0)
        {
            charCode = leftoverHighSurrogate;
            offset = -1;
            leftoverHighSurrogate = 0;
        }
        else
        {
            charCode = str.at(0).unicode();
            offset = 0;
        }

        while (true)
        {
            uint32_t codePoint = charCode;
            if (strings::isHighSurrogate(charCode))
            {
                if (offset + 1 < strLen)
                {
                    const uint32_t nextCharCode = str.at(offset + 1).unicode();
                    if (strings::isLowSurrogate(nextCharCode))
                    {
                        offset++;
                        codePoint = strings::computeCodePoint(charCode, nextCharCode);
                    }
                    else
                    {
                        // 非法代理对按替换字符处理
                        codePoint = SHA1Constant::UNICODE_REPLACEMENT;
                    }
                }
                else
                {
                    // 末字符是未配对的代理项，留到下一次 update
                    leftoverHighSurrogate = charCode;
                    break;
                }
            }
            else if (strings::isLowSurrogate(charCode))
            {
                // 非法代理项按替换字符处理
                codePoint = SHA1Constant::UNICODE_REPLACEMENT;
            }

            buffLen = _push(buff, buffLen, codePoint);
            offset++;
            if (offset < strLen)
                charCode = str.at(offset).unicode();
            else
                break;
        }

        _buffLen = buffLen;
        _leftoverHighSurrogate = leftoverHighSurrogate;
    }

    // 对位 hash.ts:278 digest()。
    QString digest()
    {
        if (!_finished)
        {
            _finished = true;
            if (_leftoverHighSurrogate)
            {
                // 非法代理项按替换字符处理
                _leftoverHighSurrogate = 0;
                _buffLen = _push(_buff, _buffLen, SHA1Constant::UNICODE_REPLACEMENT);
            }
            _totalLen += _buffLen;
            _wrapUp();
        }

        return toHexString(_h0) + toHexString(_h1) + toHexString(_h2) + toHexString(_h3) + toHexString(_h4);
    }

private:
    // 对位 hash.ts:168 _bigBlock32：80 * 4 = 320 字节，全部实例共享。
    inline static std::array<uint8_t, 320> _bigBlock32{};

    uint32_t _h0 = 0x67452301;
    uint32_t _h1 = 0xEFCDAB89;
    uint32_t _h2 = 0x98BADCFE;
    uint32_t _h3 = 0x10325476;
    uint32_t _h4 = 0xC3D2E1F0;

    std::array<uint8_t, SHA1Constant::BLOCK_SIZE + 3> _buff{}; // 预留 3 字节承接 UTF-8 跨块
    int _buffLen;
    int _totalLen;
    uint32_t _leftoverHighSurrogate;
    bool _finished;

    // 对位 hash.ts:248 _push(buff, buffLen, codePoint)：按 UTF-8 写入，满块即 step。
    int _push(std::array<uint8_t, SHA1Constant::BLOCK_SIZE + 3> &buff, int buffLen, uint32_t codePoint)
    {
        if (codePoint < 0x0080)
        {
            buff[static_cast<size_t>(buffLen++)] = static_cast<uint8_t>(codePoint);
        }
        else if (codePoint < 0x0800)
        {
            buff[static_cast<size_t>(buffLen++)] = static_cast<uint8_t>(0b11000000 | ((codePoint & 0x000007C0u) >> 6));
            buff[static_cast<size_t>(buffLen++)] = static_cast<uint8_t>(0b10000000 | (codePoint & 0x0000003Fu));
        }
        else if (codePoint < 0x10000)
        {
            buff[static_cast<size_t>(buffLen++)] = static_cast<uint8_t>(0b11100000 | ((codePoint & 0x0000F000u) >> 12));
            buff[static_cast<size_t>(buffLen++)] = static_cast<uint8_t>(0b10000000 | ((codePoint & 0x00000FC0u) >> 6));
            buff[static_cast<size_t>(buffLen++)] = static_cast<uint8_t>(0b10000000 | (codePoint & 0x0000003Fu));
        }
        else
        {
            buff[static_cast<size_t>(buffLen++)] = static_cast<uint8_t>(0b11110000 | ((codePoint & 0x001C0000u) >> 18));
            buff[static_cast<size_t>(buffLen++)] = static_cast<uint8_t>(0b10000000 | ((codePoint & 0x0003F000u) >> 12));
            buff[static_cast<size_t>(buffLen++)] = static_cast<uint8_t>(0b10000000 | ((codePoint & 0x00000FC0u) >> 6));
            buff[static_cast<size_t>(buffLen++)] = static_cast<uint8_t>(0b10000000 | (codePoint & 0x0000003Fu));
        }

        if (buffLen >= SHA1Constant::BLOCK_SIZE)
        {
            _step();
            buffLen -= SHA1Constant::BLOCK_SIZE;
            _totalLen += SHA1Constant::BLOCK_SIZE;
            // 留最后 3 字节：UTF-8 编码可能跨块
            buff[0] = buff[SHA1Constant::BLOCK_SIZE + 0];
            buff[1] = buff[SHA1Constant::BLOCK_SIZE + 1];
            buff[2] = buff[SHA1Constant::BLOCK_SIZE + 2];
        }

        return buffLen;
    }

    // 对位 hash.ts:293 _wrapUp()：补 0x80、补零、写 64 位长度。
    void _wrapUp()
    {
        _buff[static_cast<size_t>(_buffLen++)] = 0x80;
        std::fill(_buff.begin() + _buffLen, _buff.end(), 0);

        if (_buffLen > 56)
        {
            _step();
            _buff.fill(0);
        }

        const int64_t ml = 8 * static_cast<int64_t>(_totalLen);

        qToBigEndian<quint32>(static_cast<quint32>(ml / 4294967296LL), _buff.data() + 56);
        qToBigEndian<quint32>(static_cast<quint32>(ml % 4294967296LL), _buff.data() + 60);

        _step();
    }

    // 对位 hash.ts:311 _step()：一轮 80 步压缩。
    void _step()
    {
        auto &bigBlock32 = _bigBlock32;
        const uint8_t *data = _buff.data();

        for (int j = 0; j < 64 /* 16*4 */; j += 4)
        {
            qToBigEndian<quint32>(qFromBigEndian<quint32>(data + j), bigBlock32.data() + j);
        }

        for (int j = 64; j < 320 /* 80*4 */; j += 4)
        {
            const uint32_t value = qFromBigEndian<quint32>(bigBlock32.data() + j - 12) ^
                                   qFromBigEndian<quint32>(bigBlock32.data() + j - 32) ^
                                   qFromBigEndian<quint32>(bigBlock32.data() + j - 56) ^
                                   qFromBigEndian<quint32>(bigBlock32.data() + j - 64);
            qToBigEndian<quint32>(leftRotate(value, 1), bigBlock32.data() + j);
        }

        uint32_t a = _h0;
        uint32_t b = _h1;
        uint32_t c = _h2;
        uint32_t d = _h3;
        uint32_t e = _h4;

        for (int j = 0; j < 80; j++)
        {
            uint32_t f;
            uint32_t k;
            if (j < 20)
            {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999;
            }
            else if (j < 40)
            {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1;
            }
            else if (j < 60)
            {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDC;
            }
            else
            {
                f = b ^ c ^ d;
                k = 0xCA62C1D6;
            }

            const uint32_t temp = leftRotate(a, 5) + f + e + k + qFromBigEndian<quint32>(bigBlock32.data() + j * 4);
            e = d;
            d = c;
            c = leftRotate(b, 30);
            b = a;
            a = temp;
        }

        _h0 += a;
        _h1 += b;
        _h2 += c;
        _h3 += d;
        _h4 += e;
    }
};

// hash.ts:112 hashAsync 未承载：其入参包含 VSBuffer/ArrayBufferView（依赖 buffer.ts），
// 返回值为 Promise，本仓尚无异步承载约定；承载前须先补 buffer 组与该约定，不在此处用同步返回冒充。

} // namespace hash
} // namespace nextpilot::plotscope::foundation
