// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/renderStrategy/fullFileRenderStrategy.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_renderStrategy_fullFileRenderStrategy {

// 对位 gpu/renderStrategy/fullFileRenderStrategy.ts :27 const enum Constants
enum class Constants
{
    IndicesPerCell = 6,
};

// 对位 gpu/renderStrategy/fullFileRenderStrategy.ts :31 const enum CellBufferInfo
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

class FullFileRenderStrategy;

// 对位 gpu/renderStrategy/fullFileRenderStrategy.ts :54 class FullFileRenderStrategy
class FullFileRenderStrategy
{
public:
    std::any wgsl;
    std::any activeDoubleBufferIndex;
    std::any upToDateLines;
    std::any visibleObjectCount;
    std::any finalRenderedLine;
    std::any scrollOffsetBindBuffer;
    std::any scrollOffsetValueBuffer;
    std::any scrollInitialized;
    std::any queuedBufferUpdates;
    std::any context;
    std::any viewGpuContext;
    std::any device;
    std::any glyphRasterizer;
    std::any label;
    std::any size;
    std::any usage;
    std::any default_;
};

} // namespace nextpilot::plotscope::editor::gpu_renderStrategy_fullFileRenderStrategy
