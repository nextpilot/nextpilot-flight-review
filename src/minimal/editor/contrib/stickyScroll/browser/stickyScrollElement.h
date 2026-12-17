// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/stickyScroll/browser/stickyScrollElement.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::stickyScroll_browser_stickyScrollElement {

class StickyRange;
class StickyElement;
class StickyModel;

// 对位 stickyScroll/browser/stickyScrollElement.ts :8 class StickyRange
class StickyRange
{
public:
    std::any startLineNumber;
    double endLineNumber;
};

// 对位 stickyScroll/browser/stickyScrollElement.ts :15 class StickyElement
class StickyElement
{
public:
    std::any range;
    std::any children;
    std::any parent;
};

// 对位 stickyScroll/browser/stickyScrollElement.ts :34 class StickyModel
class StickyModel
{
public:
    std::any uri;
    std::any version;
    std::any element;
    std::any outlineProviderId;
};

} // namespace nextpilot::plotscope::editor::stickyScroll_browser_stickyScrollElement
