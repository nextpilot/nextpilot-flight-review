// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/hover/browser/markerHoverParticipant.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::hover_browser_markerHoverParticipant {

class MarkerHover;
class MarkerHoverParticipant;

// 对位 hover/browser/markerHoverParticipant.ts :41 class MarkerHover
class MarkerHover
{
public:
    std::any owner;
    std::any range;
    std::any marker;
};

// 对位 hover/browser/markerHoverParticipant.ts :64 class MarkerHoverParticipant
class MarkerHoverParticipant
{
public:
    std::any hoverOrdinal;
    std::any recentMarkerCodeActionsInfo;
    std::any editor;
    std::any fromUserGesture;
    std::any hoverPart;
    std::function<void()> dispose;
    std::any label;
    std::any commandId;
    std::function<void()> run;
    std::any iconClass;
    std::any x;
    std::any y;
    std::any width;
    std::any height;
};

} // namespace nextpilot::plotscope::editor::hover_browser_markerHoverParticipant
