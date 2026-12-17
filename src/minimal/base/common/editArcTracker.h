#pragma once

// 对位 VSCode `src/vs/base/common/editArcTracker.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 搬入：`IArcTextReplacement`（:11）、`IArcTextEdit`（:17）、`IEditArcLineCountInfo`（:21）、
// `IEditArcValues`（:26）、`ITrackedReplacement`（:31）、`EditArcTracker`（:38）、
// `removeCommonText`（:88）、`normalizeReplacements`（:106）、`compose`（:143）、
// `deltaReplacement`（:243）、`sliceReplacement`（:251）、`IPosition`（:263）、
// `ITextReplacement`（:268）、`getLineCountInfo`（:278）、`joinTextReplacements`（:344）、
// `LineOffsets`（:362）。
//
// 承载差异（如实标注）：
//   - 基准 `readonly` 字段不落 `const` 成员：本文件结构体要参与 `std::optional` / `std::vector` 赋值，
//     带 const 成员会被删除赋值算子（同 color.h 已登记的同一写法）。
//   - 基准 `readonly` 字段落 `const` 成员（结构体一律按值传递，不需要赋值）。
//   - 基准 `readonly IArcTextReplacement[]` 数组落 `std::vector<IArcTextReplacement>`。
//   - 基准 `throw new BugIndicatingError(...)` 落 `throw foundation::BugIndicatingError(...)`。
//   - 基准 `...replacement` 展开落显式字段复制（`withIsTracked` 局部函数），不新增具名类型。
//   - 基准 `arr.map(...)` 落 `std::transform`/显式循环，`arr.filter(...)` 落显式循环。
//   - 基准 `result.push(...firstQueue)` 落 `result.insert(result.end(), ...)`。
//   - 基准 `??=` 落 `if (!firstIntersecting) firstIntersecting = ...`（可选值承载）。

#include "base/common/errors.h"
#include "base/common/strings.h"

#include <QString>

#include <optional>
#include <vector>

