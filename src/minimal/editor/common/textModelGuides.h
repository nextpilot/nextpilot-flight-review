// 本文件对位 VSCode 1.148.0 src/vs/editor/common/textModelGuides.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::textModelGuides {

// 对位 textModelGuides.ts :33 enum HorizontalGuidesState
enum class HorizontalGuidesState
{
    Disabled = 0,
    EnabledForActive = 1,
    Enabled = 2,
};

struct IGuidesTextModelPart;
struct IActiveIndentGuideInfo;
struct BracketGuideOptions;
class IndentGuide;
class IndentGuideHorizontalLine;

// 对位 textModelGuides.ts :8 interface IGuidesTextModelPart
struct IGuidesTextModelPart
{
};

// 对位 textModelGuides.ts :27 interface IActiveIndentGuideInfo
struct IActiveIndentGuideInfo
{
    double startLineNumber;
    double endLineNumber;
    double indent;
};

// 对位 textModelGuides.ts :39 interface BracketGuideOptions
struct BracketGuideOptions
{
    bool includeInactive;
    std::any horizontalGuides;
    bool highlightActive;
};

// 对位 textModelGuides.ts :45 class IndentGuide
class IndentGuide
{
public:
    std::any visibleColumn;
    std::any column;
    std::any className;
    std::any horizontalLine;
    std::any forWrappedLinesAfterColumn;
    std::any forWrappedLinesBeforeOrAtColumn;
};

// 对位 textModelGuides.ts :67 class IndentGuideHorizontalLine
class IndentGuideHorizontalLine
{
public:
    std::any top;
    std::any endColumn;
};

} // namespace nextpilot::plotscope::editor::textModelGuides
