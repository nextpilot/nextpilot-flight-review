// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/taskQueue.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_taskQueue {

struct ITaskQueue;
struct ITaskDeadline;
class TaskQueue;
class PriorityTaskQueue;
class IdleTaskQueueInternal;
class DebouncedIdleTask;

// 对位 gpu/taskQueue.ts :16 interface ITaskQueue
struct ITaskQueue
{
};

// 对位 gpu/taskQueue.ts :36 interface ITaskDeadline
struct ITaskDeadline
{
};

// 对位 gpu/taskQueue.ts :41 class TaskQueue
class TaskQueue
{
public:
    std::vector<std::function<void()>> tasks;
    std::optional<double> idleCallback;
    std::function<void()> timeRemaining;
    std::any queue;
};

// 对位 gpu/taskQueue.ts :124 class PriorityTaskQueue
class PriorityTaskQueue
{
public:
    std::function<void()> timeRemaining;
};

// 对位 gpu/taskQueue.ts :141 class IdleTaskQueueInternal
class IdleTaskQueueInternal
{
public:
    // 行为由对位基准承载
};

// 对位 gpu/taskQueue.ts :159 const IdleTaskQueue
inline const std::any IdleTaskQueue{};

// 对位 gpu/taskQueue.ts :165 class DebouncedIdleTask
class DebouncedIdleTask
{
public:
    std::any queue;
};

} // namespace nextpilot::plotscope::editor::gpu_taskQueue
