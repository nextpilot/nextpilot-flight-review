// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/dnd/browser/dnd.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::dnd_browser_dnd {

class DragAndDropController;

// 对位 dnd/browser/dnd.ts :32 class DragAndDropController
class DragAndDropController
{
public:
    std::any editor;
    std::any dragSelection;
    std::any dndDecorationIds;
    bool mouseDown;
    bool modifierPressed;
    std::any mouseStyle;
    std::any description;
    std::any className;
    std::any range;
    std::any options;
};

} // namespace nextpilot::plotscope::editor::dnd_browser_dnd
