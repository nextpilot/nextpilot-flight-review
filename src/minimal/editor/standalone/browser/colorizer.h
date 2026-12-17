// 本文件对位 VSCode 1.148.0 src/vs/editor/common/browser/colorizer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::browser_colorizer {

struct IColorizerOptions;
struct IColorizerElementOptions;
class Colorizer;

// 对位 browser/colorizer.ts :20 interface IColorizerOptions
struct IColorizerOptions
{
    std::optional<double> tabSize;
};

// 对位 browser/colorizer.ts :24 interface IColorizerElementOptions
struct IColorizerElementOptions
{
    std::optional<QString> theme;
    std::optional<QString> mimeType;
};

// 对位 browser/colorizer.ts :29 class Colorizer
class Colorizer
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::browser_colorizer
