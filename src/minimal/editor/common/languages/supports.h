// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/supports.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::supports {

// 对位 supports.ts :94 const enum IgnoreBracketsInTokens
enum class IgnoreBracketsInTokens
{
};

class ScopedLineTokens;

// 对位 supports.ts :10 function createScopedLineTokens
inline std::any createScopedLineTokens() { return {}; }

// 对位 supports.ts :35 class ScopedLineTokens
class ScopedLineTokens
{
public:
    std::any scopedLineTokensBrand;
    std::any languageIdCodec;
    QString languageId;
    std::any actual;
    double firstTokenIndex;
    double lastTokenIndex;
    double firstCharOffset;
    double lastCharOffset;
};

// 对位 supports.ts :98 function ignoreBracketsInToken
inline std::any ignoreBracketsInToken() { return {}; }

} // namespace nextpilot::plotscope::editor::supports
