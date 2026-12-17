// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/hover/browser/hoverOperation.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::hover_browser_hoverOperation {

// 对位 hover/browser/hoverOperation.ts :25 const enum HoverOperationState
enum class HoverOperationState
{
    Idle = 0,
    FirstWait = 1,
    SecondWait = 2,
    WaitingForAsync = 3,
    WaitingForAsyncShowingLoading = 4,
};

// 对位 hover/browser/hoverOperation.ts :33 const enum HoverStartMode
enum class HoverStartMode
{
    Delayed = 0,
    Immediate = 1,
};

// 对位 hover/browser/hoverOperation.ts :38 const enum HoverStartSource
enum class HoverStartSource
{
    Mouse = 0,
    Click = 1,
    Keyboard = 2,
};

struct IHoverComputer;
template <typename TArgs, typename TResult> class HoverResult;
template <typename TArgs, typename TResult> class HoverOperation;
template <typename TArgs> class Debouncer;

// 对位 hover/browser/hoverOperation.ts :14 interface IHoverComputer
struct IHoverComputer
{
    std::optional<std::function<void()>> computeAsync;
    std::optional<std::vector<std::function<void()>>> computeSync;
};

// 对位 hover/browser/hoverOperation.ts :44 class HoverResult
template <typename TArgs, typename TResult> class HoverResult
{
public:
    std::any value;
    std::any isComplete;
    std::any hasLoadingMessage;
    std::any options;
};

// 对位 hover/browser/hoverOperation.ts :63 class HoverOperation
template <typename TArgs, typename TResult> class HoverOperation
{
public:
    std::any asyncIterable;
    std::any asyncIterableDone;
    std::vector<std::any> result;
    std::any options;
    std::any editor;
    std::any computer;
    std::any scheduler;
};

// 对位 hover/browser/hoverOperation.ts :211 class Debouncer
template <typename TArgs> class Debouncer
{
public:
    std::any scheduler;
    std::any options;
};

} // namespace nextpilot::plotscope::editor::hover_browser_hoverOperation
