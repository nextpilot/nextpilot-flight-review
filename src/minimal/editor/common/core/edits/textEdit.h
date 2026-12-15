// 对位基准 1.148.0 src/vs/editor/common/core/edits/textEdit.ts（逐字移植，方法面全量）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/errors.h"
#include "base/common/strings.h"

#include "editor/common/core/editOperation.h"
#include "editor/common/core/edits/stringEdit.h"
#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/text/abstractText.h"
#include "editor/common/core/text/positionToOffsetImpl.h"
#include "editor/common/core/text/textLength.h"

#include <QString>
#include <QTextStream>

#include <functional>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::editor::core {

// 对位 TextReplacement（textEdit.ts:645）implements IEquatable。
class TextReplacement
{
public:
    // 对位 static joinReplacements(replacements, initialValue)（textEdit.ts:646）。
    static TextReplacement joinReplacements(const std::vector<TextReplacement> &replacements,
                                            const AbstractText &initialValue)
    {
        if (replacements.empty())
        {
            throw foundation::BugIndicatingError();
        }
        if (replacements.size() == 1)
        {
            return replacements[0];
        }

        const Position startPos = replacements.front().range.getStartPosition();
        const Position endPos = replacements.back().range.getEndPosition();

        QString newText;

        for (size_t i = 0; i < replacements.size(); i++)
        {
            const TextReplacement &curEdit = replacements[i];
            newText += curEdit.text;
            if (i < replacements.size() - 1)
            {
                const TextReplacement &nextEdit = replacements[i + 1];
                const Range gapRange = Range::fromPositions(curEdit.range.getEndPosition(), nextEdit.range.getStartPosition());
                const QString gapText = initialValue.getValueOfRange(gapRange);
                newText += gapText;
            }
        }
        return TextReplacement(Range::fromPositions(startPos, endPos), newText);
    }

    // 对位 static fromStringReplacement(replacement, initialState)（textEdit.ts:668）。
    static TextReplacement fromStringReplacement(const StringReplacement &replacement, const AbstractText &initialState)
    {
        return TextReplacement(initialState.getTransformer().getRange(replacement.replaceRange), replacement.newText);
    }

    // 对位 static delete(range)（textEdit.ts:672）。
    static TextReplacement delete_(const Range &range) { return TextReplacement(range, QString()); }

    // 对位 constructor(range, text)（textEdit.ts:676）。
    TextReplacement(const Range &range, const QString &text) : range(range), text(text) {}

    Range range;
    QString text;

    // 对位 get isEmpty（textEdit.ts:682）。
    bool isEmpty() const { return range.isEmpty() && text.isEmpty(); }

    // 对位 static equals(first, second)（textEdit.ts:686）。
    static bool equals(const TextReplacement &first, const TextReplacement &second)
    {
        return first.range.equalsRange(second.range) && first.text == second.text;
    }

    // 对位 toSingleEditOperation()（textEdit.ts:690）。
    ISingleEditOperation toSingleEditOperation() const
    {
        ISingleEditOperation op;
        op.range = range;
        op.text = text;
        return op;
    }

    // 对位 toEdit()（textEdit.ts:697）。载体差异：TextEdit 后置完整，定义在文件尾。
    TextEdit toEdit() const;

    // 对位 equals(other)（textEdit.ts:701）。
    bool equals(const TextReplacement &other) const { return TextReplacement::equals(*this, other); }

    // 对位 extendToCoverRange(range, initialValue)（textEdit.ts:705）。
    TextReplacement extendToCoverRange(const Range &range, const AbstractText &initialValue) const
    {
        if (this->range.containsRange(range))
        {
            return *this;
        }

        const Range newRange = this->range.plusRange(range);
        const QString textBefore = initialValue.getValueOfRange(
            Range::fromPositions(newRange.getStartPosition(), this->range.getStartPosition()));
        const QString textAfter = initialValue.getValueOfRange(
            Range::fromPositions(this->range.getEndPosition(), newRange.getEndPosition()));
        const QString newText = textBefore + this->text + textAfter;
        return TextReplacement(newRange, newText);
    }

    // 对位 extendToFullLine(initialValue)（textEdit.ts:715）。
    TextReplacement extendToFullLine(const AbstractText &initialValue) const
    {
        const Range newRange =
            Range(range.startLineNumber, 1, range.endLineNumber,
                  initialValue.getTransformer().getLineLength(range.endLineNumber) + 1);
        return extendToCoverRange(newRange, initialValue);
    }

    // 对位 removeCommonPrefixAndSuffix(text)（textEdit.ts:725）。
    TextReplacement removeCommonPrefixAndSuffix(const AbstractText &text) const
    {
        const TextReplacement prefix = removeCommonPrefix(text);
        const TextReplacement suffix = prefix.removeCommonSuffix(text);
        return suffix;
    }

