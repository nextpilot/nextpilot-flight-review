// 本文件对位 VSCode 1.148.0 src/vs/editor/common/controller/editContext/native/debugEditContext.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_native_debugEditContext {

class DebugEditContext;
class EventListenerWrapper;

// 对位 controller/editContext/native/debugEditContext.ts :12 class DebugEditContext
class DebugEditContext
{
public:
    std::any controlBounds;
    std::any selectionBounds;
    std::any characterBounds;
    std::any editContext;
    std::vector<std::any> disposables;
};

// 对位 controller/editContext/native/debugEditContext.ts :223 class EventListenerWrapper
class EventListenerWrapper
{
public:
    std::any eventHandler;
    std::any eventType;
    std::any target;
};

} // namespace nextpilot::plotscope::editor::controller_editContext_native_debugEditContext
