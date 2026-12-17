// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/colorPicker/browser/colorPickerModel.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::colorPicker_browser_colorPickerModel {

class ColorPickerModel;

// 对位 colorPicker/browser/colorPickerModel.ts :11 class ColorPickerModel
class ColorPickerModel
{
public:
    std::any originalColor;
    std::any color;
    std::vector<std::any> colorPresentations;
    std::any onColorFlushed;
    std::any onDidChangeColor;
    std::any onDidChangePresentation;
};

} // namespace nextpilot::plotscope::editor::colorPicker_browser_colorPickerModel