    // 对位 removeCommonPrefix(text)（textEdit.ts:731）。
    TextReplacement removeCommonPrefix(const AbstractText &text) const
    {
        QString normalizedOriginalText = text.getValueOfRange(range);
        normalizedOriginalText.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
        QString normalizedModifiedText = this->text;
        normalizedModifiedText.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));

        const int commonPrefixLen = foundation::strings::commonPrefixLength(normalizedOriginalText, normalizedModifiedText);
        const Position start = TextLength::ofText(normalizedOriginalText.left(commonPrefixLen))
                                   .addToPosition(range.getStartPosition());

        const QString newText = normalizedModifiedText.mid(commonPrefixLen);
        const Range newRange = Range::fromPositions(start, range.getEndPosition());
        return TextReplacement(newRange, newText);
    }

    // 对位 removeCommonSuffix(text)（textEdit.ts:744）。
    TextReplacement removeCommonSuffix(const AbstractText &text) const
    {
        QString normalizedOriginalText = text.getValueOfRange(range);
        normalizedOriginalText.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
        QString normalizedModifiedText = this->text;
        normalizedModifiedText.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));

        const int commonSuffixLen =
            foundation::strings::commonSuffixLength(normalizedOriginalText, normalizedModifiedText);
        const Position end = TextLength::ofText(normalizedOriginalText.left(normalizedOriginalText.size() - commonSuffixLen))
                                 .addToPosition(range.getStartPosition());

        const QString newText = normalizedModifiedText.left(normalizedModifiedText.size() - commonSuffixLen);
        const Range newRange = Range::fromPositions(range.getStartPosition(), end);
        return TextReplacement(newRange, newText);
    }

    // 对位 isEffectiveDeletion(text)（textEdit.ts:757）。
    bool isEffectiveDeletion(const AbstractText &text) const
    {
        QString newText = this->text;
        newText.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
        QString existingText = text.getValueOfRange(range);
        existingText.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
        const int l = foundation::strings::commonPrefixLength(newText, existingText);
        newText = newText.mid(l);
        existingText = existingText.mid(l);
        const int r = foundation::strings::commonSuffixLength(newText, existingText);
        newText = newText.left(newText.size() - r);
        existingText = existingText.left(existingText.size() - r);

        return newText.isEmpty();
    }

    // 对位 toString()（textEdit.ts:770）。
    QString toQString() const
    {
        const Position start = range.getStartPosition();
        const Position end = range.getEndPosition();
        return QStringLiteral("(%1,%2 -> %3,%4): \"%5\"")
            .arg(start.lineNumber)
            .arg(start.column)
            .arg(end.lineNumber)
            .arg(end.column)
            .arg(text);
    }
};

// 对位 rangeFromPositions(start, end)（textEdit.ts:777）。
inline Range rangeFromPositions(const Position &start, const Position &end)
{
    if (start.lineNumber == end.lineNumber && start.column == std::numeric_limits<int>::max())
    {
        return Range::fromPositions(end, end);
    }
    else if (!start.isBeforeOrEqual(end))
    {
        throw foundation::BugIndicatingError(QStringLiteral("start must be before end"));
    }
    return Range(start.lineNumber, start.column, end.lineNumber, end.column);
}


// 对位 TextEdit（textEdit.ts:18）。
class TextEdit
{
public:
    // 对位 static fromStringEdit(edit, initialState)（textEdit.ts:19）。
    static TextEdit fromStringEdit(const BaseStringEdit<StringReplacement, StringEdit> &edit,
                                   const AbstractText &initialState)
    {
        std::vector<TextReplacement> edits;
        for (const StringReplacement &e : edit.replacements)
        {
            edits.push_back(TextReplacement::fromStringReplacement(e, initialState));
        }
        return TextEdit(edits);
    }

    // 对位 static replace(originalRange, newText)（textEdit.ts:24）。
    static TextEdit replace(const Range &originalRange, const QString &newText)
    {
        return TextEdit({TextReplacement(originalRange, newText)});
    }

    // 对位 static delete(range)（textEdit.ts:28）。
    static TextEdit delete_(const Range &range) { return TextEdit({TextReplacement(range, QString())}); }

    // 对位 static insert(position, newText)（textEdit.ts:32）。
    static TextEdit insert(const Position &position, const QString &newText)
    {
        return TextEdit({TextReplacement(Range::fromPositions(position, position), newText)});
    }

