// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/dropOrPasteInto/browser/copyPasteController.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::dropOrPasteInto_browser_copyPasteController {

struct CopyMetadata;
struct CopyOperation;
class CopyPasteController;

// 对位 dropOrPasteInto/browser/copyPasteController.ts :44 const changePasteTypeCommandId
inline const std::any changePasteTypeCommandId{};

// 对位 dropOrPasteInto/browser/copyPasteController.ts :46 const pasteAsPreferenceConfig
inline const std::any pasteAsPreferenceConfig{};

// 对位 dropOrPasteInto/browser/copyPasteController.ts :48 const pasteWidgetVisibleCtx
inline const std::any pasteWidgetVisibleCtx{};

// 对位 dropOrPasteInto/browser/copyPasteController.ts :52 interface CopyMetadata
struct CopyMetadata
{
    std::optional<QString> id;
    std::optional<std::vector<QString>> providerCopyMimeTypes;
    std::any defaultPastePayload;
};

// 对位 dropOrPasteInto/browser/copyPasteController.ts :64 type PastePreference
using PastePreference = std::any;

// 对位 dropOrPasteInto/browser/copyPasteController.ts :70 interface CopyOperation
struct CopyOperation
{
    std::vector<QString> providerMimeTypes;
    std::any operation;
};

// 对位 dropOrPasteInto/browser/copyPasteController.ts :75 class CopyPasteController
class CopyPasteController
{
public:
    QString handle;
    std::vector<std::any> operations;
    std::any editor;
    std::optional<std::any> currentPasteOperation;
    std::optional<std::any> pasteAsActionContext;
    std::any pasteProgressManager;
    std::any postPasteWidgetManager;
    std::any multicursorText;
    std::any pasteOnNewLine;
    std::any isBlock;
    std::any mode;
    std::any id;
    std::any providerMimeTypes;
    std::any operation;
    std::any triggerKind;
    std::function<void()> cancel;
    std::any only;
    std::any label;
    std::any edit;
    std::any description;
    std::any placeHolder;
    std::any location;
    std::any title;
    std::any defaultPastePayload;
};

} // namespace nextpilot::plotscope::editor::dropOrPasteInto_browser_copyPasteController