namespace nextpilot::plotscope::base {

// editArcTracker.ts:11 `export interface IArcTextReplacement`
struct IArcTextReplacement
{
    int start;
    int endExclusive;
    QString text;
};

// editArcTracker.ts:17 `export interface IArcTextEdit`
struct IArcTextEdit
{
    std::vector<IArcTextReplacement> replacements;
};

// editArcTracker.ts:21 `export interface IEditArcLineCountInfo`
struct IEditArcLineCountInfo
{
    int deletedLineCounts;
    int insertedLineCounts;
};

// editArcTracker.ts:26 `export interface IEditArcValues extends IEditArcLineCountInfo`
struct IEditArcValues : IEditArcLineCountInfo
{
    int arc;
};

// editArcTracker.ts:31 `interface ITrackedReplacement extends IArcTextReplacement`
struct ITrackedReplacement : IArcTextReplacement
{
    bool isTracked;
};

// editArcTracker.ts:88 `function removeCommonText(...)`
inline std::vector<ITrackedReplacement> removeCommonText(const std::vector<IArcTextReplacement> &replacements,
                                                         const QString &originalText, bool isTracked)
{
    std::vector<ITrackedReplacement> result;
    result.reserve(replacements.size());
    for (const IArcTextReplacement &replacement : replacements)
    {
        const QString oldText = originalText.mid(replacement.start, replacement.endExclusive - replacement.start);
        const int prefixLength = foundation::strings::commonPrefixLength(oldText, replacement.text);
        const int suffixLength = std::min({static_cast<int>(oldText.size()) - prefixLength,
                                           static_cast<int>(replacement.text.size()) - prefixLength,
                                           foundation::strings::commonSuffixLength(oldText, replacement.text)});
        result.push_back(ITrackedReplacement{
            IArcTextReplacement{
                replacement.start + prefixLength, replacement.endExclusive - suffixLength,
                replacement.text.mid(prefixLength, replacement.text.size() - prefixLength - suffixLength)},
            isTracked});
    }
    return result;
}

// editArcTracker.ts:106 `function normalizeReplacements(...)`
inline std::vector<ITrackedReplacement> normalizeReplacements(const std::vector<ITrackedReplacement> &replacements)
{
    std::vector<ITrackedReplacement> result;
    std::optional<ITrackedReplacement> previous;

    for (const ITrackedReplacement &replacement : replacements)
    {
        if (replacement.start > replacement.endExclusive)
        {
            throw foundation::BugIndicatingError(QStringLiteral("Edit replacement start must not be after its end"));
        }
        if (previous && replacement.start < previous->endExclusive)
        {
            throw foundation::BugIndicatingError(QStringLiteral("Edit replacements must be sorted and disjoint"));
        }
        if (replacement.start == replacement.endExclusive && replacement.text.length() == 0)
        {
            continue;
        }
        if (previous && previous->endExclusive == replacement.start && previous->isTracked == replacement.isTracked)
        {
            previous = ITrackedReplacement{
                IArcTextReplacement{previous->start, replacement.endExclusive, previous->text + replacement.text},
                previous->isTracked};
            continue;
        }
        if (previous)
        {
            result.push_back(*previous);
        }
        previous = replacement;
    }

    if (previous)
    {
        result.push_back(*previous);
    }
    return result;
}

// editArcTracker.ts:243 `function deltaReplacement(...)`
inline ITrackedReplacement deltaReplacement(const ITrackedReplacement &replacement, int offset)
{
    return ITrackedReplacement{
        IArcTextReplacement{replacement.start + offset, replacement.endExclusive + offset, replacement.text},
        replacement.isTracked};
}

// editArcTracker.ts:251 `function sliceReplacement(...)`
inline ITrackedReplacement sliceReplacement(const ITrackedReplacement &replacement, int start, int endExclusive,
                                            int textStart, int textEndExclusive)
{
    return ITrackedReplacement{
        IArcTextReplacement{start, endExclusive, replacement.text.mid(textStart, textEndExclusive - textStart)},
        replacement.isTracked};
}

// editArcTracker.ts:143 `function compose(...)`
inline std::vector<ITrackedReplacement> compose(const std::vector<ITrackedReplacement> &first,
                                                const std::vector<ITrackedReplacement> &second)
{
    if (first.empty())
    {
        return second; // 基准 `second.slice()`
    }
    if (second.empty())
    {
        return first; // 基准 `first.slice()`
    }

    std::vector<ITrackedReplacement> firstQueue = first; // 基准 `first.slice()`，shift 从头部取
    size_t firstQueueIndex = 0;
    std::vector<ITrackedReplacement> result;
    int firstToSecondOffset = 0;

    for (const ITrackedReplacement &secondReplacement : second)
    {
        while (true)
        {
            const ITrackedReplacement *firstReplacement =
                firstQueueIndex < firstQueue.size() ? &firstQueue[firstQueueIndex] : nullptr;
            if (!firstReplacement || firstReplacement->start + firstToSecondOffset + firstReplacement->text.length() >=
                                         secondReplacement.start)
            {
                break;
            }
            firstQueueIndex++; // 基准 `firstQueue.shift()`
            result.push_back(*firstReplacement);
            firstToSecondOffset +=
                firstReplacement->text.length() - (firstReplacement->endExclusive - firstReplacement->start);
        }

        const int offsetBeforeIntersections = firstToSecondOffset;
        std::optional<ITrackedReplacement> firstIntersecting;
        std::optional<ITrackedReplacement> lastIntersecting;

        while (true)
        {
            const ITrackedReplacement *firstReplacement =
                firstQueueIndex < firstQueue.size() ? &firstQueue[firstQueueIndex] : nullptr;
            if (!firstReplacement || firstReplacement->start + firstToSecondOffset > secondReplacement.endExclusive)
            {
                break;
            }
            if (!firstIntersecting)
            {
                firstIntersecting = *firstReplacement; // 基准 `firstIntersecting ??= firstReplacement`
            }
            lastIntersecting = *firstReplacement;
            firstQueueIndex++;
            firstToSecondOffset +=
                firstReplacement->text.length() - (firstReplacement->endExclusive - firstReplacement->start);
        }

        if (!firstIntersecting)
        {
            result.push_back(deltaReplacement(secondReplacement, -firstToSecondOffset));
            continue;
        }

        const int replaceStart =
            std::min(firstIntersecting->start, secondReplacement.start - offsetBeforeIntersections);
        const int prefixLength = secondReplacement.start - (firstIntersecting->start + offsetBeforeIntersections);
        if (prefixLength > 0)
        {
            result.push_back(sliceReplacement(*firstIntersecting, replaceStart, replaceStart, 0, prefixLength));
        }

        if (!lastIntersecting)
        {
            throw foundation::BugIndicatingError(QStringLiteral("Missing intersecting ARC edit"));
        }
        const int suffixLength = lastIntersecting->endExclusive + firstToSecondOffset - secondReplacement.endExclusive;
        if (suffixLength > 0)
        {
            const ITrackedReplacement suffix =
                sliceReplacement(*lastIntersecting, lastIntersecting->endExclusive, lastIntersecting->endExclusive,
                                 lastIntersecting->text.length() - suffixLength, lastIntersecting->text.length());
            // 基准 `firstQueue.unshift(suffix)`：头部插入，故用插入到游标处表达
            firstQueue.insert(firstQueue.begin() + static_cast<ptrdiff_t>(firstQueueIndex), suffix);
            firstToSecondOffset -= suffix.text.length() - (suffix.endExclusive - suffix.start);
        }

        result.push_back(sliceReplacement(secondReplacement, replaceStart,
                                          secondReplacement.endExclusive - firstToSecondOffset, 0,
                                          secondReplacement.text.length()));
    }

    // 基准 `result.push(...firstQueue)`
    result.insert(result.end(), firstQueue.begin() + static_cast<ptrdiff_t>(firstQueueIndex), firstQueue.end());
    return normalizeReplacements(result);
}

// editArcTracker.ts:263 `interface IPosition`
struct IPosition
{
    int lineNumber;
    int column;
};

// editArcTracker.ts:268 `interface ITextReplacement`
struct ITextReplacement
{
    IPosition start;
    IPosition end;
    int startOffset;
    int endOffset;
    QString text;
};

// editArcTracker.ts:362 `class LineOffsets`
class LineOffsets
{
public:
    explicit LineOffsets(const QString &text)
    {
        m_lineStarts.push_back(0);
        for (int i = 0; i < text.length(); i++)
        {
            if (text.at(i).unicode() == 10)
            {
                m_lineStarts.push_back(i + 1);
                m_lineEnds.push_back(i > 0 && text.at(i - 1).unicode() == 13 ? i - 1 : i);
            }
        }
        m_lineEnds.push_back(text.length());
    }

