// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/dragScrolling.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_dragScrolling {

class DragScrolling;
class DragScrollingOperation;
class TopBottomDragScrolling;
class TopBottomDragScrollingOperation;
class LeftRightDragScrolling;
class LeftRightDragScrollingOperation;

// 对位 controller/dragScrolling.ts :18 class DragScrolling
class DragScrolling
{
public:
    std::any operation;
    std::any context;
    std::any viewHelper;
    std::any mouseTargetFactory;
    std::function<void()> dispatchMouse;
};

// 对位 controller/dragScrolling.ts :55 class DragScrollingOperation
class DragScrollingOperation
{
public:
    std::any position;
    std::any mouseEvent;
    double lastTime;
    std::any animationFrameDisposable;
    std::any context;
    std::any viewHelper;
    std::any mouseTargetFactory;
    std::function<void()> dispatchMouse;
};

// 对位 controller/dragScrolling.ts :101 class TopBottomDragScrolling
class TopBottomDragScrolling
{
public:
    // 行为由对位基准承载
};

// 对位 controller/dragScrolling.ts :107 class TopBottomDragScrollingOperation
class TopBottomDragScrollingOperation
{
public:
    // 行为由对位基准承载
};

// 对位 controller/dragScrolling.ts :162 class LeftRightDragScrolling
class LeftRightDragScrolling
{
public:
    // 行为由对位基准承载
};

// 对位 controller/dragScrolling.ts :168 class LeftRightDragScrollingOperation
class LeftRightDragScrollingOperation
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::controller_dragScrolling
