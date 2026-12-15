#pragma once

// 对位 VSCode src/vs/editor/common/core/ranges/rangeMapping.ts 的 RangeMapping /
// SingleRangeMapping / PositionOrRange。
// C++ 承载：mappings 为 std::vector；findLastMonotonous（基准 base/common/arraysFind.ts）
// 按同语义就地实现（登记见 lineRange.h 同款说明）。
//   RangeMapping.constructor（rangeMapping.ts:15）/ mapPosition（:18）/
//   mapRange（:30）/ reverse（:39）
//   SingleRangeMapping.constructor（:45）/ reverse（:51）/ toString（:55）
//   PositionOrRange.position/range（:62/65）/ constructor（:69）

#include <QString>

#include <optional>
#include <vector>

#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/text/textLength.h"

namespace nextpilot::plotscope::editor::core {

// 对位 PositionOrRange（rangeMapping.ts:60）：映射结果「或是位置或是区间」。
// 载体差异：TS 的静态工厂 position()/range() 与成员变量 position/range 同名，C++
// 不允许成员变量与成员函数同名——工厂改为转换构造函数，成员名保持逐字。
class PositionOrRange
{
public:
    // 对位 static position(position)（rangeMapping.ts:62）。
    explicit PositionOrRange(const Position &position) : position(position) {}
    // 对位 static range(range)（rangeMapping.ts:65）。
    explicit PositionOrRange(const Range &range) : range(range) {}

    // 对位 private constructor（rangeMapping.ts:69）。
    PositionOrRange(std::optional<Position> position, std::optional<Range> range)
        : position(std::move(position)), range(std::move(range))
    {
    }

    std::optional<Position> position;
    std::optional<Range> range;
};

// 对位 SingleRangeMapping（rangeMapping.ts:44）：单段 original → modified 映射。
class SingleRangeMapping
{
public:
    // 对位 constructor（rangeMapping.ts:45）。
    SingleRangeMapping(const Range &original, const Range &modified) : original(original), modified(modified) {}

    // 对位 reverse()（rangeMapping.ts:51）。
    SingleRangeMapping reverse() const { return SingleRangeMapping(modified, original); }

    // 对位 toString()（rangeMapping.ts:55）：Range.toString 本仓已裁剪（见 range.h），
    // 就地按基准 range.ts toString 格式 "[sl,sc -> el,ec]" 拼接。
    QString toString() const
    {
        return QStringLiteral("[%1,%2 -> %3,%4] -> [%5,%6 -> %7,%8]")
            .arg(original.startLineNumber)
            .arg(original.startColumn)
            .arg(original.endLineNumber)
            .arg(original.endColumn)
            .arg(modified.startLineNumber)
            .arg(modified.startColumn)
            .arg(modified.endLineNumber)
            .arg(modified.endColumn);
    }

    Range original;
    Range modified;
};

// 对位 RangeMapping（rangeMapping.ts:14）：一个文档到另一个文档的区间映射列表。
class RangeMapping
{
public:
    // 对位 constructor（rangeMapping.ts:15）。
    explicit RangeMapping(std::vector<SingleRangeMapping> mappings) : mappings(std::move(mappings)) {}

    // 对位 mapPosition(position)（rangeMapping.ts:18）：取 original 起点 ≤ position 的
    // 最后一段；落在段内映射为整段区间，段后按文本长度平移。
    PositionOrRange mapPosition(const Position &position) const
    {
        const SingleRangeMapping *mapping = nullptr;
        for (const SingleRangeMapping &m : mappings)
        {
            if (m.original.getStartPosition().isBeforeOrEqual(position))
            {
                mapping = &m;
            }
        }
        if (!mapping)
        {
            return PositionOrRange(position);
        }
        if (mapping->original.containsPosition(position))
        {
            return PositionOrRange(mapping->modified);
        }
        TextLength l = TextLength::betweenPositions(mapping->original.getEndPosition(), position);
        return PositionOrRange(l.addToPosition(mapping->modified.getEndPosition()));
    }

    // 对位 mapRange(range)（rangeMapping.ts:30）。
    Range mapRange(const Range &range) const
    {
        PositionOrRange start = mapPosition(range.getStartPosition());
        PositionOrRange end = mapPosition(range.getEndPosition());
        return Range::fromPositions(start.range ? start.range->getStartPosition() : *start.position,
                                    end.range ? end.range->getEndPosition() : *end.position);
    }

    // 对位 reverse()（rangeMapping.ts:39）。
    RangeMapping reverse() const
    {
        std::vector<SingleRangeMapping> reversed;
        reversed.reserve(mappings.size());
        for (const SingleRangeMapping &m : mappings)
        {
            reversed.push_back(m.reverse());
        }
        return RangeMapping(std::move(reversed));
    }

    std::vector<SingleRangeMapping> mappings;
};

} // namespace nextpilot::plotscope::editor::core
