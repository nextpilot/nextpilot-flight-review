// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlayHints/browser/inlayHints.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlayHints_browser_inlayHints {

class InlayHintAnchor;
class InlayHintItem;
class InlayHintsFragments;

// 对位 inlayHints/browser/inlayHints.ts :16 class InlayHintAnchor
class InlayHintAnchor
{
public:
    // 行为由对位基准承载
};

// 对位 inlayHints/browser/inlayHints.ts :20 class InlayHintItem
class InlayHintItem
{
public:
    std::any isResolved;
    std::optional<std::any> currentResolve;
    std::vector<std::any> items;
    std::vector<std::any> ranges;
    std::vector<std::any> provider;
};

// 对位 inlayHints/browser/inlayHints.ts :68 class InlayHintsFragments
class InlayHintsFragments
{
public:
    std::vector<std::any> items;
    std::vector<std::any> ranges;
    std::vector<std::any> provider;
};

// 对位 inlayHints/browser/inlayHints.ts :169 function asCommandLink
inline std::any asCommandLink() { return {}; }

} // namespace nextpilot::plotscope::editor::inlayHints_browser_inlayHints
