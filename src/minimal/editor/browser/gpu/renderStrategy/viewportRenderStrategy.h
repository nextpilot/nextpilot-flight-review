// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/renderStrategy/viewportRenderStrategy.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_renderStrategy_viewportRenderStrategy {

// 对位 gpu/renderStrategy/viewportRenderStrategy.ts :28 const enum Constants
enum class Constants
{
    IndicesPerCell = 6,
    CellBindBufferCapacityIncrement = 32,
    CellBindBufferInitialCapacity = 63,
    FloatsPerEntry = 6,
    Offset_X = 0,
    Offset_Y = 1,
    Offset_Unused1 = 2,
    Offset_Unused2 = 3,
    GlyphIndex = 4,
    TextureIndex = 5,
    staleStartOffset = 6,
    staleByteCount = 7,
};

// 对位 gpu/renderStrategy/viewportRenderStrategy.ts :34 const enum CellBufferInfo
enum class CellBufferInfo
{
    FloatsPerEntry = 6,
    Offset_X = 0,
    Offset_Y = 1,
    Offset_Unused1 = 2,
    Offset_Unused2 = 3,
    GlyphIndex = 4,
    TextureIndex = 5,
};

class ViewportRenderStrategy;

// 对位 gpu/renderStrategy/viewportRenderStrategy.ts :48 class ViewportRenderStrategy
class ViewportRenderStrategy
{
public:
    std::any wgsl;
    std::any activeDoubleBufferIndex;
    std::any visibleObjectCount;
    std::any lastViewportLineCount;
    std::any scrollOffsetBindBuffer;
    std::any scrollOffsetValueBuffer;
    std::any scrollInitialized;
    std::any context;
    std::any viewGpuContext;
    std::any device;
    std::any glyphRasterizer;
    std::any label;
    std::any size;
    std::any usage;
    std::any default_;
};

} // namespace nextpilot::plotscope::editor::gpu_renderStrategy_viewportRenderStrategy
