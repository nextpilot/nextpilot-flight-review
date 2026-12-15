// 对位基准 1.148.0 src/vs/editor/common/core/edits/lineEdit.ts（逐字移植，方法面全量）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/assert.h"
#include "base/common/arrays.h"
#include "base/common/strings.h"

#include "editor/common/core/edits/stringEdit.h"
#include "editor/common/core/edits/textEdit.h"
#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/ranges/lineRange.h"
#include "editor/common/core/text/abstractText.h"

#include <QString>

#include <functional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::editor::core {

// 对位 LineEdit 前向声明：LineReplacement::toLineEdit 返回类型引用。
class LineEdit;

// 对位 SerializedLineEdit / SerializedLineReplacement（lineEdit.ts:398-399）。
// 载体差异：TS 元组 [startLineNumber, endLineNumber, newLines] → C++ 用同名结构体承载
//（成员名对位元组语义），SerializedLineReplacement.is 类型守卫不承载（C++ 强类型无意义）。
struct SerializedLineReplacement
{
    int startLineNumber = 0;
    int endLineNumber = 0;
    std::vector<QString> newLines;
};

using SerializedLineEdit = std::vector<SerializedLineReplacement>;

// 对位 LineReplacement（lineEdit.ts:230）。
// 载体差异：基准 LineEdit（:16）先于 LineReplacement（:230）定义，
// C++ 因 LineEdit 类内方法体引用 LineReplacement 的完整类型而把本类前移。
class LineReplacement
{
public:
    // 对位 static deserialize(e)（lineEdit.ts:231）。
    static LineReplacement deserialize(const SerializedLineReplacement &e)
    {
        return LineReplacement(LineRange::ofLength(e.startLineNumber, e.endLineNumber - e.startLineNumber), e.newLines);
    }

    // 对位 static fromSingleTextEdit(edit, initialValue)（lineEdit.ts:238）。
    // 1: ab[cde      replaced with      1n: 123
    // 2: fghijk                          2n: 456
    // 3: lmn]opq                         3n: 789
    // simple solution: replace [1..4) with [1n..4n)
    static LineReplacement fromSingleTextEdit(const TextReplacement &edit, const AbstractText &initialValue)
    {
        std::vector<QString> newLines = foundation::strings::splitLines(edit.text);
        int startLineNumber = edit.range.startLineNumber;
        const QString survivingFirstLineText = initialValue.getValueOfRange(Range::fromPositions(
            Position(edit.range.startLineNumber, 1), edit.range.getStartPosition()));
        newLines[0] = survivingFirstLineText + newLines[0];

        int endLineNumberEx = edit.range.endLineNumber + 1;
        const int editEndLineNumberMaxColumn =
            initialValue.getTransformer().getLineLength(edit.range.endLineNumber) + 1;
        const QString survivingEndLineText = initialValue.getValueOfRange(Range::fromPositions(
            edit.range.getEndPosition(), Position(edit.range.endLineNumber, editEndLineNumberMaxColumn)));
        newLines[newLines.size() - 1] = newLines[newLines.size() - 1] + survivingEndLineText;

        // Replacing [startLineNumber, endLineNumberEx) with newLines would be correct, however it might not be minimal.

        const bool startBeforeNewLine =
            edit.range.startColumn == initialValue.getTransformer().getLineLength(edit.range.startLineNumber) + 1;
        const bool endAfterNewLine = edit.range.endColumn == 1;

        if (startBeforeNewLine && static_cast<int>(newLines[0].size()) == survivingFirstLineText.size())
        {
            // the replacement would not delete any text on the first line
            startLineNumber++;
            newLines.erase(newLines.begin());
        }

        if (newLines.size() > 0 && startLineNumber < endLineNumberEx && endAfterNewLine &&
            static_cast<int>(newLines[newLines.size() - 1].size()) == survivingEndLineText.size())
        {
            // the replacement would not delete any text on the last line
            endLineNumberEx--;
            newLines.pop_back();
        }

        return LineReplacement(LineRange(startLineNumber, endLineNumberEx), newLines);
    }

    // 对位 constructor(lineRange, newLines)（lineEdit.ts:287）。
    LineReplacement(const LineRange &lineRange, const std::vector<QString> &newLines)
        : lineRange(lineRange), newLines(newLines)
    {
    }

    LineRange lineRange;
    std::vector<QString> newLines;

