// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/atlas/textureAtlasShelfAllocator.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_atlas_textureAtlasShelfAllocator {

class TextureAtlasShelfAllocator;
struct ITextureAtlasShelf;

// 对位 gpu/atlas/textureAtlasShelfAllocator.ts :15 class TextureAtlasShelfAllocator
class TextureAtlasShelfAllocator
{
public:
    std::any ctx;
    std::any currentRow;
    std::any x;
    std::any y;
    std::any h;
    std::any allocatedGlyphs;
    std::any canvas;
    std::any textureIndex;
    std::any willReadFrequently;
    std::any pageIndex;
    std::any glyphIndex;
    std::any w;
    std::any originOffsetX;
    std::any originOffsetY;
    std::any fontBoundingBoxAscent;
    std::any fontBoundingBoxDescent;
};

// 对位 gpu/atlas/textureAtlasShelfAllocator.ts :160 interface ITextureAtlasShelf
struct ITextureAtlasShelf
{
    double x;
    double y;
    double h;
};

} // namespace nextpilot::plotscope::editor::gpu_atlas_textureAtlasShelfAllocator
