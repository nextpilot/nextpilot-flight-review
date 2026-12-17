// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/multiDiffEditor/model.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_multiDiffEditor_model {

struct IMultiDiffEditorModel;
class DiffItemSource;
struct IDocumentDiffItem;

// 对位 widget/multiDiffEditor/model.ts :13 interface IMultiDiffEditorModel
struct IMultiDiffEditorModel
{
    std::any documents;
    std::optional<std::map<QString, std::any>> contextKeys;
};

// 对位 widget/multiDiffEditor/model.ts :21 class DiffItemSource
class DiffItemSource
{
public:
    std::any uri;
    std::any textModel;
};

// 对位 widget/multiDiffEditor/model.ts :28 interface IDocumentDiffItem
struct IDocumentDiffItem
{
    std::any original;
    std::any modified;
    std::optional<std::any> options;
    std::optional<std::any> onOptionsDidChange;
    std::optional<std::map<QString, std::any>> contextKeys;
};

} // namespace nextpilot::plotscope::editor::widget_multiDiffEditor_model
