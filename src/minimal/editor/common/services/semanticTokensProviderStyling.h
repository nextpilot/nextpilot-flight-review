// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/semanticTokensProviderStyling.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::semanticTokensProviderStyling {

// 对位 semanticTokensProviderStyling.ts :13 const enum SemanticTokensProviderStylingConstants
enum class SemanticTokensProviderStylingConstants
{
};

// 对位 semanticTokensProviderStyling.ts :138 const enum SemanticColoringConstants
enum class SemanticColoringConstants
{
    DesiredTokensPerArea = 400,
    DesiredMaxAreas = 1024,
};

class SemanticTokensProviderStyling;
class HashTableEntry;
class HashTable;

// 对位 semanticTokensProviderStyling.ts :19 class SemanticTokensProviderStyling
class SemanticTokensProviderStyling
{
public:
    std::any hashTable;
    std::any legend;
    double tokenTypeIndex;
    double tokenModifierSet;
    double languageId;
    double metadata;
    std::any next;
    double elementsCount;
    double currentLengthIndex;
    double currentLength;
    double growCount;
    std::vector<std::any> elements;
};

// 对位 semanticTokensProviderStyling.ts :152 function toMultilineTokens2
inline std::any toMultilineTokens2() { return {}; }

// 对位 semanticTokensProviderStyling.ts :243 class HashTableEntry
class HashTableEntry
{
public:
    double tokenTypeIndex;
    double tokenModifierSet;
    double languageId;
    double metadata;
    std::any next;
};

// 对位 semanticTokensProviderStyling.ts :259 class HashTable
class HashTable
{
public:
    double elementsCount;
    double currentLengthIndex;
    double currentLength;
    double growCount;
    std::vector<std::any> elements;
};

} // namespace nextpilot::plotscope::editor::semanticTokensProviderStyling
