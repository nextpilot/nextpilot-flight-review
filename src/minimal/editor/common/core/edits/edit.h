// 对位基准 1.148.0 src/vs/editor/common/core/edits/edit.ts（逐字移植，方法面全量）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/errors.h"

#include "editor/common/core/ranges/offsetRange.h"

#include <QString>

#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::editor::core {

// 对位 BaseEdit<T, TEdit>（edit.ts:10）：TS 泛型抽象基类 → C++ CRTP 静态多态承载。
// 载体差异：
// - TS 泛型参数 TEdit（子类自引用）→ CRTP Derived 派生类类型；
// - 派生类的抽象方法实现统一加 Impl 后缀（_createNewImpl 等），基类公开方法名与基准逐字一致；
// - TS 的 readonly replacements 数组 → std::vector 值语义；
// - compose 中的队列 shift/unshift → std::vector erase/insert，指针复用改为值拷贝（防失效）。
// clang-format off
template <typename TReplacement, typename Derived>
class BaseEdit
// clang-format on
{
public:
    // 对位 constructor(replacements)（edit.ts:11）：校验不重叠且已排序。
    explicit BaseEdit(const std::vector<TReplacement> &replacements) : replacements(replacements)
    {
        int lastEndEx = -1;
        for (const TReplacement &replacement : this->replacements)
        {
            if (!(replacement.replaceRange.start >= lastEndEx))
            {
                throw foundation::BugIndicatingError(
                    QStringLiteral("Edits must be disjoint and sorted. Found %1 after %2")
                        .arg(replacement.toQString())
                        .arg(lastEndEx));
            }
            lastEndEx = replacement.replaceRange.endExclusive;
        }
    }

    std::vector<TReplacement> replacements;

    // 对位 abstract _createNew(replacements)（edit.ts:29）：CRTP 静态分发到派生类 _createNewImpl。
    Derived _createNew(const std::vector<TReplacement> &newReplacements) const
    {
        return static_cast<const Derived *>(this)->_createNewImpl(newReplacements);
    }

    /**
     * 对位 equals(other)（edit.ts:37）：当且仅当本编辑与给定编辑结构相等。
     * 注意这不意味着它们对给定输入有相同效果！见 .normalize()。
     */
    bool equals(const Derived &other) const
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

    // 对位 toString()（edit.ts:46）。载体差异：QString 形式。
    QString toQString() const
    {
        QStringList edits;
        for (const TReplacement &e : replacements)
        {
            edits.push_back(e.toQString());
        }
        return QStringLiteral("[%1]").arg(edits.join(QStringLiteral(", ")));
    }

    /**
     * 对位 normalize()（edit.ts:64）：移除空替换、合并相触替换（若替换允许合并）。
     * 不变量：
     * (forall base: TEdit.apply(base).equals(other.apply(base))) <-> this.normalize().equals(other.normalize())
     */
    Derived normalize() const
    {
        std::vector<TReplacement> newReplacements;
        std::optional<TReplacement> lastReplacement;
        for (const TReplacement &r : replacements)
        {
            if (r.getNewLength() == 0 && r.replaceRange.length() == 0)
            {
                continue;
            }
            if (lastReplacement && lastReplacement->replaceRange.endExclusive == r.replaceRange.start)
            {
                const std::optional<TReplacement> joined = lastReplacement->tryJoinTouching(r);
                if (joined)
                {
                    lastReplacement = joined;
                    continue;
                }
            }

            if (lastReplacement)
            {
                newReplacements.push_back(*lastReplacement);
            }
            lastReplacement = r;
        }

        if (lastReplacement)
        {
            newReplacements.push_back(*lastReplacement);
        }
        return _createNew(newReplacements);
    }

    /**
     * 对位 compose(other)（edit.ts:101）：把两个编辑合并成一个有相同效果的编辑。
     * 不变量：other.apply(this.apply(s0)) = this.compose(other).apply(s0)
     */
    Derived compose(const Derived &other) const
    {
        const Derived edits1 = normalize();
        const Derived edits2 = other.normalize();

        if (edits1.isEmpty())
        {
            return edits2;
        }
        if (edits2.isEmpty())
        {
            return edits1;
        }

        std::vector<TReplacement> edit1Queue = edits1.replacements;
        std::vector<TReplacement> result;

        int edit1ToEdit2 = 0;

        for (const TReplacement &r2 : edits2.replacements)
        {
            // Copy over edit1 unmodified until it touches edit2.
            while (true)
            {
                if (edit1Queue.empty())
                {
                    break;
                }
                const TReplacement r1 = edit1Queue.front();
                if (r1.replaceRange.start + edit1ToEdit2 + r1.getNewLength() >= r2.replaceRange.start)
                {
                    break;
                }
                edit1Queue.erase(edit1Queue.begin());

                result.push_back(r1);
                edit1ToEdit2 += r1.getNewLength() - r1.replaceRange.length();
            }

            const int firstEdit1ToEdit2 = edit1ToEdit2;
            std::optional<TReplacement> firstIntersecting; // or touching
            std::optional<TReplacement> lastIntersecting;  // or touching

            while (true)
            {
                if (edit1Queue.empty())
                {
                    break;
                }
                const TReplacement r1 = edit1Queue.front();
                if (r1.replaceRange.start + edit1ToEdit2 > r2.replaceRange.endExclusive)
                {
                    break;
                }
                // else we intersect, because the new end of edit1 is after or equal to our start

                if (!firstIntersecting)
                {
                    firstIntersecting = r1;
                }
                lastIntersecting = r1;
                edit1Queue.erase(edit1Queue.begin());

                edit1ToEdit2 += r1.getNewLength() - r1.replaceRange.length();
            }

            if (!firstIntersecting)
            {
                result.push_back(r2.delta(-edit1ToEdit2));
            }
            else
            {
                const int newReplaceRangeStart =
                    std::min(firstIntersecting->replaceRange.start, r2.replaceRange.start - firstEdit1ToEdit2);

                const int prefixLength =
                    r2.replaceRange.start - (firstIntersecting->replaceRange.start + firstEdit1ToEdit2);
                if (prefixLength > 0)
                {
                    const TReplacement prefix = firstIntersecting->slice(OffsetRange::emptyAt(newReplaceRangeStart),
                                                                         OffsetRange(0, prefixLength));
                    result.push_back(prefix);
                }
                if (!lastIntersecting)
                {
                    throw foundation::BugIndicatingError(
                        QStringLiteral("Invariant violation: lastIntersecting is undefined"));
                }
                const int suffixLength =
                    (lastIntersecting->replaceRange.endExclusive + edit1ToEdit2) - r2.replaceRange.endExclusive;
                if (suffixLength > 0)
                {
                    const TReplacement e = lastIntersecting->slice(
                        OffsetRange::ofStartAndLength(lastIntersecting->replaceRange.endExclusive, 0),
                        OffsetRange(lastIntersecting->getNewLength() - suffixLength, lastIntersecting->getNewLength()));
                    edit1Queue.insert(edit1Queue.begin(), e);
                    edit1ToEdit2 -= e.getNewLength() - e.replaceRange.length();
                }

                const OffsetRange newReplaceRange(newReplaceRangeStart, r2.replaceRange.endExclusive - edit1ToEdit2);
                const TReplacement middle = r2.slice(newReplaceRange, OffsetRange(0, r2.getNewLength()));
                result.push_back(middle);
            }
        }

        while (true)
        {
            if (edit1Queue.empty())
            {
                break;
            }
            const TReplacement item = edit1Queue.front();
            edit1Queue.erase(edit1Queue.begin());
            result.push_back(item);
        }

        return _createNew(result).normalize();
    }

    // 对位 decomposeSplit(shouldBeInE1)（edit.ts:187）。
    template <typename F> std::pair<Derived, Derived> decomposeSplit(F shouldBeInE1) const
    {
        std::vector<TReplacement> e1;
        std::vector<TReplacement> e2;

        int e2delta = 0;
        for (const TReplacement &edit : replacements)
        {
            if (shouldBeInE1(edit))
            {
                e1.push_back(edit);
                e2delta += edit.getNewLength() - edit.replaceRange.length();
            }
            else
            {
                e2.push_back(edit.slice(edit.replaceRange.delta(e2delta), OffsetRange(0, edit.getNewLength())));
            }
        }
        return {_createNew(e1), _createNew(e2)};
    }

    /**
     * 对位 getNewRanges()（edit.ts:206）：返回每个替换在应用后值中的区间。
     */
    std::vector<OffsetRange> getNewRanges() const
    {
        std::vector<OffsetRange> ranges;
        int offset = 0;
        for (const TReplacement &e : replacements)
        {
            ranges.push_back(OffsetRange::ofStartAndLength(e.replaceRange.start + offset, e.getNewLength()));
            offset += e.getLengthDelta();
        }
        return ranges;
    }

    // 对位 getJoinedReplaceRange()（edit.ts:216）。
    std::optional<OffsetRange> getJoinedReplaceRange() const
    {
        if (replacements.empty())
        {
            return std::nullopt;
        }
        return replacements.front().replaceRange.join(replacements.back().replaceRange);
    }

    // 对位 isEmpty()（edit.ts:223）。
    bool isEmpty() const { return replacements.empty(); }

    // 对位 getLengthDelta()（edit.ts:227）。
    int getLengthDelta() const
    {
        int sum = 0;
        for (const TReplacement &replacement : replacements)
        {
            sum += replacement.getLengthDelta();
        }
        return sum;
    }

    // 对位 getNewDataLength(dataLength)（edit.ts:231）。
    int getNewDataLength(int dataLength) const { return dataLength + getLengthDelta(); }

    // 对位 applyToOffset(originalOffset)（edit.ts:235）。
    int applyToOffset(int originalOffset) const
    {
        int accumulatedDelta = 0;
        for (const TReplacement &r : replacements)
        {
            if (r.replaceRange.start <= originalOffset)
            {
                if (originalOffset < r.replaceRange.endExclusive)
                {
                    // the offset is in the replaced range
                    return r.replaceRange.start + accumulatedDelta;
                }
                accumulatedDelta += r.getNewLength() - r.replaceRange.length();
            }
            else
            {
                break;
            }
        }
        return originalOffset + accumulatedDelta;
    }

    // 对位 applyToOffsetRange(originalRange)（edit.ts:251）。
    OffsetRange applyToOffsetRange(const OffsetRange &originalRange) const
    {
        return OffsetRange(applyToOffset(originalRange.start), applyToOffset(originalRange.endExclusive));
    }

    // 对位 applyInverseToOffset(postEditsOffset)（edit.ts:258）。
    int applyInverseToOffset(int postEditsOffset) const
    {
        int accumulatedDelta = 0;
        for (const TReplacement &edit : replacements)
        {
            const int editLength = edit.getNewLength();
            if (edit.replaceRange.start <= postEditsOffset - accumulatedDelta)
            {
                if (postEditsOffset - accumulatedDelta < edit.replaceRange.start + editLength)
                {
                    // the offset is in the replaced range
                    return edit.replaceRange.start;
                }
                accumulatedDelta += editLength - edit.replaceRange.length();
            }
            else
            {
                break;
            }
        }
        return postEditsOffset - accumulatedDelta;
    }

    /**
     * 对位 applyToOffsetOrUndefined(originalOffset)（edit.ts:278）：originalOffset 落在某编辑内返回 nullopt。
     */
    std::optional<int> applyToOffsetOrUndefined(int originalOffset) const
    {
        int accumulatedDelta = 0;
        for (const TReplacement &edit : replacements)
        {
            if (edit.replaceRange.start <= originalOffset)
            {
                if (originalOffset < edit.replaceRange.endExclusive)
                {
                    // the offset is in the replaced range
                    return std::nullopt;
                }
                accumulatedDelta += edit.getNewLength() - edit.replaceRange.length();
            }
            else
            {
                break;
            }
        }
        return originalOffset + accumulatedDelta;
    }

    /**
     * 对位 applyToOffsetRangeOrUndefined(originalRange)（edit.ts:297）。
     */
    std::optional<OffsetRange> applyToOffsetRangeOrUndefined(const OffsetRange &originalRange) const
    {
        const std::optional<int> start = applyToOffsetOrUndefined(originalRange.start);
        if (!start)
        {
            return std::nullopt;
        }
        const std::optional<int> end = applyToOffsetOrUndefined(originalRange.endExclusive);
        if (!end)
        {
            return std::nullopt;
        }
        return OffsetRange(*start, *end);
    }
};

