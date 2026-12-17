// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/dropOrPasteInto/browser/dropIntoEditorController.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::dropOrPasteInto_browser_dropIntoEditorController {

class DropIntoEditorController;

// 对位 dropOrPasteInto/browser/dropIntoEditorController.ts :36 const dropAsPreferenceConfig
inline const std::any dropAsPreferenceConfig{};

// 对位 dropOrPasteInto/browser/dropIntoEditorController.ts :38 const changeDropTypeCommandId
inline const std::any changeDropTypeCommandId{};

// 对位 dropOrPasteInto/browser/dropIntoEditorController.ts :40 const dropWidgetVisibleCtx
inline const std::any dropWidgetVisibleCtx{};

// 对位 dropOrPasteInto/browser/dropIntoEditorController.ts :42 class DropIntoEditorController
class DropIntoEditorController
{
public:
    std::any dropProgressManager;
    std::any postDropWidgetManager;
    std::any editor;
    std::any edits;
    std::function<void()> dispose;
};

} // namespace nextpilot::plotscope::editor::dropOrPasteInto_browser_dropIntoEditorController
