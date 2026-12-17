// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/codeAction/browser/codeActionController.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::codeAction_browser_codeActionController {

struct IActionShowOptions;
class CodeActionController;

// 对位 codeAction/browser/codeActionController.ts :46 interface IActionShowOptions
struct IActionShowOptions
{
    std::optional<bool> includeDisabledActions;
    std::optional<bool> fromLightbulb;
};

// 对位 codeAction/browser/codeActionController.ts :54 class CodeActionController
class CodeActionController
{
public:
    std::any editor;
    std::any model;
    std::any lightBulbWidget;
    std::any resolver;
    std::any lightBulbState;
    std::any owner;
    std::function<void()> onLastObserverRemoved;
    std::any notAvailableMessage;
    std::any triggerAction;
    std::optional<std::any> filter;
    std::optional<std::any> autoApply;
    std::any description;
    std::any className;
    std::any onSelect;
    std::function<void()> onHide;
    std::any onHover;
    std::function<void()> onFocus;
    std::any id;
    std::any label;
    std::any tooltip;
    std::any class_;
    std::any enabled;
    std::function<void()> run;
};

} // namespace nextpilot::plotscope::editor::codeAction_browser_codeActionController
