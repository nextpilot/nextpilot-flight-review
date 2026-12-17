// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/structuredLogger.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_structuredLogger {

struct IRecordableLogEntry;
struct IRecordableEditorLogEntry;
struct IDocumentEventDataSetChangeReason;
struct IDocumentEventFetchStart;
struct IEventFetchEnd;
struct IFetchResult;
template <typename T> class StructuredLogger;

// 对位 inlineCompletions/browser/structuredLogger.ts :12 interface IRecordableLogEntry
struct IRecordableLogEntry
{
    QString sourceId;
    double time;
};

// 对位 inlineCompletions/browser/structuredLogger.ts :17 interface IRecordableEditorLogEntry
struct IRecordableEditorLogEntry
{
    std::any modelUri;
    double modelVersion;
    std::any sourceId;
    std::any source;
    std::any kind;
    double requestId;
    std::any error;
    std::vector<std::any> result;
    QString range;
    QString text;
    bool isInlineEdit;
    std::any key;
};

// 对位 inlineCompletions/browser/structuredLogger.ts :22 type EditorLogEntryData
using EditorLogEntryData = std::any;

// 对位 inlineCompletions/browser/structuredLogger.ts :23 type LogEntryData
using LogEntryData = std::any;

// 对位 inlineCompletions/browser/structuredLogger.ts :25 interface IDocumentEventDataSetChangeReason
struct IDocumentEventDataSetChangeReason
{
    std::any sourceId;
    std::any source;
};

// 对位 inlineCompletions/browser/structuredLogger.ts :30 interface IDocumentEventFetchStart
struct IDocumentEventFetchStart
{
    std::any sourceId;
    std::any kind;
    double requestId;
};

// 对位 inlineCompletions/browser/structuredLogger.ts :36 interface IEventFetchEnd
struct IEventFetchEnd
{
    std::any sourceId;
    std::any kind;
    double requestId;
    std::any error;
    std::vector<std::any> result;
};

// 对位 inlineCompletions/browser/structuredLogger.ts :44 interface IFetchResult
struct IFetchResult
{
    QString range;
    QString text;
    bool isInlineEdit;
    QString source;
};

// 对位 inlineCompletions/browser/structuredLogger.ts :55 function formatRecordableLogEntry
inline std::any formatRecordableLogEntry() { return {}; }

// 对位 inlineCompletions/browser/structuredLogger.ts :60 class StructuredLogger
template <typename T> class StructuredLogger
{
public:
    std::any key;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_structuredLogger
