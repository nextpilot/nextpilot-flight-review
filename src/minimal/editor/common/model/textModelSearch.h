// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/textModelSearch.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::textModelSearch {

class SearchParams;
class LineFeedCounter;
class TextModelSearch;
class Searcher;

// 对位 textModelSearch.ts :16 class SearchParams
class SearchParams
{
public:
    QString searchString;
    bool isRegex;
    bool matchCase;
    std::any wordSeparators;
    std::any wholeWord;
    std::any multiline;
    std::any global;
    std::any unicode;
    std::vector<double> lineFeedsOffsets;
    std::any searchRegex;
    double prevMatchStartIndex;
    double prevMatchLength;
};

// 对位 textModelSearch.ts :69 function isMultilineRegexSource
inline std::any isMultilineRegexSource() { return {}; }

// 对位 textModelSearch.ts :101 function createFindMatch
inline std::any createFindMatch() { return {}; }

// 对位 textModelSearch.ts :112 class LineFeedCounter
class LineFeedCounter
{
public:
    std::vector<double> lineFeedsOffsets;
    std::any wordSeparators;
    std::any searchRegex;
    double prevMatchStartIndex;
    double prevMatchLength;
};

// 对位 textModelSearch.ts :161 class TextModelSearch
class TextModelSearch
{
public:
    std::any wordSeparators;
    std::any searchRegex;
    double prevMatchStartIndex;
    double prevMatchLength;
};

// 对位 textModelSearch.ts :487 function isValidMatch
inline std::any isValidMatch() { return {}; }

// 对位 textModelSearch.ts :494 class Searcher
class Searcher
{
public:
    std::any wordSeparators;
    std::any searchRegex;
    double prevMatchStartIndex;
    double prevMatchLength;
};

} // namespace nextpilot::plotscope::editor::textModelSearch
