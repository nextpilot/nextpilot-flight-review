// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/textModelSync/textModelSync.protocol.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::textModelSync_textModelSync_protocol {

struct IWorkerTextModelSyncChannelServer;
struct IRawModelData;

// 对位 textModelSync/textModelSync.protocol.ts :8 interface IWorkerTextModelSyncChannelServer
struct IWorkerTextModelSyncChannelServer
{
};

// 对位 textModelSync/textModelSync.protocol.ts :16 interface IRawModelData
struct IRawModelData
{
    QString url;
    double versionId;
    std::vector<QString> lines;
    QString EOL;
};

} // namespace nextpilot::plotscope::editor::textModelSync_textModelSync_protocol
