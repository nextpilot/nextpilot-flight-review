// 对位基准 1.148.0 src/vs/base/common/naturalLanguage/korean.ts（逐成员移植）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::foundation::naturalLanguage {

namespace AsciiCode {
enum : uint32_t
{
    NUL = 0,
    A = 65,
    B = 66,
    C = 67,
    D = 68,
    E = 69,
    F = 70,
    G = 71,
    H = 72,
    I = 73,
    J = 74,
    K = 75,
    L = 76,
    M = 77,
    N = 78,
    O = 79,
    P = 80,
    Q = 81,
    R = 82,
    S = 83,
    T = 84,
    U = 85,
    V = 86,
    W = 87,
    X = 88,
    Y = 89,
    Z = 90,
    a = 97,
    b = 98,
    c = 99,
    d = 100,
    e = 101,
    f = 102,
    g = 103,
    h = 104,
    i = 105,
    j = 106,
    k = 107,
    l = 108,
    m = 109,
    n = 110,
    o = 111,
    p = 112,
    q = 113,
    r = 114,
    s = 115,
    t = 116,
    u = 117,
    v = 118,
    w = 119,
    x = 120,
    y = 121,
    z = 122,
};
} // namespace AsciiCode

// 对位 korean.ts:184 AsciiCodeCombo：多字母组合按 高位<<8 | 低位 预计算。
namespace AsciiCodeCombo {
enum : uint32_t
{
    fa = AsciiCode::a << 8 | AsciiCode::f,
    fg = AsciiCode::g << 8 | AsciiCode::f,
    fq = AsciiCode::q << 8 | AsciiCode::f,
    fr = AsciiCode::r << 8 | AsciiCode::f,
    ft = AsciiCode::t << 8 | AsciiCode::f,
    fv = AsciiCode::v << 8 | AsciiCode::f,
    fx = AsciiCode::x << 8 | AsciiCode::f,
    hk = AsciiCode::k << 8 | AsciiCode::h,
    hl = AsciiCode::l << 8 | AsciiCode::h,
    ho = AsciiCode::o << 8 | AsciiCode::h,
    ml = AsciiCode::l << 8 | AsciiCode::m,
    nj = AsciiCode::j << 8 | AsciiCode::n,
    nl = AsciiCode::l << 8 | AsciiCode::n,
    np = AsciiCode::p << 8 | AsciiCode::n,
    qt = AsciiCode::t << 8 | AsciiCode::q,
    rt = AsciiCode::t << 8 | AsciiCode::r,
    sg = AsciiCode::g << 8 | AsciiCode::s,
    sw = AsciiCode::w << 8 | AsciiCode::s,
};
} // namespace AsciiCodeCombo

// 对位 korean.ts:117 HangulRangeStartCode。
namespace HangulRangeStartCode {
enum : uint32_t
{
    InitialConsonant = 0x1100,
    Vowel = 0x1161,
    FinalConsonant = 0x11A8,
    CompatibilityJamo = 0x3131,
};
} // namespace HangulRangeStartCode

