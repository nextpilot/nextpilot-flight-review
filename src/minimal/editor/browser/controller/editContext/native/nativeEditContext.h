// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/editContext/native/nativeEditContext.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_native_nativeEditContext {

// 对位 controller/editContext/native/nativeEditContext.ts :39 enum CompositionClassName
enum class CompositionClassName
{
};

struct ITextUpdateEvent;
class NativeEditContext;

// 对位 controller/editContext/native/nativeEditContext.ts :45 interface ITextUpdateEvent
struct ITextUpdateEvent
{
    QString text;
    double selectionStart;
    double selectionEnd;
    double updateRangeStart;
    double updateRangeEnd;
};

// 对位 controller/editContext/native/nativeEditContext.ts :53 class NativeEditContext
class NativeEditContext
{
public:
    std::any domNode;
    std::any imeTextArea;
    std::any editContext;
    std::any screenReaderSupport;
    std::any previousEditContextSelection;
    std::any previousEditContextText;
    std::any editContextPrimarySelection;
    std::any parent;
    std::any parentBounds;
    std::vector<std::any> decorations;
    std::any primarySelection;
    std::any targetWindowId;
    std::any scrollTop;
    std::any scrollLeft;
    std::any focusTracker;
    std::any ownerID;
    std::any context;
    std::any overflowGuardContainer;
    std::any viewController;
    std::any visibleRangeProvider;
    std::any text;
    std::any selectionEnd;
    std::any selectionStart;
    std::any updateRangeStart;
    std::any updateRangeEnd;
    std::any range;
    std::any options;
    std::any description;
    std::any inlineClassName;
    std::any linesVisibleRanges;
};

} // namespace nextpilot::plotscope::editor::controller_editContext_native_nativeEditContext
