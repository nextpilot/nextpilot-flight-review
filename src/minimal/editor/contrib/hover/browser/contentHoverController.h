// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/hover/browser/contentHoverController.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::hover_browser_contentHoverController {

struct IHoverSettings;
class ContentHoverController;

// 对位 hover/browser/contentHoverController.ts :34 interface IHoverSettings
struct IHoverSettings
{
    QString enabled;
    bool sticky;
    double hidingDelay;
};

// 对位 hover/browser/contentHoverController.ts :40 class ContentHoverController
class ContentHoverController
{
public:
    std::any shouldKeepOpenOnEditorMouseMoveOrLeave;
    std::any contentWidget;
    std::any mouseMoveEvent;
    std::any reactToEditorMouseMoveRunner;
    std::any isMouseDown;
    std::any ignoreMouseEvents;
    std::any editor;
    std::any enabled;
    std::any sticky;
    std::any hidingDelay;
    std::any range;
    std::any mode;
    std::any source;
    bool focus;
};

} // namespace nextpilot::plotscope::editor::hover_browser_contentHoverController
