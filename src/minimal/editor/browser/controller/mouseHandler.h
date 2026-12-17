// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/mouseHandler.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_mouseHandler {

struct IPointerHandlerHelper;
class MouseHandler;
class MouseDownOperation;
class MouseDownState;

// 对位 controller/mouseHandler.ts :29 interface IPointerHandlerHelper
struct IPointerHandlerHelper
{
    std::any viewDomNode;
    std::any marginDomNode;
    std::any linesContentDomNode;
    std::any viewLinesDomNode;
    std::any viewLinesGpu;
};

// 对位 controller/mouseHandler.ts :61 class MouseHandler
class MouseHandler
{
public:
    std::any context;
    std::any viewController;
    std::any viewHelper;
    std::any mouseTargetFactory;
    std::any mouseDownOperation;
    double lastMouseLeaveTime;
    double height;
    std::any mouseLeaveMonitor;
    std::any event;
    std::any target;
    std::function<void()> createMouseTarget;
    std::function<void()> getMouseColumn;
    std::any mouseMoveMonitor;
    std::any topBottomDragScrolling;
    std::any leftRightDragScrolling;
    std::any mouseState;
    std::any currentSelection;
    bool isActive;
    std::any lastMouseEvent;
    std::any position;
    std::any mouseColumn;
    std::any startedOnLineNumbers;
    std::any inSelectionMode;
    std::any mouseDownCount;
    std::any altKey;
    std::any ctrlKey;
    std::any metaKey;
    std::any shiftKey;
    std::any leftButton;
    std::any middleButton;
    std::any onInjectedText;
    std::any lastMouseDownPosition;
    double lastMouseDownPositionEqualCount;
    double lastMouseDownCount;
    double lastSetMouseDownCountTime;
    bool isDragAndDrop;
};

// 对位 controller/mouseHandler.ts :368 class MouseDownOperation
class MouseDownOperation
{
public:
    std::function<void()> createMouseTarget;
    std::function<void()> getMouseColumn;
    std::any mouseMoveMonitor;
    std::any topBottomDragScrolling;
    std::any leftRightDragScrolling;
    std::any mouseState;
    std::any currentSelection;
    bool isActive;
    std::any lastMouseEvent;
    std::any context;
    std::any viewController;
    std::any viewHelper;
    std::any mouseTargetFactory;
    std::any event;
    std::any target;
    std::any position;
    std::any mouseColumn;
    std::any startedOnLineNumbers;
    std::any inSelectionMode;
    std::any mouseDownCount;
    std::any altKey;
    std::any ctrlKey;
    std::any metaKey;
    std::any shiftKey;
    std::any leftButton;
    std::any middleButton;
    std::any onInjectedText;
    std::any lastMouseDownPosition;
    double lastMouseDownPositionEqualCount;
    double lastMouseDownCount;
    double lastSetMouseDownCountTime;
    bool isDragAndDrop;
};

// 对位 controller/mouseHandler.ts :666 class MouseDownState
class MouseDownState
{
public:
    bool altKey;
    bool ctrlKey;
    bool metaKey;
    bool shiftKey;
    bool leftButton;
    bool middleButton;
    bool startedOnLineNumbers;
    std::any lastMouseDownPosition;
    double lastMouseDownPositionEqualCount;
    double lastMouseDownCount;
    double lastSetMouseDownCountTime;
    bool isDragAndDrop;
};

} // namespace nextpilot::plotscope::editor::controller_mouseHandler
