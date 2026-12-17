// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/pointerHandler.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_pointerHandler {

class PointerEventHandler;
class TouchHandler;
class PointerHandler;

// 对位 controller/pointerHandler.ts :23 class PointerEventHandler
class PointerEventHandler
{
public:
    QString lastPointerType;
    std::any position;
    std::any mouseColumn;
    std::any startedOnLineNumbers;
    std::any revealType;
    std::any mouseDownCount;
    std::any altKey;
    std::any ctrlKey;
    std::any metaKey;
    std::any shiftKey;
    std::any leftButton;
    std::any middleButton;
    std::any onInjectedText;
    std::any handler;
};

// 对位 controller/pointerHandler.ts :105 class TouchHandler
class TouchHandler
{
public:
    std::any handler;
};

// 对位 controller/pointerHandler.ts :139 class PointerHandler
class PointerHandler
{
public:
    std::any handler;
};

} // namespace nextpilot::plotscope::editor::controller_pointerHandler
