// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/supports/indentationLineProcessor.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::supports_indentationLineProcessor {

class ProcessedIndentRulesSupport;
class IndentationContextProcessor;
class IndentationLineProcessor;

// 对位 supports/indentationLineProcessor.ts :22 class ProcessedIndentRulesSupport
class ProcessedIndentRulesSupport
{
public:
    std::any indentRulesSupport;
    std::any indentationLineProcessor;
    std::any model;
    std::any languageConfigurationService;
};

// 对位 supports/indentationLineProcessor.ts :77 class IndentationContextProcessor
class IndentationContextProcessor
{
public:
    std::any model;
    std::any indentationLineProcessor;
    std::any languageConfigurationService;
    std::any beforeRangeProcessedTokens;
    std::any afterRangeProcessedTokens;
    std::any previousLineProcessedTokens;
};

// 对位 supports/indentationLineProcessor.ts :172 class IndentationLineProcessor
class IndentationLineProcessor
{
public:
    std::any model;
    std::any languageConfigurationService;
};

// 对位 supports/indentationLineProcessor.ts :228 function isLanguageDifferentFromLineStart
inline std::any isLanguageDifferentFromLineStart() { return {}; }

} // namespace nextpilot::plotscope::editor::supports_indentationLineProcessor
