// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/hintsWidget/hoverParticipant.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_hintsWidget_hoverParticipant {

class InlineCompletionsHover;
class InlineCompletionsHoverParticipant;

// 对位 inlineCompletions/browser/hintsWidget/hoverParticipant.ts :24 class InlineCompletionsHover
class InlineCompletionsHover
{
public:
    std::any owner;
    std::any range;
    std::any controller;
};

// 对位 inlineCompletions/browser/hintsWidget/hoverParticipant.ts :40 class InlineCompletionsHoverParticipant
class InlineCompletionsHoverParticipant
{
public:
    std::any hoverOrdinal;
    std::any hideCopyButton;
    std::any editor;
    std::any owner;
    std::any comment;
    std::any hoverPart;
    std::any hoverElement;
    std::any context;
    std::function<void()> asyncRenderCallback;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_hintsWidget_hoverParticipant
