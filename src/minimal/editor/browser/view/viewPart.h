// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/view/viewPart.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::view_viewPart {

// 对位 view/viewPart.ts :34 const enum PartFingerprint
enum class PartFingerprint
{
    None = 0,
    ContentWidgets = 1,
    OverflowingContentWidgets = 2,
    OverflowGuard = 3,
    OverlayWidgets = 4,
    OverflowingOverlayWidgets = 5,
    ScrollableElement = 6,
    TextArea = 7,
    ViewLines = 8,
    Minimap = 9,
    ViewLinesGpu = 10,
};

class ViewPart;
class PartFingerprints;

// 对位 view/viewPart.ts :12 class ViewPart
class ViewPart
{
public:
    std::any context;
};

// 对位 view/viewPart.ts :48 class PartFingerprints
class PartFingerprints
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::view_viewPart
