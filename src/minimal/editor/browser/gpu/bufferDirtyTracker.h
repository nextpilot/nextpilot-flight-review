// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/bufferDirtyTracker.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_bufferDirtyTracker {

struct IBufferDirtyTrackerReader;
class BufferDirtyTracker;

// 对位 gpu/bufferDirtyTracker.ts :6 interface IBufferDirtyTrackerReader
struct IBufferDirtyTrackerReader
{
    std::any dataOffset;
    std::any dirtySize;
    bool isDirty;
};

// 对位 gpu/bufferDirtyTracker.ts :28 class BufferDirtyTracker
class BufferDirtyTracker
{
public:
    std::any startIndex;
    std::any endIndex;
};

} // namespace nextpilot::plotscope::editor::gpu_bufferDirtyTracker
