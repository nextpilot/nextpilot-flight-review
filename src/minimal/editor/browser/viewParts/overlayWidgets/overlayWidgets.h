// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/overlayWidgets/overlayWidgets.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_overlayWidgets_overlayWidgets {

struct IWidgetData;
struct IWidgetMap;
class ViewOverlayWidgets;

// 对位 viewParts/overlayWidgets/overlayWidgets.ts :17 interface IWidgetData
struct IWidgetData
{
    std::any widget;
    std::any preference;
    std::optional<double> stack;
    std::any domNode;
};

// 对位 viewParts/overlayWidgets/overlayWidgets.ts :24 interface IWidgetMap
struct IWidgetMap
{
    // 类型别名式/标记接口
};

// 对位 viewParts/overlayWidgets/overlayWidgets.ts :33 class ViewOverlayWidgets
class ViewOverlayWidgets
{
public:
    std::any viewDomNode;
    std::any widgets;
    std::any viewDomNodeRect;
    std::any domNode;
    std::any overflowingOverlayWidgetsDomNode;
    double verticalScrollbarWidth;
    double minimapWidth;
    double horizontalScrollbarHeight;
    double editorHeight;
    double editorWidth;
    std::any widget;
    std::any preference;
};

} // namespace nextpilot::plotscope::editor::viewParts_overlayWidgets_overlayWidgets
