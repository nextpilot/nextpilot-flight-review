// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineProgress/browser/inlineProgress.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineProgress_browser_inlineProgress {

class InlineProgressWidget;
struct InlineProgressDelegate;
class InlineProgressManager;

// 对位 inlineProgress/browser/inlineProgress.ts :35 class InlineProgressWidget
class InlineProgressWidget
{
public:
    std::any typeId;
    std::any editor;
    std::any range;
    std::any title;
    std::any delegate;
    std::any position;
    std::any preference;
};

// 对位 inlineProgress/browser/inlineProgress.ts :107 interface InlineProgressDelegate
struct InlineProgressDelegate
{
};

// 对位 inlineProgress/browser/inlineProgress.ts :111 class InlineProgressManager
class InlineProgressManager
{
public:
    std::any currentDecorations;
    std::optional<double> currentOperation;
    std::any id;
    std::any editor;
    std::any range;
    std::any options;
};

} // namespace nextpilot::plotscope::editor::inlineProgress_browser_inlineProgress