    // 对位 static fromParallelReplacementsUnsorted(replacements)（textEdit.ts:36）。
    static TextEdit fromParallelReplacementsUnsorted(const std::vector<TextReplacement> &replacements)
    {
        std::vector<TextReplacement> r = replacements;
        std::sort(r.begin(), r.end(),
                  [](const TextReplacement &a, const TextReplacement &b)
                  { return Range::compareRangesUsingStarts(a.range, b.range) < 0; });
        return TextEdit(r);
    }

    // 对位 constructor(replacements)（textEdit.ts:41）。
    explicit TextEdit(const std::vector<TextReplacement> &replacements) : replacements(replacements)
    {
        foundation::assertFn([this]()
                             { return foundation::checkAdjacentItems(
                                   this->replacements,
                                   [](const TextReplacement &a, const TextReplacement &b)
                                   { return a.range.getEndPosition().isBeforeOrEqual(b.range.getStartPosition()); }); });
    }

    std::vector<TextReplacement> replacements;

    /**
     * 对位 normalize()（textEdit.ts:50）：Joins touching edits and removes empty edits.
     */
    TextEdit normalize() const
    {
        std::vector<TextReplacement> result;
        for (const TextReplacement &r : replacements)
        {
            if (!result.empty() && result.back().range.getEndPosition().equals(r.range.getStartPosition()))
            {
                const TextReplacement &last = result.back();
                result.back() = TextReplacement(last.range.plusRange(r.range), last.text + r.text);
            }
            else if (!r.isEmpty())
            {
                result.push_back(r);
            }
        }
        return TextEdit(result);
    }

    // 对位 mapPosition(position)（textEdit.ts:63）。
    // 载体差异：返回 Position | Range → C++ 用 variant 承载。
    std::variant<Position, Range> mapPosition(const Position &position) const
    {
        int lineDelta = 0;
        int curLine = 0;
        int columnDeltaInCurLine = 0;

        for (const TextReplacement &replacement : replacements)
        {
            const Position start = replacement.range.getStartPosition();

            if (position.isBeforeOrEqual(start))
            {
                break;
            }

            const Position end = replacement.range.getEndPosition();
            const TextLength len = TextLength::ofText(replacement.text);
            if (position.isBefore(end))
            {
                const Position startPos =
                    Position(start.lineNumber + lineDelta,
                             start.column + ((start.lineNumber + lineDelta == curLine) ? columnDeltaInCurLine : 0));
                const Position endPos = len.addToPosition(startPos);
                return rangeFromPositions(startPos, endPos);
            }

            if (start.lineNumber + lineDelta != curLine)
            {
                columnDeltaInCurLine = 0;
            }

            lineDelta += len.lineCount - (replacement.range.endLineNumber - replacement.range.startLineNumber);

            if (len.lineCount == 0)
            {
                if (end.lineNumber != start.lineNumber)
                {
                    columnDeltaInCurLine += len.columnCount - (end.column - 1);
                }
                else
                {
                    columnDeltaInCurLine += len.columnCount - (end.column - start.column);
                }
            }
            else
            {
                columnDeltaInCurLine = len.columnCount;
            }
            curLine = end.lineNumber + lineDelta;
        }

        return Position(position.lineNumber + lineDelta,
                        position.column + ((position.lineNumber + lineDelta == curLine) ? columnDeltaInCurLine : 0));
    }

    // 对位 mapRange(range)（textEdit.ts:104）。
    Range mapRange(const Range &range) const
    {
        const Position start = getStart(mapPosition(range.getStartPosition()));
        const Position end = getEnd(mapPosition(range.getEndPosition()));

        return rangeFromPositions(start, end);
    }

    // 对位 inverseMapPosition(positionAfterEdit, doc)（textEdit.ts:120）。
    std::variant<Position, Range> inverseMapPosition(const Position &positionAfterEdit, const AbstractText &doc) const
    {
        const TextEdit reversed = inverse(doc);
        return reversed.mapPosition(positionAfterEdit);
    }

    // 对位 inverseMapRange(range, doc)（textEdit.ts:125）。
    Range inverseMapRange(const Range &range, const AbstractText &doc) const
    {
        const TextEdit reversed = inverse(doc);
        return reversed.mapRange(range);
    }

    // 对位 apply(text)（textEdit.ts:130）。
    QString apply(const AbstractText &text) const
    {
        QString result;
        Position lastEditEnd = Position(1, 1);
        for (const TextReplacement &replacement : replacements)
        {
            const Range editRange = replacement.range;
            const Position editStart = editRange.getStartPosition();
            const Position editEnd = editRange.getEndPosition();

            const Range r = rangeFromPositions(lastEditEnd, editStart);
            if (!r.isEmpty())
            {
                result += text.getValueOfRange(r);
            }
            result += replacement.text;
            lastEditEnd = editEnd;
        }
        const Range r = rangeFromPositions(lastEditEnd, text.endPositionExclusive());
        if (!r.isEmpty())
        {
            result += text.getValueOfRange(r);
        }
        return result;
    }

