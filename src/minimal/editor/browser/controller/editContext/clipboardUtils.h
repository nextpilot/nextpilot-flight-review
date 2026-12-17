// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/editContext/clipboardUtils.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_clipboardUtils {

class InMemoryClipboardMetadataManager;
struct ClipboardDataToCopy;
struct ClipboardStoredMetadata;
struct InMemoryClipboardMetadata;
struct IReadableClipboardData;
struct IWritableClipboardData;
struct IClipboardCopyEvent;
struct IClipboardPasteEvent;

// 对位 controller/editContext/clipboardUtils.ts :17 function generateDataToCopyAndStoreInMemory
inline std::any generateDataToCopyAndStoreInMemory() { return {}; }

// 对位 controller/editContext/clipboardUtils.ts :83 class InMemoryClipboardMetadataManager
class InMemoryClipboardMetadataManager
{
public:
    std::any lastState;
    bool isFromEmptySelection;
    bool isBlock;
    std::vector<std::any> sourceRanges;
    std::any multicursorText;
    QString text;
    std::any html;
    std::any mode;
    std::any version;
    std::any id;
    std::any forceCopyWithSyntaxHighlighting;
    std::any electronBugWorkaroundCopyEventHasFired;
    QString lastCopiedValue;
    std::any data;
    std::vector<QString> types;
    std::vector<std::any> files;
    bool isCut;
    std::any clipboardData;
    std::any dataToCopy;
    bool isHandled;
    std::any metadata;
    std::any browserEvent;
    std::function<void()> setData;
    std::function<void()> ensureClipboardGetsEditorData;
    std::function<void()> setHandled;
    std::function<void()> toExternalVSDataTransfer;
    std::function<void()> getData;
};

// 对位 controller/editContext/clipboardUtils.ts :106 interface ClipboardDataToCopy
struct ClipboardDataToCopy
{
    bool isFromEmptySelection;
    bool isBlock;
    std::vector<std::any> sourceRanges;
    std::any multicursorText;
    QString text;
    std::any html;
    std::any mode;
};

// 对位 controller/editContext/clipboardUtils.ts :116 interface ClipboardStoredMetadata
struct ClipboardStoredMetadata
{
    std::any version;
    std::any id;
    std::any isFromEmptySelection;
    std::any isBlock;
    std::any multicursorText;
    std::any mode;
};

// 对位 controller/editContext/clipboardUtils.ts :125 const CopyOptions
inline const struct
{ // const 对象 CopyOptions
    std::any forceCopyWithSyntaxHighlighting;
    std::any electronBugWorkaroundCopyEventHasFired;
} CopyOptions{};

// 对位 controller/editContext/clipboardUtils.ts :130 interface InMemoryClipboardMetadata
struct InMemoryClipboardMetadata
{
    QString lastCopiedValue;
    std::any data;
};

// 对位 controller/editContext/clipboardUtils.ts :173 interface IReadableClipboardData
struct IReadableClipboardData
{
    std::vector<QString> types;
    std::vector<std::any> files;
};

// 对位 controller/editContext/clipboardUtils.ts :193 interface IWritableClipboardData
struct IWritableClipboardData
{
};

// 对位 controller/editContext/clipboardUtils.ts :203 interface IClipboardCopyEvent
struct IClipboardCopyEvent
{
    bool isCut;
    std::any clipboardData;
    std::any dataToCopy;
    bool isHandled;
};

// 对位 controller/editContext/clipboardUtils.ts :238 interface IClipboardPasteEvent
struct IClipboardPasteEvent
{
    std::any clipboardData;
    std::any metadata;
    QString text;
    std::any browserEvent;
    bool isHandled;
};

// 对位 controller/editContext/clipboardUtils.ts :276 function createClipboardCopyEvent
inline std::any createClipboardCopyEvent() { return {}; }

// 对位 controller/editContext/clipboardUtils.ts :307 function createClipboardPasteEvent
inline std::any createClipboardPasteEvent() { return {}; }

// 对位 controller/editContext/clipboardUtils.ts :326 function createReadableClipboardData
inline std::any createReadableClipboardData() { return {}; }

// 对位 controller/editContext/clipboardUtils.ts :334 function createWritableClipboardData
inline std::any createWritableClipboardData() { return {}; }

} // namespace nextpilot::plotscope::editor::controller_editContext_clipboardUtils
