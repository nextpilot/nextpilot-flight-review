// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/textResourceConfiguration.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::textResourceConfiguration {

struct ITextResourceConfigurationChangeEvent;
struct ITextResourceConfigurationService;
struct ITextResourcePropertiesService;

// 对位 textResourceConfiguration.ts :12 const ITextResourceConfigurationService
inline const std::any ITextResourceConfigurationService{};

// 对位 textResourceConfiguration.ts :14 interface ITextResourceConfigurationChangeEvent
struct ITextResourceConfigurationChangeEvent
{
    std::any affectedKeys;
};

// 对位 textResourceConfiguration.ts :79 const ITextResourcePropertiesService
inline const std::any ITextResourcePropertiesService{};

} // namespace nextpilot::plotscope::editor::textResourceConfiguration
