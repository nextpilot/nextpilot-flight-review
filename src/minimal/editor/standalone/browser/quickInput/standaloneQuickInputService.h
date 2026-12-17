// 本文件对位 VSCode 1.148.0 src/vs/editor/common/browser/quickInput/standaloneQuickInputService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::browser_quickInput_standaloneQuickInputService {

class EditorScopedQuickInputService;
class StandaloneQuickInputService;
class QuickInputEditorContribution;
class QuickInputEditorWidget;

// 对位 browser/quickInput/standaloneQuickInputService.ts :24 class EditorScopedQuickInputService
class EditorScopedQuickInputService
{
public:
    std::any host;
    std::any editor;
    std::any serviceBrand;
    std::function<void()> focus;
    std::any widget;
    std::any domNode;
};

// 对位 browser/quickInput/standaloneQuickInputService.ts :78 class StandaloneQuickInputService
class StandaloneQuickInputService
{
public:
    std::any widget;
    std::any domNode;
};

// 对位 browser/quickInput/standaloneQuickInputService.ts :181 class QuickInputEditorContribution
class QuickInputEditorContribution
{
public:
    std::any widget;
};

// 对位 browser/quickInput/standaloneQuickInputService.ts :200 class QuickInputEditorWidget
class QuickInputEditorWidget
{
public:
    std::any domNode;
};

} // namespace nextpilot::plotscope::editor::browser_quickInput_standaloneQuickInputService