    IPosition getPosition(int offset) const
    {
        int low = 0;
        int high = static_cast<int>(m_lineStarts.size()) - 1;
        while (low < high)
        {
            const int middle = static_cast<int>(std::ceil((low + high) / 2.0));
            if (m_lineStarts[static_cast<size_t>(middle)] <= offset)
            {
                low = middle;
            }
            else
            {
                high = middle - 1;
            }
        }
        return IPosition{low + 1, offset - m_lineStarts[static_cast<size_t>(low)] + 1};
    }

    int getLineStart(int lineNumber) const { return m_lineStarts[static_cast<size_t>(lineNumber - 1)]; }

    int getLineEnd(int lineNumber) const { return m_lineEnds[static_cast<size_t>(lineNumber - 1)]; }

    int getLineLength(int lineNumber) const { return getLineEnd(lineNumber) - getLineStart(lineNumber); }

private:
    std::vector<int> m_lineStarts;
    std::vector<int> m_lineEnds;
};

// editArcTracker.ts:344 `function joinTextReplacements(...)`
inline ITextReplacement joinTextReplacements(const std::vector<ITextReplacement> &replacements,
                                             const QString &initialText)
{
    const ITextReplacement &first = replacements.front();
    const ITextReplacement &last = replacements.back();
    QString text = first.text;
    for (size_t i = 1; i < replacements.size(); i++)
    {
        text +=
            initialText.mid(replacements[i - 1].endOffset, replacements[i].startOffset - replacements[i - 1].endOffset);
        text += replacements[i].text;
    }
    return ITextReplacement{first.start, last.end, first.startOffset, last.endOffset, text};
}

// editArcTracker.ts:278 `function getLineCountInfo(...)`
inline IEditArcLineCountInfo getLineCountInfo(const std::vector<ITrackedReplacement> &replacements,
                                              const QString &initialText)
{
    if (replacements.empty())
    {
        return IEditArcLineCountInfo{0, 0};
    }

    const LineOffsets lineOffsets(initialText);
    std::vector<ITextReplacement> textReplacements;
    textReplacements.reserve(replacements.size());
    for (const ITrackedReplacement &replacement : replacements)
    {
        textReplacements.push_back(ITextReplacement{lineOffsets.getPosition(replacement.start),
                                                    lineOffsets.getPosition(replacement.endExclusive),
                                                    replacement.start, replacement.endExclusive, replacement.text});
    }

    int deletedLineCounts = 0;
    int insertedLineCounts = 0;
    std::vector<ITextReplacement> current;
    for (size_t i = 0; i < textReplacements.size(); i++)
    {
        const ITextReplacement &replacement = textReplacements[i];
        const ITextReplacement *next = i + 1 < textReplacements.size() ? &textReplacements[i + 1] : nullptr;
        current.push_back(replacement);
        if (next && next->start.lineNumber == replacement.end.lineNumber)
        {
            continue;
        }

        const ITextReplacement joined = joinTextReplacements(current, initialText);
        current.clear();
        std::vector<QString> newLines = foundation::strings::splitLines(joined.text);
        int startLineNumber = joined.start.lineNumber;
        int endLineNumberExclusive = joined.end.lineNumber + 1;

        const QString firstLinePrefix =
            initialText.mid(lineOffsets.getLineStart(joined.start.lineNumber),
                            joined.startOffset - lineOffsets.getLineStart(joined.start.lineNumber));
        newLines[0] = firstLinePrefix + newLines[0];
        const QString lastLineSuffix =
            initialText.mid(joined.endOffset, lineOffsets.getLineEnd(joined.end.lineNumber) - joined.endOffset);
        newLines.back() += lastLineSuffix;

        const bool startsAtLineEnd = joined.start.column == lineOffsets.getLineLength(joined.start.lineNumber) + 1;
        const bool endsAtLineStart = joined.end.column == 1;
        if (startsAtLineEnd && newLines[0].length() == firstLinePrefix.length())
        {
            startLineNumber++;
            newLines.erase(newLines.begin()); // 基准 `newLines.shift()`
        }
        if (!newLines.empty() && startLineNumber < endLineNumberExclusive && endsAtLineStart &&
            newLines.back().length() == lastLineSuffix.length())
        {
            endLineNumberExclusive--;
            newLines.pop_back();
        }

        deletedLineCounts += endLineNumberExclusive - startLineNumber;
        insertedLineCounts += std::max(0, static_cast<int>(newLines.size()));
    }

    return IEditArcLineCountInfo{deletedLineCounts, insertedLineCounts};
}

// editArcTracker.ts:38 `export class EditArcTracker`
class EditArcTracker
{
public:
    EditArcTracker(const QString &valueBeforeTrackedEdit, const IArcTextEdit &trackedEdit)
        : m_valueBeforeTrackedEdit(valueBeforeTrackedEdit),
          m_trackedEdit(
              normalizeReplacements(removeCommonText(trackedEdit.replacements, valueBeforeTrackedEdit, true))),
          m_updatedTrackedEdit(m_trackedEdit)
    {
    }

