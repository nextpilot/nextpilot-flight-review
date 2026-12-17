// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/textModelSync/textModelSync.impl.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::textModelSync_textModelSync_impl {

class WorkerTextModelSyncClient;
class WorkerTextModelSyncServer;
class MirrorModel;
struct ICommonModel;

// 对位 textModelSync/textModelSync.impl.ts :23 const STOP_SYNC_MODEL_DELTA_TIME_MS
inline const std::any STOP_SYNC_MODEL_DELTA_TIME_MS{};

// 对位 textModelSync/textModelSync.impl.ts :25 const WORKER_TEXT_MODEL_SYNC_CHANNEL
inline const std::any WORKER_TEXT_MODEL_SYNC_CHANNEL{};

// 对位 textModelSync/textModelSync.impl.ts :27 class WorkerTextModelSyncClient
class WorkerTextModelSyncClient
{
public:
    std::any proxy;
    std::any modelService;
    std::any syncedModels;
    std::any syncedModelsLastUsedTime;
    std::any url;
    std::any lines;
    std::any EOL;
    std::any versionId;
};

// 对位 textModelSync/textModelSync.impl.ts :131 class WorkerTextModelSyncServer
class WorkerTextModelSyncServer
{
public:
    std::any models;
};

// 对位 textModelSync/textModelSync.impl.ts :173 class MirrorModel
class MirrorModel
{
public:
    std::any word;
    std::any startColumn;
    std::any endColumn;
    std::any lineNumber;
    std::any column;
    std::any startLineNumber;
    std::any endLineNumber;
    std::any uri;
    double version;
    QString eol;
};

// 对位 textModelSync/textModelSync.impl.ts :410 interface ICommonModel
struct ICommonModel
{
    std::any uri;
    double version;
    QString eol;
};

} // namespace nextpilot::plotscope::editor::textModelSync_textModelSync_impl
