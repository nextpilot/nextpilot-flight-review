#pragma once

// 对位 VSCode src/vs/editor/common/cursorEvents.ts：光标位置/选区变更事件与原因枚举。
// C++ 承载：const enum → enum class，枚举名与取值顺序逐字对齐。
//   CursorChangeReason.NotSet           → NotSet（cursorEvents.ts:16）
//   CursorChangeReason.Explicit         → Explicit（cursorEvents.ts:32）
//   CursorChangeReason.Paste/Undo/Redo  → Paste / Undo / Redo

#include "editor/common/core/position.h"
#include "editor/common/core/selection.h"

#include <QString>
#include <QVector>

#include <optional>

namespace nextpilot::plotscope::editor {

// 对位 CursorChangeReason（cursorEvents.ts:12）。
enum class CursorChangeReason
{
    // 对位 NotSet = 0。
    NotSet = 0,
    // 对位 ContentFlush = 1：model.setValue() 被调用。
    ContentFlush = 1,
    // 对位 RecoverFromMarkers = 2：模型被外部改写，光标按 marker 复原。
    RecoverFromMarkers = 2,
    // 对位 Explicit = 3：显式用户手势。
    Explicit = 3,
    // 对位 Paste = 4。
    Paste = 4,
    // 对位 Undo = 5。
    Undo = 5,
    // 对位 Redo = 6。
    Redo = 6,
};

// 对位 ICursorPositionChangedEvent（cursorEvents.ts:46）：光标位置变更事件。
struct ICursorPositionChangedEvent
{
    core::Position position;                    // 主光标位置
    QVector<core::Position> secondaryPositions; // 次要光标位置
    CursorChangeReason reason = CursorChangeReason::NotSet;
    QString source; // 触发来源：mouse / keyboard / api
};

// 对位 ICursorSelectionChangedEvent（cursorEvents.ts:65）：光标选区变更事件。
struct ICursorSelectionChangedEvent
{
    core::Selection selection;                    // 主选区
    QVector<core::Selection> secondarySelections; // 次要选区
    int modelVersionId = 0;
    std::optional<QVector<core::Selection>> oldSelections; // 基准 `Selection[] | null`
    int oldModelVersionId = 0;
    QString source;
    CursorChangeReason reason = CursorChangeReason::NotSet;
};

} // namespace nextpilot::plotscope::editor
