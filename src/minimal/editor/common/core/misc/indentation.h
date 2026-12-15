// 对位基准 1.148.0 src/vs/editor/common/core/misc/indentation.ts（逐字移植）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/strings.h"
#include "editor/common/core/cursorColumns.h"

#include <QString>

namespace nextpilot::plotscope::editor::core {

// 对位 :9 `function _normalizeIndentationFromWhitespace(str: string, indentSize: number, insertSpaces: boolean): string`。
// 载体差异：基准模块私有函数；C++ 头文件内以基准 `_` 前缀命名 + inline 承载（匿名
// namespace 会被 inline 函数 odr-use，跨 TU 是 IFNDR，故不用）。
inline QString _normalizeIndentationFromWhitespace(const QString &str, int indentSize, bool insertSpaces)
{
    int spacesCnt = 0;
    for (int i = 0; i < str.size(); i++)
    {
        if (str.at(i) == QLatin1Char('\t'))
        {
            spacesCnt = CursorColumns::nextIndentTabStop(spacesCnt, indentSize);
        }
        else
        {
            spacesCnt++;
        }
    }

    QString result;
    if (!insertSpaces)
    {
        const int tabsCnt = spacesCnt / indentSize; // 对位 Math.floor(spacesCnt / indentSize)（spacesCnt 非负）
        spacesCnt = spacesCnt % indentSize;
        for (int i = 0; i < tabsCnt; i++)
        {
            result += QLatin1Char('\t');
        }
    }

    for (int i = 0; i < spacesCnt; i++)
    {
        result += QLatin1Char(' ');
    }

    return result;
}

// 对位 :40 `export function normalizeIndentation(str: string, indentSize: number, insertSpaces: boolean): string`。
inline QString normalizeIndentation(const QString &str, int indentSize, bool insertSpaces)
{
    int firstNonWhitespaceIndex = foundation::strings::firstNonWhitespaceIndex(str);
    if (firstNonWhitespaceIndex == -1)
    {
        firstNonWhitespaceIndex = str.size();
    }
    return _normalizeIndentationFromWhitespace(str.left(firstNonWhitespaceIndex), indentSize, insertSpaces) +
           str.mid(firstNonWhitespaceIndex);
}

} // namespace nextpilot::plotscope::editor::core
