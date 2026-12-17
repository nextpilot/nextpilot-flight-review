// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/atlas/atlas.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_atlas_atlas {

// 对位 gpu/atlas/atlas.ts :102 const enum UsagePreviewColors
enum class UsagePreviewColors
{
};

struct ITextureAtlasPageGlyph;
struct ITextureAtlasAllocator;
struct IReadableTextureAtlasPage;

// 对位 gpu/atlas/atlas.ts :13 interface ITextureAtlasPageGlyph
struct ITextureAtlasPageGlyph
{
    double pageIndex;
    double glyphIndex;
    double x;
    double y;
    double w;
    double h;
    double originOffsetX;
    double originOffsetY;
    double fontBoundingBoxAscent;
    double fontBoundingBoxDescent;
};

// 对位 gpu/atlas/atlas.ts :54 interface ITextureAtlasAllocator
struct ITextureAtlasAllocator
{
};

// 对位 gpu/atlas/atlas.ts :73 interface IReadableTextureAtlasPage
struct IReadableTextureAtlasPage
{
    double version;
    std::any usedArea;
    std::any glyphs;
    std::any source;
};

// 对位 gpu/atlas/atlas.ts :109 type GlyphMap
using GlyphMap = std::any;

} // namespace nextpilot::plotscope::editor::gpu_atlas_atlas
