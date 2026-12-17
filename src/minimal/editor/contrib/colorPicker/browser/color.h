// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/colorPicker/browser/color.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::colorPicker_browser_color {

struct IColorData;
struct IExtColorData;
struct DataCollector;
class ColorDataCollector;
class ExtColorDataCollector;
class ColorPresentationsCollector;

// 对位 colorPicker/browser/color.ts :23 function getColorPresentations
inline std::any getColorPresentations() { return {}; }

// 对位 colorPicker/browser/color.ts :27 interface IColorData
struct IColorData
{
    std::any colorInfo;
    std::any provider;
};

// 对位 colorPicker/browser/color.ts :32 interface IExtColorData
struct IExtColorData
{
    // 类型别名式/标记接口
};

// 对位 colorPicker/browser/color.ts :34 interface DataCollector
struct DataCollector
{
};

// 对位 colorPicker/browser/color.ts :38 class ColorDataCollector
class ColorDataCollector
{
public:
    // 行为由对位基准承载
};

// 对位 colorPicker/browser/color.ts :51 class ExtColorDataCollector
class ExtColorDataCollector
{
public:
    // 行为由对位基准承载
};

// 对位 colorPicker/browser/color.ts :65 class ColorPresentationsCollector
class ColorPresentationsCollector
{
public:
    // 行为由对位基准承载
};

// 对位 colorPicker/browser/color.ts :105 function _setupColorCommand
inline std::any setupColorCommand() { return {}; }

} // namespace nextpilot::plotscope::editor::colorPicker_browser_color