    // 对位 toSingleTextEdit(initialValue)（lineEdit.ts:292）。
    TextReplacement toSingleTextEdit(const AbstractText &initialValue) const
    {
        if (newLines.empty())
        {
            // Deletion
            const TextLength textLen = initialValue.getTransformer().textLength();
            if (lineRange.endLineNumberExclusive == textLen.lineCount + 2)
            {
                Position startPos;
                if (lineRange.startLineNumber > 1)
                {
                    const int startLineNumber = lineRange.startLineNumber - 1;
                    const int startColumn =
                        initialValue.getTransformer().getLineLength(startLineNumber) + 1;
                    startPos = Position(startLineNumber, startColumn);
                }
                else
                {
                    // Delete everything.
                    // In terms of lines, this would end up with 0 lines.
                    // However, a string has always 1 line (which can be empty).
                    startPos = Position(1, 1);
                }

                const Position lastPosition = textLen.addToPosition(Position(1, 1));
                return TextReplacement(Range::fromPositions(startPos, lastPosition), QString());
            }
            else
            {
                return TextReplacement(
                    Range(lineRange.startLineNumber, 1, lineRange.endLineNumberExclusive, 1), QString());
            }
        }
        else if (lineRange.isEmpty())
        {
            // Insertion

            int endLineNumber;
            int column;
            QString text;
            const int insertionLine = lineRange.startLineNumber;
            if (insertionLine == initialValue.getTransformer().textLength().lineCount + 2)
            {
                endLineNumber = insertionLine - 1;
                column = initialValue.getTransformer().getLineLength(endLineNumber) + 1;
                for (const QString &l : newLines)
                {
                    text += QLatin1Char('\n') + l;
                }
            }
            else
            {
                endLineNumber = insertionLine;
                column = 1;
                for (const QString &l : newLines)
                {
                    text += l + QLatin1Char('\n');
                }
            }
            return TextReplacement(Range::fromPositions(Position(endLineNumber, column)), text);
        }
        else
        {
            const int endLineNumber = lineRange.endLineNumberExclusive - 1;
            const int endLineNumberMaxColumn = initialValue.getTransformer().getLineLength(endLineNumber) + 1;
            const Range range = Range(lineRange.startLineNumber, 1, endLineNumber, endLineNumberMaxColumn);
            // Don't add \n to the last line. This is because we subtract one from lineRange.endLineNumberExclusive for endLineNumber.
            QString text;
            for (size_t i = 0; i < newLines.size(); i++)
            {
                if (i > 0)
                {
                    text += QLatin1Char('\n');
                }
                text += newLines[i];
            }
            return TextReplacement(range, text);
        }
    }

    // 对位 toSingleEdit(initialValue)（lineEdit.ts:347）。
    StringReplacement toSingleEdit(const AbstractText &initialValue) const
    {
        const TextReplacement textEdit = toSingleTextEdit(initialValue);
        const OffsetRange range = initialValue.getTransformer().getOffsetRange(textEdit.range);
        return StringReplacement(range, textEdit.text);
    }

    // 对位 toString()（lineEdit.ts:353）。
    QString toQString() const
    {
        QStringList lines;
        for (const QString &l : newLines)
        {
            lines.push_back(QStringLiteral("\"%1\"").arg(l));
        }
        return QStringLiteral("%1->[%2]").arg(lineRange.toString(), lines.join(QStringLiteral(", ")));
    }

    // 对位 serialize()（lineEdit.ts:357）。
    SerializedLineReplacement serialize() const
    {
        SerializedLineReplacement data;
        data.startLineNumber = lineRange.startLineNumber;
        data.endLineNumber = lineRange.endLineNumberExclusive;
        data.newLines = newLines;
        return data;
    }

