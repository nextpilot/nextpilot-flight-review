// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/hover/browser/markdownHoverParticipant.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::hover_browser_markdownHoverParticipant {

class MarkdownHover;
class HoverSource;
class MarkdownHoverParticipant;
class RenderedMarkdownHoverPart;
class MarkdownRenderedHoverParts;

// 对位 hover/browser/markdownHoverParticipant.ts :43 class MarkdownHover
class MarkdownHover
{
public:
    std::any owner;
    std::any range;
    std::any contents;
    std::any isBeforeContent;
    std::any ordinal;
    std::any source;
    std::optional<std::any> copyContent;
};

// 对位 hover/browser/markdownHoverParticipant.ts :64 class HoverSource
class HoverSource
{
public:
    std::any hover;
    std::any hoverProvider;
    std::any hoverPosition;
};

// 对位 hover/browser/markdownHoverParticipant.ts :82 class MarkdownHoverParticipant
class MarkdownHoverParticipant
{
public:
    std::any hoverOrdinal;
    std::any renderedHoverParts;
    std::any editor;
    std::any overrideIdentifier;
    std::any value;
    std::any isTrusted;
};

// 对位 hover/browser/markdownHoverParticipant.ts :234 class RenderedMarkdownHoverPart
class RenderedMarkdownHoverPart
{
public:
    std::any hoverPart;
    std::any hoverElement;
    std::any disposables;
    std::optional<std::any> actionsContainer;
};

// 对位 hover/browser/markdownHoverParticipant.ts :252 class MarkdownRenderedHoverParts
class MarkdownRenderedHoverParts
{
public:
    std::vector<std::any> renderedHoverParts;
    std::any ongoingHoverOperations;
    std::any hoverParts;
    std::any hoverPartsContainer;
    std::any hoverParticipant;
    std::any editor;
    std::any commandService;
    std::any keybindingService;
    std::any hoverService;
    std::any configurationService;
    std::any markdownRendererService;
    std::function<void()> onFinishedRendering;
    std::any hoverPart;
    std::any markdownHover;
    std::any hoverElement;
};

// 对位 hover/browser/markdownHoverParticipant.ts :494 function renderMarkdownHovers
inline std::any renderMarkdownHovers() { return {}; }

// 对位 hover/browser/markdownHoverParticipant.ts :554 function labelForHoverVerbosityAction
inline std::any labelForHoverVerbosityAction() { return {}; }

} // namespace nextpilot::plotscope::editor::hover_browser_markdownHoverParticipant
