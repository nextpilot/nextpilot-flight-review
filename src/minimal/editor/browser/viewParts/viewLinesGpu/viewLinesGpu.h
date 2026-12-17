// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/viewLinesGpu/viewLinesGpu.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_viewLinesGpu_viewLinesGpu {

// 对位 viewParts/viewLinesGpu/viewLinesGpu.ts :34 const enum GlyphStorageBufferInfo
enum class GlyphStorageBufferInfo
{
    Offset_TexturePosition = 0,
    Offset_TextureSize = 2,
    Offset_OriginPosition = 4,
};

class ViewLinesGpu;

// 对位 viewParts/viewLinesGpu/viewLinesGpu.ts :45 class ViewLinesGpu
class ViewLinesGpu
{
public:
    std::any canvas;
    std::optional<std::vector<std::any>> initViewportData;
    std::optional<std::any> lastViewportData;
    std::optional<std::any> lastViewLineOptions;
    std::any maxLineWidth;
    std::vector<std::any> atlasGpuTextureVersions;
    std::any glyphRasterizer;
    std::any renderStrategy;
    std::optional<std::function<void()>> rebuildBindGroup;
    std::any context;
    std::any viewGpuContext;
    std::any device;
    std::any format;
    std::any alphaMode;
    std::any view;
    std::any loadOp;
    std::any storeOp;
    std::any label;
    std::any colorAttachments;
    std::any size;
    std::any usage;
    std::any dimension;
    std::any code;
    std::any layout;
    std::any vertex;
    std::any buffers;
    std::any arrayStride;
    std::any attributes;
    std::any fragment;
    std::any targets;
    std::any blend;
    std::any color;
    std::any srcFactor;
    std::any dstFactor;
    std::any alpha;
    std::any entries;
    std::any binding;
    std::any magFilter;
    std::any minFilter;
    std::any texture;
    std::any origin;
    std::any x;
    std::any y;
    std::any z;
    std::any width;
    std::any height;
};

} // namespace nextpilot::plotscope::editor::viewParts_viewLinesGpu_viewLinesGpu
