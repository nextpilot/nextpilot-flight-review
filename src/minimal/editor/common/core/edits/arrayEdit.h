// 对位基准 1.148.0 src/vs/editor/common/core/edits/arrayEdit.ts（逐字移植，方法面全量）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "editor/common/core/edits/edit.h"
#include "editor/common/core/ranges/offsetRange.h"

#include <optional>
#include <vector>

namespace nextpilot::plotscope::editor::core {

// 对位 ArrayReplacement<T> 前向声明：基准 ArrayEdit 在 ArrayReplacement 之前定义。
// clang-format off
template <typename T>
class ArrayReplacement;
// clang-format on

/**
 * 对位 ArrayEdit<T>（arrayEdit.ts:13）：Represents a set of replacements to an array.
 * All these replacements are applied at once.
 */
// clang-format off
template <typename T>
class ArrayEdit : public BaseEdit<ArrayReplacement<T>, ArrayEdit<T>>
// clang-format on
{
public:
    using Base = BaseEdit<ArrayReplacement<T>, ArrayEdit<T>>;
    using Base::Base;

    // 对位 static readonly empty（arrayEdit.ts:14）。
    static ArrayEdit<T> empty() { return ArrayEdit<T>({}); }

    // 对位 static create<T>(replacements)（arrayEdit.ts:16）。
    static ArrayEdit<T> create(const std::vector<ArrayReplacement<T>> &replacements)
    {
        return ArrayEdit<T>(replacements);
    }

    // 对位 static single<T>(replacement)（arrayEdit.ts:20）。
    static ArrayEdit<T> single(const ArrayReplacement<T> &replacement) { return ArrayEdit<T>({replacement}); }

    // 对位 static replace<T>(range, replacement)（arrayEdit.ts:24）。
    static ArrayEdit<T> replace(const OffsetRange &range, const std::vector<T> &replacement)
    {
        return ArrayEdit<T>({ArrayReplacement<T>(range, replacement)});
    }

    // 对位 static insert<T>(offset, replacement)（arrayEdit.ts:28）。
    static ArrayEdit<T> insert(int offset, const std::vector<T> &replacement)
    {
        return ArrayEdit<T>({ArrayReplacement<T>(OffsetRange::emptyAt(offset), replacement)});
    }

    // 对位 static delete<T>(range)（arrayEdit.ts:32）。
    static ArrayEdit<T> delete_(const OffsetRange &range) { return ArrayEdit<T>({ArrayReplacement<T>(range, {})}); }

    // 对位 override _createNew(replacements)（arrayEdit.ts:36）。
    ArrayEdit<T> _createNewImpl(const std::vector<ArrayReplacement<T>> &replacements) const
    {
        return ArrayEdit<T>(replacements);
    }

    // 对位 apply(data)（arrayEdit.ts:40）。
    std::vector<T> apply(const std::vector<T> &data) const
    {
        std::vector<T> resultData;
        int pos = 0;
        for (const ArrayReplacement<T> &edit : this->replacements)
        {
            for (int i = pos; i < edit.replaceRange.start; i++)
            {
                resultData.push_back(data[static_cast<size_t>(i)]);
            }
            for (const T &v : edit.newValue)
            {
                resultData.push_back(v);
            }
            pos = edit.replaceRange.endExclusive;
        }
        for (size_t i = static_cast<size_t>(pos); i < data.size(); i++)
        {
            resultData.push_back(data[i]);
        }
        return resultData;
    }

    /**
     * 对位 inverse(baseVal)（arrayEdit.ts:55）：Creates an edit that reverts this edit.
     */
    ArrayEdit<T> inverse(const std::vector<T> &baseVal) const
    {
        std::vector<ArrayReplacement<T>> edits;
        int offset = 0;
        for (const ArrayReplacement<T> &e : this->replacements)
        {
            edits.push_back(ArrayReplacement<T>(
                OffsetRange::ofStartAndLength(e.replaceRange.start + offset, static_cast<int>(e.newValue.size())),
                std::vector<T>(baseVal.begin() + e.replaceRange.start, baseVal.begin() + e.replaceRange.endExclusive)));
            offset += static_cast<int>(e.newValue.size()) - e.replaceRange.length();
        }
        return ArrayEdit<T>(edits);
    }
};

// 对位 ArrayReplacement<T>（arrayEdit.ts:69）。
// clang-format off
template <typename T>
class ArrayReplacement : public BaseReplacement<ArrayReplacement<T>>
// clang-format on
{
public:
    using Self = ArrayReplacement<T>;
    using Base = BaseReplacement<Self>;
    using Base::replaceRange;

    // 对位 constructor(range, newValue)（arrayEdit.ts:70）。
    ArrayReplacement(const OffsetRange &range, const std::vector<T> &newValue) : Base(range), newValue(newValue) {}

    std::vector<T> newValue;

    // 对位 override equals(other)（arrayEdit.ts:77）：逐项 === 比较。
    bool equalsImpl(const Self &other) const
    {
        if (replaceRange.equals(other.replaceRange) && newValue.size() == other.newValue.size())
        {
            for (size_t i = 0; i < newValue.size(); i++)
            {
                if (!(newValue[i] == other.newValue[i]))
                {
                    return false;
                }
            }
            return true;
        }
        return false;
    }

    // 对位 getNewLength()（arrayEdit.ts:81）。
    int getNewLengthImpl() const { return static_cast<int>(newValue.size()); }

    // 对位 tryJoinTouching(other)（arrayEdit.ts:83）。
    std::optional<Self> tryJoinTouchingImpl(const Self &other) const
    {
        std::vector<T> joined = newValue;
        joined.insert(joined.end(), other.newValue.begin(), other.newValue.end());
        return Self(replaceRange.joinRightTouching(other.replaceRange), joined);
    }

    // 对位 slice(range, rangeInReplacement)（arrayEdit.ts:87）。
    Self sliceImpl(const OffsetRange &range, const std::optional<OffsetRange> &rangeInReplacement = std::nullopt) const
    {
        // 载体差异：基准 rangeInReplacement.slice(this.newValue) → OffsetRange::slice 语义
        //（offsetRange.ts:157 slice(arr) 已在本仓 OffsetRange 落地）。
        return Self(range, rangeInReplacement ? rangeInReplacement->slice(newValue) : newValue);
    }
};

} // namespace nextpilot::plotscope::editor::core
