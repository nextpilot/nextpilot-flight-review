// 本文件对位 VSCode 1.148.0 src/vs/editor/common/coordinatesConverter.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::coordinatesConverter {

struct ICoordinatesConverter;
class IdentityCoordinatesConverter;

// 对位 coordinatesConverter.ts :10 interface ICoordinatesConverter
struct ICoordinatesConverter
{
    std::any model;
};

// 对位 coordinatesConverter.ts :32 class IdentityCoordinatesConverter
class IdentityCoordinatesConverter
{
public:
    std::any model;
};

} // namespace nextpilot::plotscope::editor::coordinatesConverter
