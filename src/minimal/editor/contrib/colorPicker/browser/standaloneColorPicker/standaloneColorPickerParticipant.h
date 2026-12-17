// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/colorPicker/browser/standaloneColorPicker/standaloneColorPickerParticipant.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::colorPicker_browser_standaloneColorPicker_standaloneColorPickerParticipant {

class StandaloneColorPickerHover;
class StandaloneColorPickerRenderedParts;
class StandaloneColorPickerParticipant;

// 对位 colorPicker/browser/standaloneColorPicker/standaloneColorPickerParticipant.ts :23 class StandaloneColorPickerHover
class StandaloneColorPickerHover
{
public:
    std::any owner;
    std::any range;
    std::any model;
    std::any provider;
};

// 对位 colorPicker/browser/standaloneColorPicker/standaloneColorPickerParticipant.ts :36 class StandaloneColorPickerRenderedParts
class StandaloneColorPickerRenderedParts
{
public:
    std::any color;
    std::any colorPicker;
};

// 对位 colorPicker/browser/standaloneColorPicker/standaloneColorPickerParticipant.ts :75 class StandaloneColorPickerParticipant
class StandaloneColorPickerParticipant
{
public:
    std::any hoverOrdinal;
    std::any renderedParts;
    std::any editor;
};

} // namespace nextpilot::plotscope::editor::colorPicker_browser_standaloneColorPicker_standaloneColorPickerParticipant