// 对位 BaseReplacement<TSelf>（edit.ts:310）：TS 泛型抽象基类 → CRTP 承载。
// 约定：派生类实现方法加 Impl 后缀（getNewLengthImpl/tryJoinTouchingImpl/sliceImpl/equalsImpl），
// 基类公开方法名与基准逐字一致并静态分发。
// clang-format off
template <typename TSelf>
class BaseReplacement
// clang-format on
{
public:
    /**
     * 对位 constructor(replaceRange)（edit.ts:311）：The range to be replaced.
     */
    explicit BaseReplacement(const OffsetRange &replaceRange) : replaceRange(replaceRange) {}

    OffsetRange replaceRange;

    // 对位 abstract getNewLength()（edit.ts:318）。
    int getNewLength() const { return static_cast<const TSelf *>(this)->getNewLengthImpl(); }

    /**
     * 对位 abstract tryJoinTouching(other)（edit.ts:323）。
     * Precondition: TEdit.range.endExclusive === other.range.start
     */
    std::optional<TSelf> tryJoinTouching(const TSelf &other) const
    {
        return static_cast<const TSelf *>(this)->tryJoinTouchingImpl(other);
    }

    // 对位 abstract slice(newReplaceRange, rangeInReplacement)（edit.ts:325）。
    TSelf slice(const OffsetRange &newReplaceRange,
                const std::optional<OffsetRange> &rangeInReplacement = std::nullopt) const
    {
        return static_cast<const TSelf *>(this)->sliceImpl(newReplaceRange, rangeInReplacement);
    }

    // 对位 delta(offset)（edit.ts:327）。
    TSelf delta(int offset) const { return slice(replaceRange.delta(offset), OffsetRange(0, getNewLength())); }

    // 对位 getLengthDelta()（edit.ts:331）。
    int getLengthDelta() const { return getNewLength() - replaceRange.length(); }

    // 对位 abstract equals(other)（edit.ts:335）。
    bool equals(const TSelf &other) const { return static_cast<const TSelf *>(this)->equalsImpl(other); }

    // 对位 toString()（edit.ts:337）。
    QString toQString() const
    {
        return QStringLiteral("{ %1 -> %2 }").arg(replaceRange.toString()).arg(getNewLength());
    }

    // 对位 get isEmpty（edit.ts:341）。
    bool isEmpty() const { return getNewLength() == 0 && replaceRange.length() == 0; }

    // 对位 getRangeAfterReplace()（edit.ts:345）。
    OffsetRange getRangeAfterReplace() const
    {
        return OffsetRange(replaceRange.start, replaceRange.start + getNewLength());
    }
};

