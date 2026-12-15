#pragma once

// 对位 VSCode src/vs/editor/common/core/misc/textModelDefaults.ts 的
// EDITOR_MODEL_DEFAULTS。
// C++ 承载：constexpr 常量结构，键名与默认值逐字对位（textModelDefaults.ts:6-17）。

namespace nextpilot::plotscope::editor::core {

// 对位 EDITOR_MODEL_DEFAULTS（textModelDefaults.ts:6）。
struct EditorModelDefaults
{
    int tabSize = 4;
    int indentSize = 4;
    bool insertSpaces = true;
    bool detectIndentation = true;
    bool trimAutoWhitespace = true;
    bool largeFileOptimizations = true;
    struct BracketPairColorizationOptions
    {
        bool enabled = true;
        bool independentColorPoolPerBracketType = false;
    } bracketPairColorizationOptions;
};

inline constexpr EditorModelDefaults EDITOR_MODEL_DEFAULTS{};

} // namespace nextpilot::plotscope::editor::core