    // 对位 applyToString(str)（textEdit.ts:152）。
    QString applyToString(const QString &str) const
    {
        const StringText strText(str);
        return apply(strText);
    }

    // 对位 inverse(doc)（textEdit.ts:157）。
    TextEdit inverse(const AbstractText &doc) const
    {
        const std::vector<Range> ranges = getNewRanges();
        std::vector<TextReplacement> mapped;
        for (size_t idx = 0; idx < replacements.size(); idx++)
        {
            mapped.push_back(TextReplacement(ranges[idx], doc.getValueOfRange(replacements[idx].range)));
        }
        return TextEdit(mapped);
    }

    // 对位 getNewRanges()（textEdit.ts:162）。
    std::vector<Range> getNewRanges() const
    {
        std::vector<Range> newRanges;
        int previousEditEndLineNumber = 0;
        int lineOffset = 0;
        int columnOffset = 0;
        for (const TextReplacement &replacement : replacements)
        {
            const TextLength textLength = TextLength::ofText(replacement.text);
            const Position newRangeStart =
                Position(replacement.range.startLineNumber + lineOffset,
                         replacement.range.startColumn +
                             ((replacement.range.startLineNumber == previousEditEndLineNumber) ? columnOffset : 0));
            const Range newRange = textLength.createRange(newRangeStart);
            newRanges.push_back(newRange);
            lineOffset = newRange.endLineNumber - replacement.range.endLineNumber;
            columnOffset = newRange.endColumn - replacement.range.endColumn;
            previousEditEndLineNumber = replacement.range.endLineNumber;
        }
        return newRanges;
    }

    // 对位 toReplacement(text)（textEdit.ts:182）。
    TextReplacement toReplacement(const AbstractText &text) const
    {
        if (replacements.empty())
        {
            throw foundation::BugIndicatingError();
        }
        if (replacements.size() == 1)
        {
            return replacements[0];
        }

        const Position startPos = replacements.front().range.getStartPosition();
        const Position endPos = replacements.back().range.getEndPosition();

        QString newText;

        for (size_t i = 0; i < replacements.size(); i++)
        {
            const TextReplacement &curEdit = replacements[i];
            newText += curEdit.text;
            if (i < replacements.size() - 1)
            {
                const TextReplacement &nextEdit = replacements[i + 1];
                const Range gapRange = Range::fromPositions(curEdit.range.getEndPosition(), nextEdit.range.getStartPosition());
                const QString gapText = text.getValueOfRange(gapRange);
                newText += gapText;
            }
        }
        return TextReplacement(Range::fromPositions(startPos, endPos), newText);
    }

    // 对位 equals(other)（textEdit.ts:204）。
    bool equals(const TextEdit &other) const
    {
        if (replacements.size() != other.replacements.size())
        {
            return false;
        }
        for (size_t i = 0; i < replacements.size(); i++)
        {
            if (!replacements[i].equals(other.replacements[i]))
            {
                return false;
            }
        }
        return true;
    }

