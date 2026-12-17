// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/components/diffEditorSash.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_components_diffEditorSash {

class SashLayout;
class DiffEditorSash;

// 对位 widget/diffEditor/components/diffEditorSash.ts :11 class SashLayout
class SashLayout
{
public:
    std::any options;
    std::any dimensions;
};

// 对位 widget/diffEditor/components/diffEditorSash.ts :52 class DiffEditorSash
class DiffEditorSash
{
public:
    std::any startSashPosition;
    std::any domNode;
    std::any dimensions;
    std::any enabled;
    std::any boundarySashes;
    std::any sashLeft;
    std::function<void()> resetSash;
    std::function<void()> getVerticalSashTop;
    std::function<void()> getVerticalSashLeft;
    std::function<void()> getVerticalSashHeight;
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_components_diffEditorSash