// 对位 AnyEdit/AnyReplacement（edit.ts:350-351）：TS 顶层泛型别名。
// AnyReplacement = BaseReplacement<AnyReplacement>（自引用别名）；C++ 以 void 占位表达递归别名的顶层，
// 具体静态类型由模板形参承担（见 lengthEdit.h 的 fromEdit 泛化形参）。
using AnyReplacement = BaseReplacement<void>;
using AnyEdit = BaseEdit<AnyReplacement, void>;

// 对位 Edit<T extends BaseReplacement<T>>（edit.ts:353）。
// clang-format off
template <typename T>
class Edit : public BaseEdit<T, Edit<T>>
// clang-format on
{
public:
    using Base = BaseEdit<T, Edit<T>>;
    using Base::Base;

    /**
     * 对位 constructor 注释（edit.ts:354-356）：Represents a set of edits.
     * All these edits are applied at once.
     */

    // 对位 static readonly empty（edit.ts:358）。
    static Edit<T> empty() { return Edit<T>({}); }

    // 对位 static create<T>(replacements)（edit.ts:360）。
    static Edit<T> create(const std::vector<T> &replacements) { return Edit<T>(replacements); }

    // 对位 static single<T>(replacement)（edit.ts:364）。
    static Edit<T> single(const T &replacement) { return Edit<T>({replacement}); }

    // 对位 override _createNew(replacements)（edit.ts:368）→ CRTP 内部实现名。
    Edit<T> _createNewImpl(const std::vector<T> &replacements) const { return Edit<T>(replacements); }
};

