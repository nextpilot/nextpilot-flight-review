// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/decorationProvider.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::decorationProvider {

struct DecorationProvider;
class LineHeightChangingDecoration;
class LineFontChangingDecoration;

// 对位 decorationProvider.ts :9 interface DecorationProvider
struct DecorationProvider
{
};

// 对位 decorationProvider.ts :29 class LineHeightChangingDecoration
class LineHeightChangingDecoration
{
public:
    std::any ownerId;
    std::any decorationId;
    std::any lineNumber;
    std::any lineHeight;
};

// 对位 decorationProvider.ts :43 class LineFontChangingDecoration
class LineFontChangingDecoration
{
public:
    std::any ownerId;
    std::any decorationId;
    double lineNumber;
};

} // namespace nextpilot::plotscope::editor::decorationProvider
