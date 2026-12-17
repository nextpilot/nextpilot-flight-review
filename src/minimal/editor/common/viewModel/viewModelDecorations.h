// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewModel/viewModelDecorations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewModel_viewModelDecorations {

class ViewModelDecorations;

// 对位 viewModel/viewModelDecorations.ts :16 class ViewModelDecorations
class ViewModelDecorations
{
public:
    double editorId;
    std::any configuration;
    std::any linesCollection;
    std::any inlineDecorationsComputer;
    std::any cachedModelDecorationsResolver;
    std::any cachedModelDecorationsResolverViewRange;
    std::function<void()> getModelDecorations;
};

} // namespace nextpilot::plotscope::editor::viewModel_viewModelDecorations
