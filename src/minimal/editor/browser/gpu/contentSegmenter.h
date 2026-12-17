// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/contentSegmenter.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_contentSegmenter {

struct IContentSegmenter;
class AsciiContentSegmenter;
class GraphemeContentSegmenter;

// 对位 gpu/contentSegmenter.ts :11 interface IContentSegmenter
struct IContentSegmenter
{
};

// 对位 gpu/contentSegmenter.ts :22 function createContentSegmenter
inline std::any createContentSegmenter() { return {}; }

// 对位 gpu/contentSegmenter.ts :29 class AsciiContentSegmenter
class AsciiContentSegmenter
{
public:
    QString content;
};

// 对位 gpu/contentSegmenter.ts :49 class GraphemeContentSegmenter
class GraphemeContentSegmenter
{
public:
    std::vector<std::any> segments;
};

} // namespace nextpilot::plotscope::editor::gpu_contentSegmenter
