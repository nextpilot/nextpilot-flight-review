// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/viewGpuContext.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_viewGpuContext {

class ViewGpuContext;

// 对位 gpu/viewGpuContext.ts :31 class ViewGpuContext
class ViewGpuContext
{
public:
    std::any canvas;
    std::any ctx;
    std::any rectangleRenderer;
    std::any canvasDevicePixelDimensions;
    std::any devicePixelRatio;
    std::any contentLeft;
    std::any context;
    std::any label;
    std::function<void()> run;
    std::any default_;
};

} // namespace nextpilot::plotscope::editor::gpu_viewGpuContext
