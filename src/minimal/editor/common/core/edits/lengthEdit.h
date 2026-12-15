// 对位基准 1.148.0 src/vs/editor/common/core/edits/lengthEdit.ts（逐字移植，方法面全量）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "editor/common/core/edits/edit.h"
#include "editor/common/core/ranges/offsetRange.h"

#include <QString>

#include <optional>
#include <vector>

namespace nextpilot::plotscope::editor::core {

// 对位 LengthReplacement 前向声明：基准 LengthEdit 在 LengthReplacement 之前定义。
class LengthReplacement;

/**
 * 对位 LengthEdit（lengthEdit.ts:12）：Like a normal edit, but only captures the length information.
 */
class LengthEdit : public BaseEdit<LengthReplacement, LengthEdit>
{
public:
    using Base = BaseEdit<LengthReplacement, LengthEdit>;
    using Base::Base;
    using Base::compose;

    // 对位 static readonly empty（lengthEdit.ts:13）。
    static LengthEdit empty() { return LengthEdit(std::vector<LengthReplacement>{}); }

    // 对位 static fromEdit(edit)（lengthEdit.ts:15）：基准形参 AnyEdit → C++ 泛化承载。
    // 载体差异：LengthReplacement 在本文件后部才完整，实现定义在文件尾。
    template <typename TReplacement, typename TEdit>
    static LengthEdit fromEdit(const BaseEdit<TReplacement, TEdit> &edit);

    // 对位 static create(replacements)（lengthEdit.ts:19）。
    static LengthEdit create(const std::vector<LengthReplacement> &replacements) { return LengthEdit(replacements); }

    // 对位 static single(replacement)（lengthEdit.ts:23）。载体差异：LengthReplacement 后置完整，定义在文件尾。
    static LengthEdit single(const LengthReplacement &replacement);

    // 对位 static replace(range, newLength)（lengthEdit.ts:27）。定义在文件尾。
    static LengthEdit replace(const OffsetRange &range, int newLength);

    // 对位 static insert(offset, newLength)（lengthEdit.ts:31）。定义在文件尾。
    static LengthEdit insert(int offset, int newLength);

    // 对位 static delete(range)（lengthEdit.ts:35）。定义在文件尾。
    static LengthEdit delete_(const OffsetRange &range);

    // 对位 static compose(edits)（lengthEdit.ts:39）。
    static LengthEdit compose(const std::vector<LengthEdit> &edits)
    {
        LengthEdit e = LengthEdit::empty();
        for (const LengthEdit &edit : edits)
        {
            e = e.compose(edit);
        }
        return e;
    }

    /**
     * 对位 inverse()（lengthEdit.ts:50）：Creates an edit that reverts this edit.
     * 载体差异：LengthReplacement 后置完整，定义在文件尾。
     */
    LengthEdit inverse() const;

    // 对位 override _createNew(replacements)（lengthEdit.ts:63）。
    LengthEdit _createNewImpl(const std::vector<LengthReplacement> &replacements) const
    {
        return LengthEdit(replacements);
    }

    // 对位 applyArray<T>(arr, fillItem)（lengthEdit.ts:67）：泛化到任意元素向量。
    // 载体差异：LengthReplacement 后置完整，模板体移到文件尾定义。
    template <typename T> std::vector<T> applyArray(const std::vector<T> &arr, const T &fillItem) const;
};

// 对位 LengthReplacement（lengthEdit.ts:97）。
class LengthReplacement : public BaseReplacement<LengthReplacement>
{
public:
    using Self = LengthReplacement;
    using Base = BaseReplacement<Self>;
    using Base::replaceRange;

    // 对位 static create(startOffset, endOffsetExclusive, newLength)（lengthEdit.ts:98）。
    static LengthReplacement create(int startOffset, int endOffsetExclusive, int newLength)
    {
        return LengthReplacement(OffsetRange(startOffset, endOffsetExclusive), newLength);
    }

    // 对位 constructor(range, newLength)（lengthEdit.ts:106）。
    LengthReplacement(const OffsetRange &range, int newLength) : Base(range), newLength(newLength) {}

    int newLength;

    // 对位 override equals(other)（lengthEdit.ts:113）。
    bool equalsImpl(const Self &other) const
    {
        return replaceRange.equals(other.replaceRange) && newLength == other.newLength;
    }

