// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/autoIndent.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::autoIndent {

struct IVirtualModel;
struct IIndentConverter;

// 对位 autoIndent.ts :17 interface IVirtualModel
struct IVirtualModel
{
    std::any tokenization;
};

// 对位 autoIndent.ts :27 interface IIndentConverter
struct IIndentConverter
{
};

// 对位 autoIndent.ts :75 function getInheritIndentForLine
inline std::any getInheritIndentForLine() { return {}; }

// 对位 autoIndent.ts :219 function getGoodIndentForLine
inline std::any getGoodIndentForLine() { return {}; }

// 对位 autoIndent.ts :304 function getIndentForEnter
inline std::any getIndentForEnter() { return {}; }

// 对位 autoIndent.ts :360 function getIndentActionForType
inline std::any getIndentActionForType() { return {}; }

// 对位 autoIndent.ts :435 function getIndentMetadata
inline std::any getIndentMetadata() { return {}; }

} // namespace nextpilot::plotscope::editor::autoIndent
