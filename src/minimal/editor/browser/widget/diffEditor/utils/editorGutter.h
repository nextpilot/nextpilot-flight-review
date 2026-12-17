// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/utils/editorGutter.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_utils_editorGutter {

template <typename T> class EditorGutter;
class ManagedGutterItemView;
struct IGutterItemProvider;
struct IGutterItemInfo;
struct IGutterItemView;

// 对位 widget/diffEditor/utils/editorGutter.ts :13 class EditorGutter
template <typename T> class EditorGutter
{
public:
    std::any editor;
    std::any domNode;
    std::any itemProvider;
};

// 对位 widget/diffEditor/utils/editorGutter.ts :151 class ManagedGutterItemView
class ManagedGutterItemView
{
public:
    std::any item;
    std::any gutterItemView;
    std::any domNode;
};

// 对位 widget/diffEditor/utils/editorGutter.ts :164 interface IGutterItemProvider
struct IGutterItemProvider
{
};

// 对位 widget/diffEditor/utils/editorGutter.ts :170 interface IGutterItemInfo
struct IGutterItemInfo
{
    QString id;
    std::any range;
};

// 对位 widget/diffEditor/utils/editorGutter.ts :175 interface IGutterItemView
struct IGutterItemView
{
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_utils_editorGutter