    // 对位 removeCommonSuffixPrefixLines(initialValue)（lineEdit.ts:365）。
    LineReplacement removeCommonSuffixPrefixLines(const AbstractText &initialValue) const
    {
        int startLineNumber = lineRange.startLineNumber;
        int endLineNumberEx = lineRange.endLineNumberExclusive;

        int trimStartCount = 0;
        while (startLineNumber < endLineNumberEx && trimStartCount < static_cast<int>(newLines.size()) &&
               newLines[static_cast<size_t>(trimStartCount)] == initialValue.getLineAt(startLineNumber))
        {
            startLineNumber++;
            trimStartCount++;
        }

        int trimEndCount = 0;
        while (startLineNumber < endLineNumberEx &&
               trimEndCount + trimStartCount < static_cast<int>(newLines.size()) &&
               newLines[static_cast<size_t>(newLines.size() - 1 - trimEndCount)] ==
                   initialValue.getLineAt(endLineNumberEx - 1))
        {
            endLineNumberEx--;
            trimEndCount++;
        }

        if (trimStartCount == 0 && trimEndCount == 0)
        {
            return *this;
        }
        return LineReplacement(LineRange(startLineNumber, endLineNumberEx),
                               std::vector<QString>(newLines.begin() + trimStartCount,
                                                    newLines.begin() + (static_cast<int>(newLines.size()) - trimEndCount)));
    }

    // 对位 toLineEdit()（lineEdit.ts:393）。载体差异：LineEdit 后置完整，定义在文件尾。
    LineEdit toLineEdit() const;
};

// 对位 LineEdit（lineEdit.ts:16）。
class LineEdit
{
public:
    // 对位 static readonly empty（lineEdit.ts:17）。
    static LineEdit empty() { return LineEdit({}); }

    // 对位 static deserialize(data)（lineEdit.ts:19）。
    static LineEdit deserialize(const SerializedLineEdit &data)
    {
        std::vector<LineReplacement> edits;
        for (const SerializedLineReplacement &e : data)
        {
            edits.push_back(LineReplacement::deserialize(e));
        }
        return LineEdit(edits);
    }

    // 对位 static fromStringEdit(edit, initialValue)（lineEdit.ts:23）。
    static LineEdit fromStringEdit(const BaseStringEdit<StringReplacement, StringEdit> &edit,
                                   const AbstractText &initialValue)
    {
        const TextEdit textEdit = TextEdit::fromStringEdit(edit, initialValue);
        return LineEdit::fromTextEdit(textEdit, initialValue);
    }

    // 对位 static fromTextEdit(edit, initialValue)（lineEdit.ts:28）。
    static LineEdit fromTextEdit(const TextEdit &edit, const AbstractText &initialValue)
    {
        const std::vector<TextReplacement> &edits = edit.replacements;

        std::vector<LineReplacement> result;

        std::vector<TextReplacement> currentEdits;
        for (size_t i = 0; i < edits.size(); i++)
        {
            const TextReplacement &edit = edits[i];
            const TextReplacement *nextEditRange = i + 1 < edits.size() ? &edits[i + 1] : nullptr;
            currentEdits.push_back(edit);
            if (nextEditRange && nextEditRange->range.startLineNumber == edit.range.endLineNumber)
            {
                continue;
            }

            const TextReplacement singleEdit = TextReplacement::joinReplacements(currentEdits, initialValue);
            currentEdits.clear();

            const LineReplacement singleLineEdit = LineReplacement::fromSingleTextEdit(singleEdit, initialValue);
            result.push_back(singleLineEdit);
        }

        return LineEdit(result);
    }

    // 对位 static createFromUnsorted(edits)（lineEdit.ts:52）。
    static LineEdit createFromUnsorted(const std::vector<LineReplacement> &edits)
    {
        std::vector<LineReplacement> result = edits;
        std::sort(result.begin(), result.end(),
                  [](const LineReplacement &a, const LineReplacement &b)
                  { return a.lineRange.startLineNumber < b.lineRange.startLineNumber; });
        return LineEdit(result);
    }

    /**
     * 对位 constructor(replacements)（lineEdit.ts:58）：
     * Have to be sorted by start line number and non-intersecting.
     */
    explicit LineEdit(const std::vector<LineReplacement> &replacements) : replacements(replacements)
    {
        (foundation::assert)(foundation::checkAdjacentItems(
            replacements,
            [](const LineReplacement &i1, const LineReplacement &i2)
            { return i1.lineRange.endLineNumberExclusive <= i2.lineRange.startLineNumber; }));
    }

    std::vector<LineReplacement> replacements;

    // 对位 isEmpty()（lineEdit.ts:67）。
    bool isEmpty() const { return replacements.empty(); }

    // 对位 toEdit(initialValue)（lineEdit.ts:71）。
    StringEdit toEdit(const AbstractText &initialValue) const
    {
        std::vector<StringReplacement> edits;
        for (const LineReplacement &edit : replacements)
        {
            const StringReplacement singleEdit = edit.toSingleEdit(initialValue);
            edits.push_back(singleEdit);
        }
        return StringEdit(edits);
    }

