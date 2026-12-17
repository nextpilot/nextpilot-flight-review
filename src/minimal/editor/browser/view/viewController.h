// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/view/viewController.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::view_viewController {

struct IMouseDispatchData;
struct ICommandDelegate;
class ViewController;

// 对位 view/viewController.ts :21 interface IMouseDispatchData
struct IMouseDispatchData
{
    std::any position;
    double mouseColumn;
    std::any revealType;
    bool startedOnLineNumbers;
    bool inSelectionMode;
    double mouseDownCount;
    bool altKey;
    bool ctrlKey;
    bool metaKey;
    bool shiftKey;
    bool leftButton;
    bool middleButton;
    bool onInjectedText;
};

// 对位 view/viewController.ts :42 interface ICommandDelegate
struct ICommandDelegate
{
};

// 对位 view/viewController.ts :51 class ViewController
class ViewController
{
public:
    std::any configuration;
    std::any viewModel;
    std::any userInputEvents;
    std::any commandDelegate;
    std::any source;
    std::any selection;
    std::any position;
    std::any viewPosition;
    std::any mouseColumn;
    std::any doColumnSelect;
    std::any wholeLine;
};

} // namespace nextpilot::plotscope::editor::view_viewController
