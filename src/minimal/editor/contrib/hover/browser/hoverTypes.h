// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/hover/browser/hoverTypes.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::hover_browser_hoverTypes {

// 对位 hover/browser/hoverTypes.ts :42 const enum HoverAnchorType
enum class HoverAnchorType
{
    Range = 1,
    ForeignElement = 2,
};

struct IHoverPart;
class HoverRangeAnchor;
class HoverForeignElementAnchor;
struct IEditorHoverStatusBar;
struct IEditorHoverAction;
struct IEditorHoverColorPickerWidget;
struct IEditorHoverContext;
struct IEditorHoverRenderContext;
struct IRenderedHoverPart;
struct IRenderedHoverParts;
template <typename T> class RenderedHoverParts;
struct IEditorHoverParticipant;
struct IHoverWidget;

// 对位 hover/browser/hoverTypes.ts :17 interface IHoverPart
struct IHoverPart
{
    std::any owner;
    std::any range;
    std::optional<bool> forceShowAtRange;
    std::optional<bool> isBeforeContent;
};

// 对位 hover/browser/hoverTypes.ts :47 class HoverRangeAnchor
class HoverRangeAnchor
{
public:
    std::any priority;
    std::any range;
    std::any initialMousePosX;
    std::any initialMousePosY;
};

// 对位 hover/browser/hoverTypes.ts :64 class HoverForeignElementAnchor
class HoverForeignElementAnchor
{
public:
    std::any priority;
    std::any owner;
    std::any range;
    std::any initialMousePosX;
    std::any initialMousePosY;
    std::any supportsMarkerHover;
};

// 对位 hover/browser/hoverTypes.ts :83 type HoverAnchor
using HoverAnchor = std::any;

// 对位 hover/browser/hoverTypes.ts :85 interface IEditorHoverStatusBar
struct IEditorHoverStatusBar
{
};

// 对位 hover/browser/hoverTypes.ts :90 interface IEditorHoverAction
struct IEditorHoverAction
{
};

// 对位 hover/browser/hoverTypes.ts :94 interface IEditorHoverColorPickerWidget
struct IEditorHoverColorPickerWidget
{
};

// 对位 hover/browser/hoverTypes.ts :98 interface IEditorHoverContext
struct IEditorHoverContext
{
};

// 对位 hover/browser/hoverTypes.ts :117 interface IEditorHoverRenderContext
struct IEditorHoverRenderContext
{
    std::any fragment;
    std::any statusBar;
};

// 对位 hover/browser/hoverTypes.ts :128 interface IRenderedHoverPart
struct IRenderedHoverPart
{
    std::any hoverPart;
    std::any hoverElement;
};

// 对位 hover/browser/hoverTypes.ts :139 interface IRenderedHoverParts
struct IRenderedHoverParts
{
    std::vector<std::any> renderedHoverParts;
};

// 对位 hover/browser/hoverTypes.ts :149 class RenderedHoverParts
template <typename T> class RenderedHoverParts
{
public:
    // 行为由对位基准承载
};

// 对位 hover/browser/hoverTypes.ts :161 interface IEditorHoverParticipant
struct IEditorHoverParticipant
{
    double hoverOrdinal;
    std::optional<bool> hideCopyButton;
};

// 对位 hover/browser/hoverTypes.ts :177 type IEditorHoverParticipantCtor
using IEditorHoverParticipantCtor = std::any;

// 对位 hover/browser/hoverTypes.ts :179 const HoverParticipantRegistry
inline const std::any HoverParticipantRegistry{};

// 对位 hover/browser/hoverTypes.ts :193 interface IHoverWidget
struct IHoverWidget
{
};

} // namespace nextpilot::plotscope::editor::hover_browser_hoverTypes
