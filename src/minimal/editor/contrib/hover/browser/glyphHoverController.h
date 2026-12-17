// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/hover/browser/glyphHoverController.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::hover_browser_glyphHoverController {

struct IHoverSettings;
struct IHoverState;
class GlyphHoverController;

// 对位 hover/browser/glyphHoverController.ts :24 interface IHoverSettings
struct IHoverSettings
{
    QString enabled;
    bool sticky;
    double hidingDelay;
};

// 对位 hover/browser/glyphHoverController.ts :30 interface IHoverState
struct IHoverState
{
    bool mouseDown;
};

// 对位 hover/browser/glyphHoverController.ts :34 class GlyphHoverController
class GlyphHoverController
{
public:
    std::any shouldKeepOpenOnEditorMouseMoveOrLeave;
    std::any glyphWidget;
    std::any mouseMoveEvent;
    std::any reactToEditorMouseMoveRunner;
    std::any hoverState;
    std::any mouseDown;
    std::any editor;
    std::any enabled;
    std::any sticky;
    std::any hidingDelay;
};

} // namespace nextpilot::plotscope::editor::hover_browser_glyphHoverController