// 对位 AnnotationReplacement<TAnnotation>（edit.ts:373）。
// clang-format off
template <typename TAnnotation>
class AnnotationReplacement : public BaseReplacement<AnnotationReplacement<TAnnotation>>
// clang-format on
{
public:
    using Self = AnnotationReplacement<TAnnotation>;
    using Base = BaseReplacement<Self>;
    using Base::replaceRange;

    // 对位 constructor(range, newLength, annotation)（edit.ts:374）。
    AnnotationReplacement(const OffsetRange &range, int newLength, const TAnnotation &annotation)
        : Base(range), newLength(newLength), annotation(annotation)
    {
    }

    int newLength;
    TAnnotation annotation;

    // 对位 override equals(other)（edit.ts:382）：annotation 按 === 语义（值相等比较）。
    bool equalsImpl(const Self &other) const
    {
        return replaceRange.equals(other.replaceRange) && newLength == other.newLength &&
               annotation == other.annotation;
    }

    // 对位 getNewLength()（edit.ts:386）。
    int getNewLengthImpl() const { return newLength; }

    // 对位 tryJoinTouching(other)（edit.ts:388）。
    std::optional<Self> tryJoinTouchingImpl(const Self &other) const
    {
        if (!(annotation == other.annotation))
        {
            return std::nullopt;
        }
        return Self(replaceRange.joinRightTouching(other.replaceRange), newLength + other.newLength, annotation);
    }

    // 对位 slice(range, rangeInReplacement)（edit.ts:395）。
    Self sliceImpl(const OffsetRange &range, const std::optional<OffsetRange> &rangeInReplacement = std::nullopt) const
    {
        return Self(range, rangeInReplacement ? rangeInReplacement->length() : newLength, annotation);
    }
};

} // namespace nextpilot::plotscope::editor::core
