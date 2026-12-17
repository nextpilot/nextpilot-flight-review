// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewModel/monospaceLineBreaksComputer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewModel_monospaceLineBreaksComputer {

// 对位 viewModel/monospaceLineBreaksComputer.ts :60 const enum CharacterClass
enum class CharacterClass
{
    NONE = 0,
    BREAK_BEFORE = 1,
    BREAK_AFTER = 2,
    BREAK_IDEOGRAPHIC = 3,
};

class MonospaceLineBreaksComputerFactory;
class WrappingCharacterClassifier;

// 对位 viewModel/monospaceLineBreaksComputer.ts :15 class MonospaceLineBreaksComputerFactory
class MonospaceLineBreaksComputerFactory
{
public:
    std::any classifier;
    std::function<void()> addRequest;
    std::function<void()> finalize;
};

// 对位 viewModel/monospaceLineBreaksComputer.ts :67 class WrappingCharacterClassifier
class WrappingCharacterClassifier
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::viewModel_monospaceLineBreaksComputer
