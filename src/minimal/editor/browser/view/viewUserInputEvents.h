// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/view/viewUserInputEvents.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::view_viewUserInputEvents {

struct EventCallback;
class ViewUserInputEvents;

// 对位 view/viewUserInputEvents.ts :12 interface EventCallback
struct EventCallback
{
    // 类型别名式/标记接口
};

// 对位 view/viewUserInputEvents.ts :16 class ViewUserInputEvents
class ViewUserInputEvents
{
public:
    std::any onKeyDown;
    std::any onKeyUp;
    std::any onContextMenu;
    std::any onMouseMove;
    std::any onMouseLeave;
    std::any onMouseDown;
    std::any onMouseUp;
    std::any onMouseDrag;
    std::any onMouseDrop;
    std::any onMouseDropCanceled;
    std::any onMouseWheel;
    std::any coordinatesConverter;
    std::any event;
    std::any target;
    std::any viewZoneId;
    std::any positionBefore;
    std::any positionAfter;
    std::any position;
    std::any afterLineNumber;
};

} // namespace nextpilot::plotscope::editor::view_viewUserInputEvents
