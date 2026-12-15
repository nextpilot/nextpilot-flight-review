// 对位基准 1.148.0 src/vs/editor/common/core/editOperation.ts（逐字移植）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "editor/common/core/position.h"
#include "editor/common/core/range.h"

#include <QString>

#include <optional>

namespace nextpilot::plotscope::editor::core {

/**
 * 对位 ISingleEditOperation（editOperation.ts:13）：
 * A single edit operation, that acts as a simple replace.
 * i.e. Replace text at `range` with `text` in model.
 */
struct ISingleEditOperation
{
    /**
     * 对位 range 字段（editOperation.ts:16）：The range to replace.
     * This can be empty to emulate a simple insert.
     */
    Range range;

    /**
     * 对位 text 字段（editOperation.ts:19）：The text to replace with.
     * This can be null to emulate a simple delete.
     * 载体差异：TS 的 string | null → C++ 用 optional<QString> 承载（nullopt = null）。
     */
    std::optional<QString> text;

    /**
     * 对位 forceMoveMarkers 字段（editOperation.ts:25）：This indicates that this operation
     * has "insert" semantics. i.e. forceMoveMarkers = true => if `range` is collapsed,
     * all markers at the position will be moved.
     */
    std::optional<bool> forceMoveMarkers;
};

// 对位 EditOperation（editOperation.ts:29）。
class EditOperation
{
public:
    // 对位 static insert(position, text)（editOperation.ts:31）。
    static ISingleEditOperation insert(const Position &position, const QString &text)
    {
        ISingleEditOperation op;
        op.range = Range(position.lineNumber, position.column, position.lineNumber, position.column);
        op.text = text;
        op.forceMoveMarkers = true;
        return op;
    }

    // 对位 static delete(range)（editOperation.ts:39）。
    static ISingleEditOperation delete_(const Range &range)
    {
        ISingleEditOperation op;
        op.range = range;
        op.text = std::nullopt;
        return op;
    }

    // 对位 static replace(range, text)（editOperation.ts:46）。
    static ISingleEditOperation replace(const Range &range, const std::optional<QString> &text)
    {
        ISingleEditOperation op;
        op.range = range;
        op.text = text;
        return op;
    }

    // 对位 static replaceMove(range, text)（editOperation.ts:53）。
    static ISingleEditOperation replaceMove(const Range &range, const std::optional<QString> &text)
    {
        ISingleEditOperation op;
        op.range = range;
        op.text = text;
        op.forceMoveMarkers = true;
        return op;
    }
};

} // namespace nextpilot::plotscope::editor::core
