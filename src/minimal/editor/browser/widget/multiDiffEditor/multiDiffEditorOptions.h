// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/multiDiffEditor/multiDiffEditorOptions.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_multiDiffEditor_multiDiffEditorOptions {

struct IMultiDiffEditorWidgetOptions;
struct IMultiDiffEditorVariantConfiguration;

// 对位 widget/multiDiffEditor/multiDiffEditorOptions.ts :13 interface IMultiDiffEditorWidgetOptions
struct IMultiDiffEditorWidgetOptions
{
    std::any variant;
    std::optional<std::any> diffEditorOptions;
};

// 对位 widget/multiDiffEditor/multiDiffEditorOptions.ts :19 interface IMultiDiffEditorVariantConfiguration
struct IMultiDiffEditorVariantConfiguration
{
    std::optional<std::any> diffEditorVariant;
    std::vector<QString> classNames;
    std::any horizontalInsets;
    double headerHeight;
    double contentBottomPadding;
    bool headerClickToCollapse;
    std::optional<std::any> diffEditorOptions;
};

// 对位 widget/multiDiffEditor/multiDiffEditorOptions.ts :29 function getMultiDiffEditorVariantConfiguration
inline std::any getMultiDiffEditorVariantConfiguration() { return {}; }

} // namespace nextpilot::plotscope::editor::widget_multiDiffEditor_multiDiffEditorOptions
