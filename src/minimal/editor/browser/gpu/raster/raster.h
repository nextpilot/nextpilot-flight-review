// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/raster/raster.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_raster_raster {

struct IGlyphRasterizer;
struct IBoundingBox;
struct IRasterizedGlyph;

// 对位 gpu/raster/raster.ts :8 interface IGlyphRasterizer
struct IGlyphRasterizer
{
    double id;
    QString cacheKey;
    std::any chars;
    std::any tokenMetadata;
    std::any decorationStyleSetId;
    std::any colorMap;
};

// 对位 gpu/raster/raster.ts :42 interface IBoundingBox
struct IBoundingBox
{
    double left;
    double top;
    double right;
    double bottom;
};

// 对位 gpu/raster/raster.ts :56 interface IRasterizedGlyph
struct IRasterizedGlyph
{
    std::any source;
    std::any boundingBox;
    std::any originOffset;
    double fontBoundingBoxAscent;
    double fontBoundingBoxDescent;
};

} // namespace nextpilot::plotscope::editor::gpu_raster_raster
