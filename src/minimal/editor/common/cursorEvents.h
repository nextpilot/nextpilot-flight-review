#pragma once

// 对位 VSCode src/vs/editor/common/cursorEvents.ts 的 CursorChangeReason。
// C++ 承载：const enum → enum class，枚举名与取值顺序逐字对齐。
//   CursorChangeReason.NotSet           → NotSet（cursorEvents.ts:16）
//   CursorChangeReason.Explicit         → Explicit（cursorEvents.ts:32）
//   CursorChangeReason.Paste/Undo/Redo  → Paste / Undo / Redo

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

} // namespace nextpilot::plotscope::editor
