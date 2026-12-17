// 本文件对位 VSCode 1.148.0 src/vs/editor/common/multiDiffEditor.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::multiDiffEditor {

struct IMultiDiffEditorOptions;
struct IMultiDiffEditorOptionsViewState;

// 对位 multiDiffEditor.ts :10 const multiDiffEditorVariants
inline const std::any multiDiffEditorVariants{};

// 对位 multiDiffEditor.ts :11 type MultiDiffEditorVariant
using MultiDiffEditorVariant = std::any;

// 对位 multiDiffEditor.ts :13 type IMultiDiffResourceId
using IMultiDiffResourceId = std::any;

// 对位 multiDiffEditor.ts :15 interface IMultiDiffEditorOptions
struct IMultiDiffEditorOptions
{
    std::optional<std::any> viewState;
};

// 对位 multiDiffEditor.ts :19 interface IMultiDiffEditorOptionsViewState
struct IMultiDiffEditorOptionsViewState
{
    std::optional<std::any> revealData;
    std::any resource;
    std::optional<std::any> range;
};

} // namespace nextpilot::plotscope::editor::multiDiffEditor
