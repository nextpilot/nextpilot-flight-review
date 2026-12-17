// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/atlas/textureAtlas.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_atlas_textureAtlas {

struct ITextureAtlasOptions;
class TextureAtlas;

// 对位 gpu/atlas/textureAtlas.ts :22 interface ITextureAtlasOptions
struct ITextureAtlasOptions
{
    std::optional<std::any> allocatorType;
};

// 对位 gpu/atlas/textureAtlas.ts :26 class TextureAtlas
class TextureAtlas
{
public:
    std::optional<std::vector<QString>> colorMap;
    std::any warmUpTask;
    std::any allocatorType;
    std::vector<std::any> pages;
    double pageSize;
    std::any glyphPageIndex;
    std::any maxTextureSize;
    std::any options;
    std::any decorationStyleCache;
};

} // namespace nextpilot::plotscope::editor::gpu_atlas_textureAtlas
