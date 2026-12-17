// 本文件对位 VSCode 1.148.0 src/vs/editor/common/modelLineProjectionData.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::modelLineProjectionData {

class ModelLineProjectionData;
class InjectedText;
class OutputPosition;
struct ILineBreaksComputerContext;
struct ILineBreaksComputerFactory;
struct ILineBreaksComputer;

// 对位 modelLineProjectionData.ts :38 class ModelLineProjectionData
class ModelLineProjectionData
{
public:
    std::any injectionOffsets;
    std::any injectionOptions;
    std::any breakOffsets;
    std::any breakOffsetsVisibleColumn;
    double wrappedTextIndentLength;
    std::any options;
    std::any injectedTextIndex;
    std::any offsetInInputWithInjections;
    double outputLineIndex;
    double outputOffset;
};

// 对位 modelLineProjectionData.ts :309 class InjectedText
class InjectedText
{
public:
    // 行为由对位基准承载
};

// 对位 modelLineProjectionData.ts :313 class OutputPosition
class OutputPosition
{
public:
    double outputLineIndex;
    double outputOffset;
};

// 对位 modelLineProjectionData.ts :331 interface ILineBreaksComputerContext
struct ILineBreaksComputerContext
{
};

// 对位 modelLineProjectionData.ts :336 interface ILineBreaksComputerFactory
struct ILineBreaksComputerFactory
{
};

// 对位 modelLineProjectionData.ts :340 interface ILineBreaksComputer
struct ILineBreaksComputer
{
};

} // namespace nextpilot::plotscope::editor::modelLineProjectionData