namespace Detail {

// 对位 korean.ts:24 codeBufferLength / :25 codeBuffer：模块级复用缓冲。
inline int codeBufferLength = 0;
inline std::array<uint32_t, 10> codeBuffer{};

// 对位 korean.ts:215 modernConsonants（Hangul Jamo 现代初声 U+1100..U+1112）。
inline const std::array<uint8_t, 19> modernConsonants{
    AsciiCode::r, AsciiCode::R, AsciiCode::s, AsciiCode::e, AsciiCode::E, AsciiCode::f, AsciiCode::a,
    AsciiCode::q, AsciiCode::Q, AsciiCode::t, AsciiCode::T, AsciiCode::d, AsciiCode::w, AsciiCode::W,
    AsciiCode::c, AsciiCode::z, AsciiCode::x, AsciiCode::v, AsciiCode::g,
};

// 对位 korean.ts:247 modernVowels（现代中声 U+1161..U+1175）。
inline const std::array<uint16_t, 21> modernVowels{
    AsciiCode::k, AsciiCode::o,       AsciiCode::i,       AsciiCode::O,       AsciiCode::j,       AsciiCode::p,
    AsciiCode::u, AsciiCode::P,       AsciiCode::h,       AsciiCodeCombo::hk, AsciiCodeCombo::ho, AsciiCodeCombo::hl,
    AsciiCode::y, AsciiCode::n,       AsciiCodeCombo::nj, AsciiCodeCombo::np, AsciiCodeCombo::nl, AsciiCode::b,
    AsciiCode::m, AsciiCodeCombo::ml, AsciiCode::l,
};

// 对位 korean.ts:282 modernFinalConsonants（现代终声 U+11A8..U+11C2）。
inline const std::array<uint16_t, 27> modernFinalConsonants{
    AsciiCode::r,       AsciiCode::R,       AsciiCodeCombo::rt, AsciiCode::s,       AsciiCodeCombo::sw,
    AsciiCodeCombo::sg, AsciiCode::e,       AsciiCode::f,       AsciiCodeCombo::fr, AsciiCodeCombo::fa,
    AsciiCodeCombo::fq, AsciiCodeCombo::ft, AsciiCodeCombo::fx, AsciiCodeCombo::fv, AsciiCodeCombo::fg,
    AsciiCode::a,       AsciiCode::q,       AsciiCodeCombo::qt, AsciiCode::t,       AsciiCode::T,
    AsciiCode::d,       AsciiCode::w,       AsciiCode::c,       AsciiCode::z,       AsciiCode::x,
    AsciiCode::v,       AsciiCode::g,
};

// 对位 korean.ts:329 compatibilityJamo（兼容 Jamo U+3131..U+3163；古音以 NUL 忽略）。
inline const std::array<uint16_t, 51> compatibilityJamo{
    AsciiCode::r,       AsciiCode::R,       AsciiCodeCombo::rt, AsciiCode::s,       AsciiCodeCombo::sw,
    AsciiCodeCombo::sg, AsciiCode::e,       AsciiCode::E,       AsciiCode::f,       AsciiCodeCombo::fr,
    AsciiCodeCombo::fa, AsciiCodeCombo::fq, AsciiCodeCombo::ft, AsciiCodeCombo::fx, AsciiCodeCombo::fv,
    AsciiCodeCombo::fg, AsciiCode::a,       AsciiCode::q,       AsciiCode::Q,       AsciiCodeCombo::qt,
    AsciiCode::t,       AsciiCode::T,       AsciiCode::d,       AsciiCode::w,       AsciiCode::W,
    AsciiCode::c,       AsciiCode::z,       AsciiCode::x,       AsciiCode::v,       AsciiCode::g,
    AsciiCode::k,       AsciiCode::o,       AsciiCode::i,       AsciiCode::O,       AsciiCode::j,
    AsciiCode::p,       AsciiCode::u,       AsciiCode::P,       AsciiCode::h,       AsciiCodeCombo::hk,
    AsciiCodeCombo::ho, AsciiCodeCombo::hl, AsciiCode::y,       AsciiCode::n,       AsciiCodeCombo::nj,
    AsciiCodeCombo::np, AsciiCodeCombo::nl, AsciiCode::b,       AsciiCode::m,       AsciiCodeCombo::ml,
    AsciiCode::l,
};

// 对位 korean.ts:101 addCodesToBuffer：codes 形如 第三码<<16 | 第二码<<8 | 第一码，NUL 视为古音忽略。
inline void addCodesToBuffer(uint32_t codes)
{
    if (codes == AsciiCode::NUL)
        return;

    codeBuffer[codeBufferLength++] = codes & 0xFF;
    if (codes >> 8)
        codeBuffer[codeBufferLength++] = (codes >> 8) & 0xFF;
    if (codes >> 16)
        codeBuffer[codeBufferLength++] = (codes >> 16) & 0xFF;
}

// 对位 korean.ts:94 getCodesFromArray。
template <typename T> inline void getCodesFromArray(uint32_t code, const T &array, uint32_t arrayStartIndex)
{
    if (code >= arrayStartIndex && code < arrayStartIndex + array.size())
        addCodesToBuffer(array[static_cast<size_t>(code - arrayStartIndex)]);
}

// 对位 korean.ts:26 disassembleKorean。
inline std::optional<std::vector<uint32_t>> disassembleKorean(uint32_t code)
{
    codeBufferLength = 0;

    // Initial consonants (초성)
    getCodesFromArray(code, modernConsonants, HangulRangeStartCode::InitialConsonant);
    if (codeBufferLength > 0)
        return std::vector<uint32_t>(codeBuffer.begin(), codeBuffer.begin() + codeBufferLength);

    // Vowels (중성)
    getCodesFromArray(code, modernVowels, HangulRangeStartCode::Vowel);
    if (codeBufferLength > 0)
        return std::vector<uint32_t>(codeBuffer.begin(), codeBuffer.begin() + codeBufferLength);

    // Final consonants (종성)
    getCodesFromArray(code, modernFinalConsonants, HangulRangeStartCode::FinalConsonant);
    if (codeBufferLength > 0)
        return std::vector<uint32_t>(codeBuffer.begin(), codeBuffer.begin() + codeBufferLength);

    // Hangul Compatibility Jamo
    getCodesFromArray(code, compatibilityJamo, HangulRangeStartCode::CompatibilityJamo);
    if (codeBufferLength > 0)
        return std::vector<uint32_t>(codeBuffer.begin(), codeBuffer.begin() + codeBufferLength);

    // Hangul Syllables
    if (code >= 0xAC00 && code <= 0xD7A3)
    {
        const uint32_t hangulIndex = code - 0xAC00;
        const uint32_t vowelAndFinalConsonantProduct = hangulIndex % 588;

        const uint32_t initialConsonantIndex = hangulIndex / 588;
        const uint32_t vowelIndex = vowelAndFinalConsonantProduct / 28;
        const int finalConsonantIndex = static_cast<int>(vowelAndFinalConsonantProduct % 28) - 1;

        if (initialConsonantIndex < modernConsonants.size())
        {
            getCodesFromArray(initialConsonantIndex, modernConsonants, 0);
        }
        else if (HangulRangeStartCode::InitialConsonant + initialConsonantIndex -
                     HangulRangeStartCode::CompatibilityJamo <
                 compatibilityJamo.size())
        {
            getCodesFromArray(HangulRangeStartCode::InitialConsonant + initialConsonantIndex, compatibilityJamo,
                              HangulRangeStartCode::CompatibilityJamo);
        }

        if (vowelIndex < modernVowels.size())
        {
            getCodesFromArray(vowelIndex, modernVowels, 0);
        }
        else if (HangulRangeStartCode::Vowel + vowelIndex - HangulRangeStartCode::CompatibilityJamo <
                 compatibilityJamo.size())
        {
            getCodesFromArray(HangulRangeStartCode::Vowel + vowelIndex - HangulRangeStartCode::CompatibilityJamo,
                              compatibilityJamo, HangulRangeStartCode::CompatibilityJamo);
        }

        if (finalConsonantIndex >= 0)
        {
            if (static_cast<size_t>(finalConsonantIndex) < modernFinalConsonants.size())
            {
                getCodesFromArray(static_cast<uint32_t>(finalConsonantIndex), modernFinalConsonants, 0);
            }
            else if (HangulRangeStartCode::FinalConsonant + static_cast<uint32_t>(finalConsonantIndex) -
                         HangulRangeStartCode::CompatibilityJamo <
                     compatibilityJamo.size())
            {
                getCodesFromArray(HangulRangeStartCode::FinalConsonant + static_cast<uint32_t>(finalConsonantIndex) -
                                      HangulRangeStartCode::CompatibilityJamo,
                                  compatibilityJamo, HangulRangeStartCode::CompatibilityJamo);
            }
        }

        if (codeBufferLength > 0)
            return std::vector<uint32_t>(codeBuffer.begin(), codeBuffer.begin() + codeBufferLength);
    }
    return std::nullopt;
}

} // namespace Detail

// 对位 korean.ts:16 getKoreanAltChars：取该字符用 qwerty 键盘输入时可能对应的 ASCII 序列。
inline std::optional<std::vector<uint32_t>> getKoreanAltChars(uint32_t code)
{
    auto result = Detail::disassembleKorean(code);
    if (result && !result->empty())
        return result;
    return std::nullopt;
}

} // namespace nextpilot::plotscope::foundation::naturalLanguage
