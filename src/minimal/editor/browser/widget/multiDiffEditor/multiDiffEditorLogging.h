// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/multiDiffEditor/multiDiffEditorLogging.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_multiDiffEditor_multiDiffEditorLogging {

struct ILoggedDiffItem;
struct ILoggedEditorState;
class MultiDiffEditorLogger;

// 对位 widget/multiDiffEditor/multiDiffEditorLogging.ts :14 interface ILoggedDiffItem
struct ILoggedDiffItem
{
    std::any collapsed;
    std::any contentHeight;
};

// 对位 widget/multiDiffEditor/multiDiffEditorLogging.ts :23 interface ILoggedEditorState
struct ILoggedEditorState
{
    std::any viewModel;
    std::any items;
    double spaceBetweenPx;
    std::function<void()> getScrollTop;
    std::function<void()> isPreserveFocusOnLoad;
};

// 对位 widget/multiDiffEditor/multiDiffEditorLogging.ts :40 class MultiDiffEditorLogger
class MultiDiffEditorLogger
{
public:
    std::any isEnabled;
    std::any hasViewModel;
    std::any isLoading;
    std::any preserveFocusOnLoad;
};

// 对位 widget/multiDiffEditor/multiDiffEditorLogging.ts :145 function formatUri
inline std::any formatUri() { return {}; }

// 对位 widget/multiDiffEditor/multiDiffEditorLogging.ts :155 function formatDiffItemKey
inline std::any formatDiffItemKey() { return {}; }

} // namespace nextpilot::plotscope::editor::widget_multiDiffEditor_multiDiffEditorLogging
