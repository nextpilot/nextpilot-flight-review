// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/css/decorationStyleCache.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_css_decorationStyleCache {

struct IDecorationStyleSet;
struct IDecorationStyleCacheEntry;
class DecorationStyleCache;

// 对位 gpu/css/decorationStyleCache.ts :8 interface IDecorationStyleSet
struct IDecorationStyleSet
{
    std::any color;
    std::any bold;
    std::any opacity;
    std::any strikethrough;
    std::any strikethroughThickness;
    std::any strikethroughColor;
};

// 对位 gpu/css/decorationStyleCache.ts :35 interface IDecorationStyleCacheEntry
struct IDecorationStyleCacheEntry
{
    double id;
};

// 对位 gpu/css/decorationStyleCache.ts :42 class DecorationStyleCache
class DecorationStyleCache
{
public:
    std::any color;
    std::any bold;
    std::any opacity;
    std::any strikethrough;
    std::any strikethroughThickness;
    std::any strikethroughColor;
};

} // namespace nextpilot::plotscope::editor::gpu_css_decorationStyleCache
