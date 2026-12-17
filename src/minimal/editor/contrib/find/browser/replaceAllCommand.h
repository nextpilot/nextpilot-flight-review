// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/find/browser/replaceAllCommand.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::find_browser_replaceAllCommand {

struct IEditOperation;
class ReplaceAllCommand;

// 对位 find/browser/replaceAllCommand.ts :11 interface IEditOperation
struct IEditOperation
{
    std::any range;
    QString text;
};

// 对位 find/browser/replaceAllCommand.ts :16 class ReplaceAllCommand
class ReplaceAllCommand
{
public:
    std::any editorSelection;
    std::any trackedEditorSelectionId;
    std::vector<std::any> ranges;
    std::vector<QString> replaceStrings;
    std::any range;
    std::any text;
};

} // namespace nextpilot::plotscope::editor::find_browser_replaceAllCommand