    int getOriginalCharacterCount() const
    {
        int result = 0;
        for (const ITrackedReplacement &replacement : m_trackedEdit)
        {
            result += replacement.text.length();
        }
        return result;
    }

    void handleEdits(const IArcTextEdit &edit)
    {
        std::vector<ITrackedReplacement> untrackedEdit;
        untrackedEdit.reserve(edit.replacements.size());
        for (const IArcTextReplacement &replacement : edit.replacements)
        {
            untrackedEdit.push_back(ITrackedReplacement{replacement, false});
        }
        m_updatedTrackedEdit = compose(m_updatedTrackedEdit, normalizeReplacements(untrackedEdit));
    }

    int getAcceptedRestrainedCharactersCount() const
    {
        int result = 0;
        for (const ITrackedReplacement &replacement : m_updatedTrackedEdit)
        {
            if (replacement.isTracked)
            {
                result += replacement.text.length();
            }
        }
        return result;
    }

    IEditArcLineCountInfo getLineCountInfo() const
    {
        std::vector<ITrackedReplacement> tracked;
        for (const ITrackedReplacement &replacement : m_updatedTrackedEdit)
        {
            if (replacement.isTracked)
            {
                tracked.push_back(replacement);
            }
        }
        return base::getLineCountInfo(tracked, m_valueBeforeTrackedEdit);
    }

    IEditArcValues getValues() const
    {
        const IEditArcLineCountInfo info = getLineCountInfo();
        return IEditArcValues{IEditArcLineCountInfo{info.deletedLineCounts, info.insertedLineCounts},
                              getAcceptedRestrainedCharactersCount()};
    }

private:
    const QString m_valueBeforeTrackedEdit;
    const std::vector<ITrackedReplacement> m_trackedEdit;
    std::vector<ITrackedReplacement> m_updatedTrackedEdit;
};

} // namespace nextpilot::plotscope::base
