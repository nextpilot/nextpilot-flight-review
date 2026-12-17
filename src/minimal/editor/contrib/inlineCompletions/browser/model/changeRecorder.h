// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/model/changeRecorder.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_changeRecorder {

struct ITextModelChangeRecorderMetadata;
class TextModelChangeRecorder;

// 对位 inlineCompletions/browser/model/changeRecorder.ts :14 interface ITextModelChangeRecorderMetadata
struct ITextModelChangeRecorderMetadata
{
    std::optional<QString> source;
    std::optional<QString> extensionId;
    std::optional<bool> nes;
    std::optional<QString> type;
};

// 对位 inlineCompletions/browser/model/changeRecorder.ts :21 class TextModelChangeRecorder
class TextModelChangeRecorder
{
public:
    std::any editor;
    std::any sourceId;
    std::any source;
    std::any time;
    std::any modelUri;
    std::any modelVersion;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_changeRecorder
