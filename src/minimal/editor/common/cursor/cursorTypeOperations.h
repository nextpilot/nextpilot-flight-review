// 本文件对位 VSCode 1.148.0 src/vs/editor/common/cursor/cursorTypeOperations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::cursorTypeOperations {

class TypeOperations;
class CompositionOutcome;

// 对位 cursorTypeOperations.ts :16 class TypeOperations
class TypeOperations
{
public:
    std::any isUnshift;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any useTabStops;
    std::any autoIndent;
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
    std::any deletedText;
    std::any deletedSelectionStart;
    std::any deletedSelectionEnd;
    std::any insertedText;
    std::any insertedSelectionStart;
    std::any insertedSelectionEnd;
    std::any insertedTextRange;
};

// 对位 cursorTypeOperations.ts :205 class CompositionOutcome
class CompositionOutcome
{
public:
    std::any deletedText;
    std::any deletedSelectionStart;
    std::any deletedSelectionEnd;
    std::any insertedText;
    std::any insertedSelectionStart;
    std::any insertedSelectionEnd;
    std::any insertedTextRange;
};

} // namespace nextpilot::plotscope::editor::cursorTypeOperations
