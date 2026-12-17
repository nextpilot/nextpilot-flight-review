// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/bracketPairsTextModelPart/bracketPairsTree/ast.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_ast {

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :14 const enum AstNodeKind
enum class AstNodeKind
{
    Text = 0,
    Bracket = 1,
    Pair = 2,
    UnexpectedClosingBracket = 3,
    List = 4,
};

class BaseAstNode;
class PairAstNode;
class ListAstNode;
class TwoThreeListAstNode;
class Immutable23ListAstNode;
class ArrayListAstNode;
class ImmutableArrayListAstNode;
class ImmutableLeafAstNode;
class TextAstNode;
class BracketAstNode;
class InvalidBracketAstNode;

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :22 type AstNode
using AstNode = std::any;

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :27 class BaseAstNode
class BaseAstNode
{
public:
    std::any length;
    std::any openBracketIds;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :91 class PairAstNode
class PairAstNode
{
public:
    std::any openingBracket;
    std::any child;
    std::any closingBracket;
    std::any length;
    std::any missingOpeningBracketIds;
    std::any cachedMinIndentation;
    std::any listHeight;
    std::any item1;
    std::any item2;
    std::any item3;
    std::any children;
    std::any bracketInfo;
    std::any bracketIds;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :192 class ListAstNode
class ListAstNode
{
public:
    std::any cachedMinIndentation;
    std::any length;
    std::any listHeight;
    std::any missingOpeningBracketIds;
    std::any item1;
    std::any item2;
    std::any item3;
    std::any children;
    std::any bracketInfo;
    std::any bracketIds;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :379 class TwoThreeListAstNode
class TwoThreeListAstNode
{
public:
    std::any length;
    std::any listHeight;
    std::any item1;
    std::any item2;
    std::any item3;
    std::any missingOpeningBracketIds;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :489 class Immutable23ListAstNode
class Immutable23ListAstNode
{
public:
    // 行为由对位基准承载
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :502 class ArrayListAstNode
class ArrayListAstNode
{
public:
    std::any length;
    std::any listHeight;
    std::any children;
    std::any missingOpeningBracketIds;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :567 class ImmutableArrayListAstNode
class ImmutableArrayListAstNode
{
public:
    // 行为由对位基准承载
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :579 class ImmutableLeafAstNode
class ImmutableLeafAstNode
{
public:
    // 行为由对位基准承载
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :601 class TextAstNode
class TextAstNode
{
public:
    std::any length;
    std::any bracketInfo;
    std::any bracketIds;
    std::any missingOpeningBracketIds;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :637 class BracketAstNode
class BracketAstNode
{
public:
    std::any length;
    std::any bracketInfo;
    std::any bracketIds;
    std::any missingOpeningBracketIds;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/ast.ts :687 class InvalidBracketAstNode
class InvalidBracketAstNode
{
public:
    std::any missingOpeningBracketIds;
};

} // namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_ast
