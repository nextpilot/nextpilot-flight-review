// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/gpu.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_gpu {

// 对位 gpu/gpu.ts :12 const enum BindingId
enum class BindingId
{
    GlyphInfo = 0,
    Cells = 1,
    TextureSampler = 2,
    Texture = 3,
    LayoutInfoUniform = 4,
    AtlasDimensionsUniform = 5,
    ScrollOffset = 6,
};

struct IGpuRenderStrategy;

// 对位 gpu/gpu.ts :22 interface IGpuRenderStrategy
struct IGpuRenderStrategy
{
    QString type;
    QString wgsl;
    std::vector<std::any> bindGroupEntries;
    std::any glyphRasterizer;
};

} // namespace nextpilot::plotscope::editor::gpu_gpu
