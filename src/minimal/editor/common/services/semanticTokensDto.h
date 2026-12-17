// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/semanticTokensDto.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::semanticTokensDto {

// 对位 semanticTokensDto.ts :23 const enum EncodedSemanticTokensType
enum class EncodedSemanticTokensType
{
    Full = 1,
    Delta = 2,
};

struct IFullSemanticTokensDto;
struct IDeltaSemanticTokensDto;

// 对位 semanticTokensDto.ts :9 interface IFullSemanticTokensDto
struct IFullSemanticTokensDto
{
    double id;
    std::any type;
    std::any data;
};

// 对位 semanticTokensDto.ts :15 interface IDeltaSemanticTokensDto
struct IDeltaSemanticTokensDto
{
    double id;
    std::any type;
    std::vector<std::any> deltas;
};

// 对位 semanticTokensDto.ts :21 type ISemanticTokensDto
using ISemanticTokensDto = std::any;

// 对位 semanticTokensDto.ts :67 function encodeSemanticTokensDto
inline std::any encodeSemanticTokensDto() { return {}; }

// 对位 semanticTokensDto.ts :121 function decodeSemanticTokensDto
inline std::any decodeSemanticTokensDto() { return {}; }

} // namespace nextpilot::plotscope::editor::semanticTokensDto