    // 对位 toString()（lineEdit.ts:80）。
    QString toQString() const
    {
        QStringList parts;
        for (const LineReplacement &e : replacements)
        {
            parts.push_back(e.toQString());
        }
        return parts.join(QLatin1Char(','));
    }

    // 对位 serialize()（lineEdit.ts:84）。
    SerializedLineEdit serialize() const
    {
        SerializedLineEdit data;
        for (const LineReplacement &e : replacements)
        {
            data.push_back(e.serialize());
        }
        return data;
    }

    // 对位 getNewLineRanges()（lineEdit.ts:88）。
    std::vector<LineRange> getNewLineRanges() const
    {
        std::vector<LineRange> ranges;
        int offset = 0;
        for (const LineReplacement &e : replacements)
        {
            ranges.push_back(LineRange::ofLength(e.lineRange.startLineNumber + offset,
                                                 static_cast<int>(e.newLines.size())));
            offset += static_cast<int>(e.newLines.size()) - e.lineRange.length();
        }
        return ranges;
    }

    // 对位 mapLineNumber(lineNumber)（lineEdit.ts:98）。
    int mapLineNumber(int lineNumber) const
    {
        int lineDelta = 0;
        for (const LineReplacement &e : replacements)
        {
            if (e.lineRange.endLineNumberExclusive > lineNumber)
            {
                break;
            }

            lineDelta += static_cast<int>(e.newLines.size()) - e.lineRange.length();
        }
        return lineNumber + lineDelta;
    }

    // 对位 mapLineRange(lineRange)（lineEdit.ts:110）。
    LineRange mapLineRange(const LineRange &lineRange) const
    {
        return LineRange(mapLineNumber(lineRange.startLineNumber),
                         mapLineNumber(lineRange.endLineNumberExclusive));
    }

    // 对位 mapBackLineRange(lineRange, originalLines)（lineEdit.ts:119）。TODO improve, dont require originalLines
    LineRange mapBackLineRange(const LineRange &lineRange, const std::vector<QString> &originalLines) const
    {
        const LineEdit i = inverse(originalLines);
        return i.mapLineRange(lineRange);
    }

    // 对位 touches(other)（lineEdit.ts:124）。
    bool touches(const LineEdit &other) const
    {
        for (const LineReplacement &e1 : replacements)
        {
            for (const LineReplacement &e2 : other.replacements)
            {
                if (e1.lineRange.intersect(e2.lineRange))
                {
                    return true;
                }
            }
        }
        return false;
    }

    // 对位 rebase(base)（lineEdit.ts:128）。
    LineEdit rebase(const LineEdit &base) const
    {
        std::vector<LineReplacement> mapped;
        for (const LineReplacement &e : replacements)
        {
            mapped.push_back(LineReplacement(base.mapLineRange(e.lineRange), e.newLines));
        }
        return LineEdit(mapped);
    }

