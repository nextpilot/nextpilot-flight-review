// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/pieceTreeTextBuffer/rbTreeBase.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::pieceTreeTextBuffer_rbTreeBase {

// 对位 pieceTreeTextBuffer/rbTreeBase.ts :80 const enum NodeColor
enum class NodeColor
{
    Black = 0,
    Red = 1,
};

class TreeNode;

// 对位 pieceTreeTextBuffer/rbTreeBase.ts :8 class TreeNode
class TreeNode
{
public:
    std::any parent;
    std::any left;
    std::any right;
    std::any color;
    std::any piece;
    double size_left;
    double lf_left;
};

// 对位 pieceTreeTextBuffer/rbTreeBase.ts :85 const SENTINEL
inline const std::any SENTINEL{};

// 对位 pieceTreeTextBuffer/rbTreeBase.ts :91 function leftest
inline std::any leftest() { return {}; }

// 对位 pieceTreeTextBuffer/rbTreeBase.ts :98 function righttest
inline std::any righttest() { return {}; }

// 对位 pieceTreeTextBuffer/rbTreeBase.ts :125 function leftRotate
inline std::any leftRotate() { return {}; }

// 对位 pieceTreeTextBuffer/rbTreeBase.ts :148 function rightRotate
inline std::any rightRotate() { return {}; }

// 对位 pieceTreeTextBuffer/rbTreeBase.ts :172 function rbDelete
inline std::any rbDelete() { return {}; }

// 对位 pieceTreeTextBuffer/rbTreeBase.ts :333 function fixInsert
inline std::any fixInsert() { return {}; }

// 对位 pieceTreeTextBuffer/rbTreeBase.ts :378 function updateTreeMetadata
inline std::any updateTreeMetadata() { return {}; }

// 对位 pieceTreeTextBuffer/rbTreeBase.ts :390 function recomputeTreeMetadata
inline std::any recomputeTreeMetadata() { return {}; }

} // namespace nextpilot::plotscope::editor::pieceTreeTextBuffer_rbTreeBase
