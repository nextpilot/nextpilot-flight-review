// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/find/browser/replacePattern.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::find_browser_replacePattern {

// 对位 find/browser/replacePattern.ts :9 const enum ReplacePatternKind
enum class ReplacePatternKind
{
    StaticValue = 0,
    DynamicPieces = 1,
};

class StaticValueReplacePattern;
class DynamicPiecesReplacePattern;
class ReplacePattern;
class ReplacePiece;
class ReplacePieceBuilder;

// 对位 find/browser/replacePattern.ts :17 class StaticValueReplacePattern
class StaticValueReplacePattern
{
public:
    // 行为由对位基准承载
};

// 对位 find/browser/replacePattern.ts :25 class DynamicPiecesReplacePattern
class DynamicPiecesReplacePattern
{
public:
    // 行为由对位基准承载
};

// 对位 find/browser/replacePattern.ts :30 class ReplacePattern
class ReplacePattern
{
public:
    std::any state;
    std::any staticValue;
    double matchIndex;
    std::any caseOps;
    QString source;
    double lastCharIndex;
    std::vector<std::any> result;
    double resultLen;
    QString currentStaticPiece;
};

// 对位 find/browser/replacePattern.ts :133 class ReplacePiece
class ReplacePiece
{
public:
    std::any staticValue;
    double matchIndex;
    std::any caseOps;
};

// 对位 find/browser/replacePattern.ts :162 class ReplacePieceBuilder
class ReplacePieceBuilder
{
public:
    QString source;
    double lastCharIndex;
    std::vector<std::any> result;
    double resultLen;
    QString currentStaticPiece;
};

// 对位 find/browser/replacePattern.ts :230 function parseReplaceString
inline std::any parseReplaceString() { return {}; }

} // namespace nextpilot::plotscope::editor::find_browser_replacePattern
