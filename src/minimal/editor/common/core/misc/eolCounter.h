#pragma once

// 对位 VSCode src/vs/editor/common/core/misc/eolCounter.ts 的 StringEOL / countEOL。
// C++ 承载：text 用 QString（逐 UTF-16 码元判定，与基准 charCodeAt 一致）；
// 基准返回四元组 [eolCount, firstLineLength, lastLineLength, eol]，C++ 侧以
// CountEolResult 结构承载（成员名逐字取自基准返回值语义）。
//   StringEOL.Unknown/Invalid/LF/CRLF → enum class StringEOL : int（eolCounter.ts:8-13）
//   countEOL(text) → countEOL()（eolCounter.ts:15）
// 载体差异：基准 eol 用位或累积（CRLF=2|Invalid=3 的复合态），C++ 侧同款位或。

namespace nextpilot::plotscope::editor::core {

// 对位 StringEOL（eolCounter.ts:8）：值逐字对位。
enum class StringEOL : int
{
    Unknown = 0,
    Invalid = 3,
    LF = 1,
    CRLF = 2
};

// 对位 countEOL 返回四元组（eolCounter.ts:15）：
// eolCount=行数-1、firstLineLength=首行长、lastLineLength=末行长、eol=换行风格。
struct CountEolResult
{
    int eolCount = 0;
    int firstLineLength = 0;
    int lastLineLength = 0;
    StringEOL eol = StringEOL::Unknown;
};

// 对位 countEOL(text)（eolCounter.ts:15）。
inline CountEolResult countEOL(const QString &text)
{
    constexpr int CarriageReturn = 13; // 对位 base/common/charCode.ts CarriageReturn
    constexpr int LineFeed = 10;       // 对位 base/common/charCode.ts LineFeed

    int eolCount = 0;
    int firstLineLength = 0;
    int lastLineStart = 0;
    int eol = 0;
    const int len = text.size();
    for (int i = 0; i < len; i++)
    {
        const int chr = text.at(i).unicode();

        if (chr == CarriageReturn)
        {
            if (eolCount == 0)
            {
                firstLineLength = i;
            }
            eolCount++;
            if (i + 1 < len && text.at(i + 1).unicode() == LineFeed)
            {
                // \r\n... case
                eol |= static_cast<int>(StringEOL::CRLF);
                i++; // skip \n
            }
            else
            {
                // \r... case
                eol |= static_cast<int>(StringEOL::Invalid);
            }
            lastLineStart = i + 1;
        }
        else if (chr == LineFeed)
        {
            // \n... case
            eol |= static_cast<int>(StringEOL::LF);
            if (eolCount == 0)
            {
                firstLineLength = i;
            }
            eolCount++;
            lastLineStart = i + 1;
        }
    }
    if (eolCount == 0)
    {
        firstLineLength = len;
    }
    return CountEolResult{eolCount, firstLineLength, len - lastLineStart, static_cast<StringEOL>(eol)};
}

} // namespace nextpilot::plotscope::editor::core
