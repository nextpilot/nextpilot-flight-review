// 本文件对位 VSCode 1.148.0 src/vs/editor/common/browser/standaloneWebWorker.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::browser_standaloneWebWorker {

struct MonacoWebWorker;
struct IInternalWebWorkerOptions;
template <typename T> class MonacoWebWorkerImpl;

// 对位 browser/standaloneWebWorker.ts :15 function createWebWorker
inline std::any createWebWorker() { return {}; }

// 对位 browser/standaloneWebWorker.ts :22 interface MonacoWebWorker
struct MonacoWebWorker
{
};

// 对位 browser/standaloneWebWorker.ts :38 interface IInternalWebWorkerOptions
struct IInternalWebWorkerOptions
{
    std::any worker;
    std::optional<std::map<QString, std::any>> host;
    std::optional<bool> keepIdleModels;
};

// 对位 browser/standaloneWebWorker.ts :54 class MonacoWebWorkerImpl
template <typename T> class MonacoWebWorkerImpl
{
public:
    std::any foreignModuleHost;
    std::any foreignProxy;
};

} // namespace nextpilot::plotscope::editor::browser_standaloneWebWorker
