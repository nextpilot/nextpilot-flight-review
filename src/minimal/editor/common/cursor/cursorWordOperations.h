// 本文件对位 VSCode 1.148.0 src/vs/editor/common/cursor/cursorWordOperations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::cursorWordOperations {

// 对位 cursorWordOperations.ts :38 const enum WordType
enum class WordType
{
    None = 0,
    Regular = 1,
    Separator = 2,
};

// 对位 cursorWordOperations.ts :44 const enum WordNavigationType
enum class WordNavigationType
{
    WordStart = 0,
    WordStartFast = 1,
    WordEnd = 2,
    WordAccessibility = 3,
    prevWordOnLine = 4,
    nextWordOnLine = 5,
};

struct IFindWordResult;
struct DeleteWordContext;
class WordOperations;
class WordPartOperations;

// 对位 cursorWordOperations.ts :19 interface IFindWordResult
struct IFindWordResult
{
    double start;
    double end;
    std::any wordType;
    std::any nextCharClass;
};

// 对位 cursorWordOperations.ts :51 interface DeleteWordContext
struct DeleteWordContext
{
    std::any wordSeparators;
    std::any model;
    std::any selection;
    bool whitespaceHeuristics;
    std::any autoClosingDelete;
    std::any autoClosingBrackets;
    std::any autoClosingQuotes;
    std::any autoClosingPairs;
    std::vector<std::any> autoClosedCharacters;
};

// 对位 cursorWordOperations.ts :63 class WordOperations
class WordOperations
{
public:
    std::any word;
    std::any startColumn;
    std::any endColumn;
};

// 对位 cursorWordOperations.ts :824 class WordPartOperations
class WordPartOperations
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::cursorWordOperations
