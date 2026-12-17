// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlayHints/browser/inlayHintsController.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlayHints_browser_inlayHintsController {

// 对位 inlayHints/browser/inlayHintsController.ts :93 const enum RenderMode
enum class RenderMode
{
    Normal = 0,
    Invisible = 1,
};

class InlayHintsCache;
struct IInlayHintsCache;
class RenderedInlayHintLabelPart;
class ActiveInlayHintInfo;
class CancellationStore;
class InlayHintsController;

// 对位 inlayHints/browser/inlayHintsController.ts :43 class InlayHintsCache
class InlayHintsCache
{
public:
    // 行为由对位基准承载
};

// 对位 inlayHints/browser/inlayHintsController.ts :64 interface IInlayHintsCache
struct IInlayHintsCache
{
    // 类型别名式/标记接口
};

// 对位 inlayHints/browser/inlayHintsController.ts :70 class RenderedInlayHintLabelPart
class RenderedInlayHintLabelPart
{
public:
    // 行为由对位基准承载
};

// 对位 inlayHints/browser/inlayHintsController.ts :83 class ActiveInlayHintInfo
class ActiveInlayHintInfo
{
public:
    // 行为由对位基准承载
};

// 对位 inlayHints/browser/inlayHintsController.ts :103 class CancellationStore
class CancellationStore
{
public:
    std::any store;
    std::any token;
};

// 对位 inlayHints/browser/inlayHintsController.ts :129 class InlayHintsController
class InlayHintsController
{
public:
    std::any debounceInfo;
    std::any ruleFactory;
    std::optional<std::any> cursorInfo;
    std::optional<std::any> activeInlayHintPart;
    std::any editor;
    std::any severity;
    std::any source;
    std::any message;
    std::any inlineClassNameAffectsLetterSpacing;
    std::any inlineClassName;
    std::any classNameRef;
    std::any decoration;
    std::any range;
    std::any options;
    std::any description;
    std::any showIfCollapsed;
    std::any collapseOnReplaceEdit;
    std::any stickiness;
    std::any width;
    std::any display;
    std::any fontSize;
    std::any fontFamily;
    std::any verticalAlign;
    std::any unicodeBidi;
};

} // namespace nextpilot::plotscope::editor::inlayHints_browser_inlayHintsController