    // 对位 getNewLength()（lengthEdit.ts:117）。
    int getNewLengthImpl() const { return newLength; }

    // 对位 tryJoinTouching(other)（lengthEdit.ts:119）。
    std::optional<Self> tryJoinTouchingImpl(const Self &other) const
    {
        return Self(replaceRange.joinRightTouching(other.replaceRange), newLength + other.newLength);
    }

    // 对位 slice(range, rangeInReplacement)（lengthEdit.ts:123）。
    Self sliceImpl(const OffsetRange &range, const std::optional<OffsetRange> &rangeInReplacement = std::nullopt) const
    {
        return Self(range, rangeInReplacement ? rangeInReplacement->length() : newLength);
    }

    // 对位 override toString()（lengthEdit.ts:127）。
    QString toQString() const
    {
        return QStringLiteral("[%1, +%2) -> +%3}").arg(replaceRange.start).arg(replaceRange.length()).arg(newLength);
    }
};

// ─── 类外定义（载体差异后置区：LengthReplacement 在上方才完整） ───

// 对位 inverse()（lengthEdit.ts:50）。
inline LengthEdit LengthEdit::inverse() const
{
    std::vector<LengthReplacement> edits;
    int offset = 0;
    for (const LengthReplacement &e : replacements)
    {
        edits.push_back(LengthReplacement(OffsetRange::ofStartAndLength(e.replaceRange.start + offset, e.newLength),
                                          e.replaceRange.length()));
        offset += e.newLength - e.replaceRange.length();
    }
    return LengthEdit(edits);
}

// 对位 static single(replacement)（lengthEdit.ts:23）。
inline LengthEdit LengthEdit::single(const LengthReplacement &replacement) { return LengthEdit({replacement}); }

// 对位 static replace(range, newLength)（lengthEdit.ts:27）。
inline LengthEdit LengthEdit::replace(const OffsetRange &range, int newLength)
{
    return LengthEdit({LengthReplacement(range, newLength)});
}

// 对位 static insert(offset, newLength)（lengthEdit.ts:31）。
inline LengthEdit LengthEdit::insert(int offset, int newLength)
{
    return LengthEdit({LengthReplacement(OffsetRange::emptyAt(offset), newLength)});
}

// 对位 static delete(range)（lengthEdit.ts:35）。
inline LengthEdit LengthEdit::delete_(const OffsetRange &range) { return LengthEdit({LengthReplacement(range, 0)}); }

// 对位 static fromEdit 的类外定义（见上方载体差异说明）。
template <typename TReplacement, typename TEdit>
LengthEdit LengthEdit::fromEdit(const BaseEdit<TReplacement, TEdit> &edit)
{
    std::vector<LengthReplacement> replacements;
    for (const TReplacement &r : edit.replacements)
    {
        replacements.push_back(LengthReplacement(r.replaceRange, r.getNewLength()));
    }
    return LengthEdit(replacements);
}

// 对位 applyArray<T>(arr, fillItem)（lengthEdit.ts:67）：LengthReplacement 完整后才能访问成员。
template <typename T> std::vector<T> LengthEdit::applyArray(const std::vector<T> &arr, const T &fillItem) const
{
    std::vector<T> newArr(static_cast<size_t>(getNewDataLength(static_cast<int>(arr.size()))));

    int srcPos = 0;
    int dstPos = 0;

    for (const LengthReplacement &replacement : replacements)
    {
        // Copy items before the current replacement
        for (int i = srcPos; i < replacement.replaceRange.start; i++)
        {
            newArr[static_cast<size_t>(dstPos++)] = arr[static_cast<size_t>(i)];
        }

        // Skip the replaced items in the source array
        srcPos = replacement.replaceRange.endExclusive;

        // Fill with the provided fillItem for insertions
        for (int i = 0; i < replacement.newLength; i++)
        {
            newArr[static_cast<size_t>(dstPos++)] = fillItem;
        }
    }

    // Copy any remaining items from the original array
    while (srcPos < static_cast<int>(arr.size()))
    {
        newArr[static_cast<size_t>(dstPos++)] = arr[static_cast<size_t>(srcPos++)];
    }

    return newArr;
}

} // namespace nextpilot::plotscope::editor::core