    /**
     * 对位 compose(other)（textEdit.ts:217）：
     * Combines two edits into one with the same effect.
     * WARNING: This is written by AI, but well tested. I do not understand the implementation myself.
     * Invariant: other.applyToString(this.applyToString(s0)) = this.compose(other).applyToString(s0)
     */
    TextEdit compose(const TextEdit &other) const
    {
        const TextEdit edits1 = normalize();
        const TextEdit edits2 = other.normalize();

        if (edits1.replacements.empty())
        {
            return edits2;
        }
        if (edits2.replacements.empty())
        {
            return edits1;
        }

        std::vector<TextReplacement> resultReplacements;

        int edit1Idx = 0;
        int lastEdit1EndS0Line = 1;
        int lastEdit1EndS0Col = 1;

        int headSrcRangeStartLine = 0;
        int headSrcRangeStartCol = 0;
        int headSrcRangeEndLine = 0;
        int headSrcRangeEndCol = 0;
        std::optional<QString> headText;
        int headLengthLine = 0;
        int headLengthCol = 0;

        bool headHasValue = false;
        bool headIsInfinite = false;

        int currentPosInS1Line = 1;
        int currentPosInS1Col = 1;

        // 对位局部闭包 ensureHead()（textEdit.ts:244）。
        auto ensureHead = [&]()
        {
            if (headHasValue)
            {
                return;
            }

            if (edit1Idx < static_cast<int>(edits1.replacements.size()))
            {
                const TextReplacement &nextEdit = edits1.replacements[static_cast<size_t>(edit1Idx)];
                const Position nextEditStart = nextEdit.range.getStartPosition();

                const bool gapIsEmpty = (lastEdit1EndS0Line == nextEditStart.lineNumber) &&
                                        (lastEdit1EndS0Col == nextEditStart.column);

                if (!gapIsEmpty)
                {
                    headSrcRangeStartLine = lastEdit1EndS0Line;
                    headSrcRangeStartCol = lastEdit1EndS0Col;
                    headSrcRangeEndLine = nextEditStart.lineNumber;
                    headSrcRangeEndCol = nextEditStart.column;

                    headText.reset();

                    if (lastEdit1EndS0Line == nextEditStart.lineNumber)
                    {
                        headLengthLine = 0;
                        headLengthCol = nextEditStart.column - lastEdit1EndS0Col;
                    }
                    else
                    {
                        headLengthLine = nextEditStart.lineNumber - lastEdit1EndS0Line;
                        headLengthCol = nextEditStart.column - 1;
                    }

                    headHasValue = true;
                    lastEdit1EndS0Line = nextEditStart.lineNumber;
                    lastEdit1EndS0Col = nextEditStart.column;
                }
                else
                {
                    const Position nextEditEnd = nextEdit.range.getEndPosition();
                    headSrcRangeStartLine = nextEditStart.lineNumber;
                    headSrcRangeStartCol = nextEditStart.column;
                    headSrcRangeEndLine = nextEditEnd.lineNumber;
                    headSrcRangeEndCol = nextEditEnd.column;

                    headText = nextEdit.text;

                    int line = 0;
                    int column = 0;
                    const QString &text = nextEdit.text;
                    for (int i = 0; i < text.size(); i++)
                    {
                        if (text[i] == QLatin1Char('\n'))
                        {
                            line++;
                            column = 0;
                        }
                        else
                        {
                            column++;
                        }
                    }
                    headLengthLine = line;
                    headLengthCol = column;

                    headHasValue = true;
                    lastEdit1EndS0Line = nextEditEnd.lineNumber;
                    lastEdit1EndS0Col = nextEditEnd.column;
                    edit1Idx++;
                }
            }
            else
            {
                headIsInfinite = true;
                headSrcRangeStartLine = lastEdit1EndS0Line;
                headSrcRangeStartCol = lastEdit1EndS0Col;
                headHasValue = true;
            }
        };

        // 对位局部闭包 splitText(text, lenLine, lenCol)（textEdit.ts:308）。
        auto splitText = [](const QString &text, int lenLine, int lenCol) -> std::pair<QString, QString>
        {
            if (lenLine == 0 && lenCol == 0)
            {
                return {QString(), text};
            }
            int line = 0;
            int offset = 0;
            while (line < lenLine)
            {
                const qsizetype idx = text.indexOf(QLatin1Char('\n'), offset);
                if (idx == -1)
                {
                    throw foundation::BugIndicatingError(QStringLiteral("Text length mismatch"));
                }
                offset = static_cast<int>(idx) + 1;
                line++;
            }
            offset += lenCol;
            return {text.left(offset), text.mid(offset)};
        };

        for (const TextReplacement &r2 : edits2.replacements)
        {
            const Position r2Start = r2.range.getStartPosition();
            const Position r2End = r2.range.getEndPosition();

            while (true)
            {
                if (currentPosInS1Line == r2Start.lineNumber && currentPosInS1Col == r2Start.column)
                {
                    break;
                }
                ensureHead();

                if (headIsInfinite)
                {
                    int distLine;
                    int distCol;
                    if (currentPosInS1Line == r2Start.lineNumber)
                    {
                        distLine = 0;
                        distCol = r2Start.column - currentPosInS1Col;
                    }
                    else
                    {
                        distLine = r2Start.lineNumber - currentPosInS1Line;
                        distCol = r2Start.column - 1;
                    }

                    currentPosInS1Line = r2Start.lineNumber;
                    currentPosInS1Col = r2Start.column;

                    if (distLine == 0)
                    {
                        headSrcRangeStartCol += distCol;
                    }
                    else
                    {
                        headSrcRangeStartLine += distLine;
                        headSrcRangeStartCol = distCol + 1;
                    }
                    break;
                }

                int headEndInS1Line;
                int headEndInS1Col;
                if (headLengthLine == 0)
                {
                    headEndInS1Line = currentPosInS1Line;
                    headEndInS1Col = currentPosInS1Col + headLengthCol;
                }
                else
                {
                    headEndInS1Line = currentPosInS1Line + headLengthLine;
                    headEndInS1Col = headLengthCol + 1;
                }

                bool r2StartIsBeforeHeadEnd = false;
                if (r2Start.lineNumber < headEndInS1Line)
                {
                    r2StartIsBeforeHeadEnd = true;
                }
                else if (r2Start.lineNumber == headEndInS1Line)
                {
                    r2StartIsBeforeHeadEnd = r2Start.column < headEndInS1Col;
                }

                if (r2StartIsBeforeHeadEnd)
                {
                    int splitLenLine;
                    int splitLenCol;
                    if (currentPosInS1Line == r2Start.lineNumber)
                    {
                        splitLenLine = 0;
                        splitLenCol = r2Start.column - currentPosInS1Col;
                    }
                    else
                    {
                        splitLenLine = r2Start.lineNumber - currentPosInS1Line;
                        splitLenCol = r2Start.column - 1;
                    }

                    int remainingLenLine;
                    int remainingLenCol;
                    if (splitLenLine == headLengthLine)
                    {
                        remainingLenLine = 0;
                        remainingLenCol = headLengthCol - splitLenCol;
                    }
                    else
                    {
                        remainingLenLine = headLengthLine - splitLenLine;
                        remainingLenCol = headLengthCol;
                    }

                    if (headText.has_value())
                    {
                        const auto [t1, t2] = splitText(*headText, splitLenLine, splitLenCol);
                        resultReplacements.push_back(TextReplacement(
                            Range(headSrcRangeStartLine, headSrcRangeStartCol, headSrcRangeEndLine, headSrcRangeEndCol), t1));

                        headText = t2;
                        headLengthLine = remainingLenLine;
                        headLengthCol = remainingLenCol;

                        headSrcRangeStartLine = headSrcRangeEndLine;
                        headSrcRangeStartCol = headSrcRangeEndCol;
                    }
                    else
                    {
                        int splitPosLine;
                        int splitPosCol;
                        if (splitLenLine == 0)
                        {
                            splitPosLine = headSrcRangeStartLine;
                            splitPosCol = headSrcRangeStartCol + splitLenCol;
                        }
                        else
                        {
                            splitPosLine = headSrcRangeStartLine + splitLenLine;
                            splitPosCol = splitLenCol + 1;
                        }

                        headSrcRangeStartLine = splitPosLine;
                        headSrcRangeStartCol = splitPosCol;

                        headLengthLine = remainingLenLine;
                        headLengthCol = remainingLenCol;
                    }
                    currentPosInS1Line = r2Start.lineNumber;
                    currentPosInS1Col = r2Start.column;
                    break;
                }

                if (headText.has_value())
                {
                    resultReplacements.push_back(TextReplacement(
                        Range(headSrcRangeStartLine, headSrcRangeStartCol, headSrcRangeEndLine, headSrcRangeEndCol),
                        *headText));
                }

                currentPosInS1Line = headEndInS1Line;
                currentPosInS1Col = headEndInS1Col;
                headHasValue = false;
            }

            std::optional<int> consumedStartS0Line;
            std::optional<int> consumedStartS0Col;
            std::optional<int> consumedEndS0Line;
            std::optional<int> consumedEndS0Col;

            while (true)
            {
                if (currentPosInS1Line == r2End.lineNumber && currentPosInS1Col == r2End.column)
                {
                    break;
                }
                ensureHead();

                if (headIsInfinite)
                {
                    int distLine;
                    int distCol;
                    if (currentPosInS1Line == r2End.lineNumber)
                    {
                        distLine = 0;
                        distCol = r2End.column - currentPosInS1Col;
                    }
                    else
                    {
                        distLine = r2End.lineNumber - currentPosInS1Line;
                        distCol = r2End.column - 1;
                    }

                    int rangeInS0EndLine;
                    int rangeInS0EndCol;
                    if (distLine == 0)
                    {
                        rangeInS0EndLine = headSrcRangeStartLine;
                        rangeInS0EndCol = headSrcRangeStartCol + distCol;
                    }
                    else
                    {
                        rangeInS0EndLine = headSrcRangeStartLine + distLine;
                        rangeInS0EndCol = distCol + 1;
                    }

                    if (!consumedStartS0Line)
                    {
                        consumedStartS0Line = headSrcRangeStartLine;
                        consumedStartS0Col = headSrcRangeStartCol;
                    }
                    consumedEndS0Line = rangeInS0EndLine;
                    consumedEndS0Col = rangeInS0EndCol;

                    currentPosInS1Line = r2End.lineNumber;
                    currentPosInS1Col = r2End.column;

                    headSrcRangeStartLine = rangeInS0EndLine;
                    headSrcRangeStartCol = rangeInS0EndCol;
                    break;
                }

                int headEndInS1Line;
                int headEndInS1Col;
                if (headLengthLine == 0)
                {
                    headEndInS1Line = currentPosInS1Line;
                    headEndInS1Col = currentPosInS1Col + headLengthCol;
                }
                else
                {
                    headEndInS1Line = currentPosInS1Line + headLengthLine;
                    headEndInS1Col = headLengthCol + 1;
                }

                bool r2EndIsBeforeHeadEnd = false;
                if (r2End.lineNumber < headEndInS1Line)
                {
                    r2EndIsBeforeHeadEnd = true;
                }
                else if (r2End.lineNumber == headEndInS1Line)
                {
                    r2EndIsBeforeHeadEnd = r2End.column < headEndInS1Col;
                }

                if (r2EndIsBeforeHeadEnd)
                {
                    int splitLenLine;
                    int splitLenCol;
                    if (currentPosInS1Line == r2End.lineNumber)
                    {
                        splitLenLine = 0;
                        splitLenCol = r2End.column - currentPosInS1Col;
                    }
                    else
                    {
                        splitLenLine = r2End.lineNumber - currentPosInS1Line;
                        splitLenCol = r2End.column - 1;
                    }

                    int remainingLenLine;
                    int remainingLenCol;
                    if (splitLenLine == headLengthLine)
                    {
                        remainingLenLine = 0;
                        remainingLenCol = headLengthCol - splitLenCol;
                    }
                    else
                    {
                        remainingLenLine = headLengthLine - splitLenLine;
                        remainingLenCol = headLengthCol;
                    }

                    if (headText.has_value())
                    {
                        if (!consumedStartS0Line)
                        {
                            consumedStartS0Line = headSrcRangeStartLine;
                            consumedStartS0Col = headSrcRangeStartCol;
                        }
                        consumedEndS0Line = headSrcRangeEndLine;
                        consumedEndS0Col = headSrcRangeEndCol;

                        const auto [t1, t2] = splitText(*headText, splitLenLine, splitLenCol);
                        headText = t2;
                        headLengthLine = remainingLenLine;
                        headLengthCol = remainingLenCol;

                        headSrcRangeStartLine = headSrcRangeEndLine;
                        headSrcRangeStartCol = headSrcRangeEndCol;
                    }
                    else
                    {
                        int splitPosLine;
                        int splitPosCol;
                        if (splitLenLine == 0)
                        {
                            splitPosLine = headSrcRangeStartLine;
                            splitPosCol = headSrcRangeStartCol + splitLenCol;
                        }
                        else
                        {
                            splitPosLine = headSrcRangeStartLine + splitLenLine;
                            splitPosCol = splitLenCol + 1;
                        }

                        if (!consumedStartS0Line)
                        {
                            consumedStartS0Line = headSrcRangeStartLine;
                            consumedStartS0Col = headSrcRangeStartCol;
                        }
                        consumedEndS0Line = splitPosLine;
                        consumedEndS0Col = splitPosCol;

                        headSrcRangeStartLine = splitPosLine;
                        headSrcRangeStartCol = splitPosCol;

                        headLengthLine = remainingLenLine;
                        headLengthCol = remainingLenCol;
                    }
                    currentPosInS1Line = r2End.lineNumber;
                    currentPosInS1Col = r2End.column;
                    break;
                }

                if (!consumedStartS0Line)
                {
                    consumedStartS0Line = headSrcRangeStartLine;
                    consumedStartS0Col = headSrcRangeStartCol;
                }
                consumedEndS0Line = headSrcRangeEndLine;
                consumedEndS0Col = headSrcRangeEndCol;

                currentPosInS1Line = headEndInS1Line;
                currentPosInS1Col = headEndInS1Col;
                headHasValue = false;
            }

            if (consumedStartS0Line)
            {
                resultReplacements.push_back(TextReplacement(
                    Range(*consumedStartS0Line, *consumedStartS0Col, *consumedEndS0Line, *consumedEndS0Col), r2.text));
            }
            else
            {
                ensureHead();
                const int insertPosS0Line = headSrcRangeStartLine;
                const int insertPosS0Col = headSrcRangeStartCol;
                resultReplacements.push_back(TextReplacement(
                    Range(insertPosS0Line, insertPosS0Col, insertPosS0Line, insertPosS0Col), r2.text));
            }
        }

        while (true)
        {
            ensureHead();
            if (headIsInfinite)
            {
                break;
            }
            if (headText.has_value())
            {
                resultReplacements.push_back(TextReplacement(
                    Range(headSrcRangeStartLine, headSrcRangeStartCol, headSrcRangeEndLine, headSrcRangeEndCol),
                    *headText));
            }
            headHasValue = false;
        }

        return TextEdit(resultReplacements).normalize();
    }

