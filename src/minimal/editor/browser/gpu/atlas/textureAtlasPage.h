// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/atlas/textureAtlasPage.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_atlas_textureAtlasPage {

class TextureAtlasPage;

// 对位 gpu/atlas/textureAtlasPage.ts :15 type AllocatorType
using AllocatorType = std::any;

// 对位 gpu/atlas/textureAtlasPage.ts :17 class TextureAtlasPage
class TextureAtlasPage
{
public:
    std::any version;
    std::any usedArea;
    std::any canvas;
    std::any glyphMap;
    std::any glyphInOrderSet;
    std::any allocator;
    std::any textureIndex;
    std::any pageSize;
    std::any allocatorType;
    std::any default_;
};

} // namespace nextpilot::plotscope::editor::gpu_atlas_textureAtlasPage
