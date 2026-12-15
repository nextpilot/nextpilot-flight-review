// 对位基准 1.148.0 src/vs/editor/common/core/cursorColumns.ts（逐字移植，方法面全量）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/charCode.h"
#include "base/common/strings.h"

#include <QString>

#include <cstddef>

namespace nextpilot::plotscope::editor::core {

// 对位 CursorColumns（cursorColumns.ts:25）。
// lineContent 以 QString 承载（内部 UTF-16 码元序列与 JS string 同构，
// 码元偏移语义一致；strings 子集使用 u16string 视图）。
class CursorColumns
{
public:
    // 对位 _nextVisibleColumn(codePoint, visibleColumn, tabSize)（cursorColumns.ts:27，基准内部函数）。
    static int _nextVisibleColumn(unsigned int codePoint, int visibleColumn, int tabSize)
    {
        if (codePoint == static_cast<unsigned int>(foundation::CharCode::Tab))
        {
            return nextRenderTabStop(visibleColumn, tabSize);
        }
        if (foundation::strings::isFullWidthCharacter(codePoint) || foundation::strings::isEmojiImprecise(codePoint))
        {
            return visibleColumn + 2;
        }
        return visibleColumn + 1;
    }

    // 对位 visibleColumnFromColumn(lineContent, column, tabSize)（cursorColumns.ts:41）。
    static int visibleColumnFromColumn(const QString &lineContent, int column, int tabSize)
    {
        const std::u16string u16 = lineContent.toStdU16String();
        const int textLen = std::min(column - 1, static_cast<int>(u16.size()));
        const std::u16string text = u16.substr(0, static_cast<size_t>(textLen));
        foundation::strings::GraphemeIterator iterator(text);

        int result = 0;
        while (!iterator.eol())
        {
            const unsigned int codePoint =
                foundation::strings::getNextCodePoint(text, textLen, static_cast<int>(iterator.offset()));
            iterator.nextGraphemeLength();

            result = _nextVisibleColumn(codePoint, result, tabSize);
        }

        return result;
    }

    // 对位 toStatusbarColumn(lineContent, column, tabSize)（cursorColumns.ts:61）。
    static int toStatusbarColumn(const QString &lineContent, int column, int tabSize)
    {
        const std::u16string u16 = lineContent.toStdU16String();
        const std::u16string text =
            u16.substr(0, static_cast<size_t>(std::min(column - 1, static_cast<int>(u16.size()))));
        foundation::strings::CodePointIterator iterator(text);

        int result = 0;
        while (!iterator.eol())
        {
            const unsigned int codePoint = iterator.nextCodePoint();

            if (codePoint == static_cast<unsigned int>(foundation::CharCode::Tab))
            {
                result = nextRenderTabStop(result, tabSize);
            }
            else
            {
                result = result + 1;
            }
        }

        return result + 1;
    }

    // 对位 columnFromVisibleColumn(lineContent, visibleColumn, tabSize)（cursorColumns.ts:83）。
    static int columnFromVisibleColumn(const QString &lineContent, int visibleColumn, int tabSize)
    {
        if (visibleColumn <= 0)
        {
            return 1;
        }

        const std::u16string u16 = lineContent.toStdU16String();
        const int lineContentLength = static_cast<int>(u16.size());
        foundation::strings::GraphemeIterator iterator(u16);

        int beforeVisibleColumn = 0;
        int beforeColumn = 1;
        while (!iterator.eol())
        {
            const unsigned int codePoint =
                foundation::strings::getNextCodePoint(u16, lineContentLength, static_cast<int>(iterator.offset()));
            iterator.nextGraphemeLength();

            const int afterVisibleColumn = _nextVisibleColumn(codePoint, beforeVisibleColumn, tabSize);
            const int afterColumn = static_cast<int>(iterator.offset()) + 1;

            if (afterVisibleColumn >= visibleColumn)
            {
                const int beforeDelta = visibleColumn - beforeVisibleColumn;
                const int afterDelta = afterVisibleColumn - visibleColumn;
                if (afterDelta < beforeDelta)
                {
                    return afterColumn;
                }
                else
                {
                    return beforeColumn;
                }
            }

            beforeVisibleColumn = afterVisibleColumn;
            beforeColumn = afterColumn;
        }

        // walked the entire string
        return lineContentLength + 1;
    }

    // 对位 nextRenderTabStop(visibleColumn, tabSize)（cursorColumns.ts:122，0-based）。
    static int nextRenderTabStop(int visibleColumn, int tabSize)
    {
        return visibleColumn + tabSize - visibleColumn % tabSize;
    }

    // 对位 nextIndentTabStop(visibleColumn, indentSize)（cursorColumns.ts:130，0-based）。
    static int nextIndentTabStop(int visibleColumn, int indentSize)
    {
        return nextRenderTabStop(visibleColumn, indentSize);
    }

    // 对位 prevRenderTabStop(column, tabSize)（cursorColumns.ts:138，0-based）。
    static int prevRenderTabStop(int column, int tabSize) { return std::max(0, column - 1 - (column - 1) % tabSize); }

    // 对位 prevIndentTabStop(column, indentSize)（cursorColumns.ts:146，0-based）。
    static int prevIndentTabStop(int column, int indentSize) { return prevRenderTabStop(column, indentSize); }
};

} // namespace nextpilot::plotscope::editor::core
