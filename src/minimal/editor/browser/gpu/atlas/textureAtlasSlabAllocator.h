// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/atlas/textureAtlasSlabAllocator.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_atlas_textureAtlasSlabAllocator {

struct TextureAtlasSlabAllocatorOptions;
class TextureAtlasSlabAllocator;
struct ITextureAtlasSlab;
struct ITextureAtlasSlabUnusedRect;

// 对位 gpu/atlas/textureAtlasSlabAllocator.ts :13 interface TextureAtlasSlabAllocatorOptions
struct TextureAtlasSlabAllocatorOptions
{
    std::optional<double> slabW;
    std::optional<double> slabH;
};

// 对位 gpu/atlas/textureAtlasSlabAllocator.ts :27 class TextureAtlasSlabAllocator
class TextureAtlasSlabAllocator
{
public:
    std::any ctx;
    std::vector<std::any> slabs;
    std::any activeSlabsByDims;
    std::vector<std::any> unusedRects;
    std::any openRegionsByHeight;
    std::any openRegionsByWidth;
    std::any allocatedGlyphs;
    double slabW;
    double slabH;
    double slabsPerRow;
    double slabsPerColumn;
    std::any canvas;
    std::any textureIndex;
    std::optional<std::any> options;
    std::any willReadFrequently;
    std::any w;
    std::any h;
    std::any x;
    std::any y;
    std::any entryW;
    std::any entryH;
    std::any count;
    std::any pageIndex;
    std::any glyphIndex;
    std::any originOffsetX;
    std::any originOffsetY;
    std::any fontBoundingBoxAscent;
    std::any fontBoundingBoxDescent;
};

// 对位 gpu/atlas/textureAtlasSlabAllocator.ts :413 interface ITextureAtlasSlab
struct ITextureAtlasSlab
{
    double x;
    double y;
    double entryH;
    double entryW;
    double count;
};

// 对位 gpu/atlas/textureAtlasSlabAllocator.ts :421 interface ITextureAtlasSlabUnusedRect
struct ITextureAtlasSlabUnusedRect
{
    double x;
    double y;
    double w;
    double h;
};

} // namespace nextpilot::plotscope::editor::gpu_atlas_textureAtlasSlabAllocator
