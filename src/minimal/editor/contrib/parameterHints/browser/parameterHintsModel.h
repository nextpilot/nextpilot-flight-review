// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/parameterHints/browser/parameterHintsModel.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::parameterHints_browser_parameterHintsModel {

struct TriggerContext;
class ParameterHintsModel;

// 对位 parameterHints/browser/parameterHintsModel.ts :18 interface TriggerContext
struct TriggerContext
{
    std::any triggerKind;
    std::optional<QString> triggerCharacter;
};

// 对位 parameterHints/browser/parameterHintsModel.ts :50 class ParameterHintsModel
class ParameterHintsModel
{
public:
    std::any editor;
    std::any providers;
    std::any state;
    std::vector<std::any> pendingTriggers;
    std::any throttledDelayer;
    std::any delay;
    std::any triggerKind;
    std::any triggerCharacter;
    std::any isRetrigger;
    std::any activeSignatureHelp;
    std::any default_;
};

} // namespace nextpilot::plotscope::editor::parameterHints_browser_parameterHintsModel