    // 对位 toString(text)（textEdit.ts:582）。
    // 载体差异：TS 重载（undefined/string/AbstractText）→ C++ 双重载（无参 / QString / AbstractText）。
    QString toString() const
    {
        QStringList parts;
        for (const TextReplacement &edit : replacements)
        {
            parts.push_back(edit.toQString());
        }
        return parts.join(QLatin1Char('\n'));
    }

    QString toString(const QString &text) const { return toString(StringText(text)); }

    QString toString(const AbstractText &text) const
    {
        if (replacements.empty())
        {
            return QString();
        }

        const int maxLength = 10;
        QStringList parts;
        for (const TextReplacement &r : replacements)
        {
            const QString originalText = text.getValueOfRange(r.range);

            // Get text before the edit
            const Range beforeRange = Range::fromPositions(
                Position(std::max(1, r.range.startLineNumber - 1), 1), r.range.getStartPosition());
            QString beforeText = text.getValueOfRange(beforeRange);
            if (beforeText.size() > maxLength)
            {
                beforeText = QStringLiteral("...") + beforeText.mid(beforeText.size() - maxLength);
            }

            // Get text after the edit
            const Range afterRange =
                Range::fromPositions(r.range.getEndPosition(), Position(r.range.endLineNumber + 1, 1));
            QString afterText = text.getValueOfRange(afterRange);
            if (afterText.size() > maxLength)
            {
                afterText = afterText.left(maxLength) + QStringLiteral("...");
            }

            // Format the replaced text
            QString replacedText = originalText;
            if (replacedText.size() > maxLength)
            {
                const int halfMax = maxLength / 2;
                replacedText = replacedText.left(halfMax) + QStringLiteral("...") +
                               replacedText.mid(replacedText.size() - halfMax);
            }

            // Format the new text
            QString newText = r.text;
            if (newText.size() > maxLength)
            {
                const int halfMax = maxLength / 2;
                newText = newText.left(halfMax) + QStringLiteral("...") + newText.mid(newText.size() - halfMax);
            }

            if (replacedText.isEmpty())
            {
                // allow-any-unicode-next-line
                return QStringLiteral("%1❰%2❱%3").arg(beforeText, newText, afterText);
            }
            // allow-any-unicode-next-line
            return QStringLiteral("%1❰%2↦%3❱").arg(beforeText, replacedText, newText);
        }
        return parts.join(QLatin1Char('\n'));
    }

private:
    // 对位 mapRange 的局部函数 getStart/getEnd（textEdit.ts:105-111）。
    static Position getStart(const std::variant<Position, Range> &p)
    {
        if (const Position *pos = std::get_if<Position>(&p))
        {
            return *pos;
        }
        return std::get<Range>(p).getStartPosition();
    }