    // 对位 humanReadablePatch(originalLines)（lineEdit.ts:134）。
    QString humanReadablePatch(const std::vector<QString> &originalLines) const
    {
        QStringList result;

        // 对位局部闭包 pushLine（lineEdit.ts:137）。
        auto pushLine = [&result](int originalLineNumber, int modifiedLineNumber, QChar kind, const QString &content)
        {
            const QChar specialChar = (kind == QLatin1Char('u') ? QLatin1Char(' ') : (kind == QLatin1Char('d') ? QLatin1Char('-') : QLatin1Char('+')));

            QString text = content.isEmpty() ? QStringLiteral("[[[[[ WARNING: LINE DOES NOT EXIST ]]]]]") : content;

            const QString origLn = (originalLineNumber == -1)
                                       ? QStringLiteral("   ")
                                       : QString("%1").arg(originalLineNumber, 3, 10, QLatin1Char(' '));
            const QString modLn = (modifiedLineNumber == -1)
                                      ? QStringLiteral("   ")
                                      : QString("%1").arg(modifiedLineNumber, 3, 10, QLatin1Char(' '));

            result.push_back(QStringLiteral("%1 %2 %3 %4").arg(specialChar).arg(origLn, modLn, text));
        };

        // 对位局部闭包 pushSeperator（lineEdit.ts:150）。
        auto pushSeperator = [&result]() { result.push_back(QStringLiteral("---")); };

        int lineDelta = 0;
        bool first = true;

        // 对位 groupAdjacentBy(this.replacements, (e1, e2) => e1.lineRange.distanceToRange(e2.lineRange) <= 5)。
        const auto groups = foundation::groupAdjacentBy(
            replacements,
            [](const LineReplacement &e1, const LineReplacement &e2)
            { return e1.lineRange.distanceToRange(e2.lineRange) <= 5; });

        for (const auto &edits : groups)
        {
            if (!first)
            {
                pushSeperator();
            }
            else
            {
                first = false;
            }

            int lastLineNumber = edits.front().lineRange.startLineNumber - 2;

            for (const LineReplacement &edit : edits)
            {
                for (int i = std::max(1, lastLineNumber); i < edit.lineRange.startLineNumber; i++)
                {
                    pushLine(i, i + lineDelta, QLatin1Char('u'),
                             (i - 1 < static_cast<int>(originalLines.size()) && i - 1 >= 0)
                                 ? originalLines[static_cast<size_t>(i - 1)]
                                 : QString());
                }

                const LineRange range = edit.lineRange;
                const std::vector<QString> &newLines = edit.newLines;
                for (const int replaceLineNumber : range.mapToLineArray([](int n) { return n; }))
                {
                    const QString line = (replaceLineNumber - 1 >= 0 &&
                                          replaceLineNumber - 1 < static_cast<int>(originalLines.size()))
                                             ? originalLines[static_cast<size_t>(replaceLineNumber - 1)]
                                             : QString();
                    pushLine(replaceLineNumber, -1, QLatin1Char('d'), line);
                }
                for (size_t i = 0; i < newLines.size(); i++)
                {
                    const QString &line = newLines[i];
                    pushLine(-1, range.startLineNumber + lineDelta + static_cast<int>(i), QLatin1Char('a'), line);
                }

                lastLineNumber = range.endLineNumberExclusive;

                lineDelta += static_cast<int>(edit.newLines.size()) - edit.lineRange.length();
            }

            for (int i = lastLineNumber; i <= std::min(lastLineNumber + 2, static_cast<int>(originalLines.size())); i++)
            {
                pushLine(i, i + lineDelta, QLatin1Char('u'),
                         (i - 1 >= 0 && i - 1 < static_cast<int>(originalLines.size()))
                             ? originalLines[static_cast<size_t>(i - 1)]
                             : QString());
            }
        }

        return result.join(QLatin1Char('\n'));
    }

    // 对位 apply(lines)（lineEdit.ts:195）。
    std::vector<QString> apply(const std::vector<QString> &lines) const
    {
        std::vector<QString> result;

        int currentLineIndex = 0;

        for (const LineReplacement &edit : replacements)
        {
            while (currentLineIndex < edit.lineRange.startLineNumber - 1)
            {
                result.push_back(lines[static_cast<size_t>(currentLineIndex)]);
                currentLineIndex++;
            }

            for (const QString &newLine : edit.newLines)
            {
                result.push_back(newLine);
            }

            currentLineIndex = edit.lineRange.endLineNumberExclusive - 1;
        }

        while (currentLineIndex < static_cast<int>(lines.size()))
        {
            result.push_back(lines[static_cast<size_t>(currentLineIndex)]);
            currentLineIndex++;
        }

        return result;
    }

    // 对位 inverse(originalLines)（lineEdit.ts:221）。
    LineEdit inverse(const std::vector<QString> &originalLines) const
    {
        const std::vector<LineRange> newRanges = getNewLineRanges();
        std::vector<LineReplacement> mapped;
        for (size_t idx = 0; idx < replacements.size(); idx++)
        {
            const LineReplacement &e = replacements[idx];
            mapped.push_back(LineReplacement(
                newRanges[idx],
                std::vector<QString>(originalLines.begin() + e.lineRange.startLineNumber - 1,
                                     originalLines.begin() + e.lineRange.endLineNumberExclusive - 1)));
        }
        return LineEdit(mapped);
    }
};

// 对位 LineReplacement::toLineEdit()（lineEdit.ts:393）。
inline LineEdit LineReplacement::toLineEdit() const { return LineEdit({*this}); }

} // namespace nextpilot::plotscope::editor::core