    static Position getEnd(const std::variant<Position, Range> &p)
    {
        if (const Position *pos = std::get_if<Position>(&p))
        {
            return *pos;
        }
        return std::get<Range>(p).getEndPosition();
    }
};

// ─── PositionOffsetTransformerBase 转换方法定义（载体差异后置区） ───
// 基准 positionToOffsetImpl.ts:33-49 的 4 个转换方法因 edits 类型在此处才完整，
// 定义后置到本文件（对应 TS Deps 运行时依赖注入的打破机制，见 positionToOffsetImpl.h 顶部）。

// 对位 getStringEdit(edit)（positionToOffsetImpl.ts:33）。
inline StringEdit PositionOffsetTransformerBase::getStringEdit(const TextEdit &edit) const
{
    std::vector<StringReplacement> edits;
    for (const TextReplacement &e : edit.replacements)
    {
        edits.push_back(getStringReplacement(e));
    }
    return StringEdit(edits);
}

// 对位 getStringReplacement(edit)（positionToOffsetImpl.ts:38）。
inline StringReplacement PositionOffsetTransformerBase::getStringReplacement(const TextReplacement &edit) const
{
    return StringReplacement(getOffsetRange(edit.range), edit.text);
}

// 对位 getTextReplacement(edit)（positionToOffsetImpl.ts:42）。
inline TextReplacement PositionOffsetTransformerBase::getTextReplacement(const StringReplacement &edit) const
{
    return TextReplacement(getRange(edit.replaceRange), edit.newText);
}

// 对位 getTextEdit(edit)（positionToOffsetImpl.ts:46）。
inline TextEdit PositionOffsetTransformerBase::getTextEdit(const StringEdit &edit) const
{
    std::vector<TextReplacement> edits;
    for (const StringReplacement &e : edit.replacements)
    {
        edits.push_back(getTextReplacement(e));
    }
    return TextEdit(edits);
}

// 对位 TextReplacement::toEdit()（textEdit.ts:697）。
inline TextEdit TextReplacement::toEdit() const { return TextEdit({*this}); }

} // namespace nextpilot::plotscope::editor::core
