// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/intervalTree.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::intervalTree {

// 对位 intervalTree.ts :14 const enum ClassName
enum class ClassName
{
};

// 对位 intervalTree.ts :24 const enum NodeColor
enum class NodeColor
{
    Black = 0,
    Red = 1,
};

// 对位 intervalTree.ts :29 const enum Constants
enum class Constants
{
    ColorOffset = 0,
    IsVisitedOffset = 1,
    IsForValidationOffset = 2,
    StickinessOffset = 3,
    CollapseOnReplaceEditOffset = 5,
    IsMarginOffset = 6,
    AffectsFontOffset = 7,
};

// 对位 intervalTree.ts :390 const enum MarkerMoveSemantics
enum class MarkerMoveSemantics
{
    MarkerDefined = 0,
    ForceMove = 1,
    ForceStay = 2,
};

class IntervalNode;
class IntervalTree;

// 对位 intervalTree.ts :81 function getNodeColor
inline std::any getNodeColor() { return {}; }

// 对位 intervalTree.ts :137 function setNodeStickiness
inline std::any setNodeStickiness() { return {}; }

// 对位 intervalTree.ts :141 class IntervalNode
class IntervalNode
{
public:
    double metadata;
    std::any parent;
    std::any left;
    std::any right;
    double start;
    double end;
    double delta;
    double maxEnd;
    QString id;
    double ownerId;
    std::any options;
    double cachedVersionId;
    double cachedAbsoluteStart;
    double cachedAbsoluteEnd;
    std::any range;
    std::any root;
    bool requestNormalizeDelta;
};

// 对位 intervalTree.ts :237 const SENTINEL
inline const std::any SENTINEL{};

// 对位 intervalTree.ts :243 class IntervalTree
class IntervalTree
{
public:
    std::any root;
    bool requestNormalizeDelta;
};

// 对位 intervalTree.ts :416 function nodeAcceptEdit
inline std::any nodeAcceptEdit() { return {}; }

// 对位 intervalTree.ts :1253 function recomputeMaxEnd
inline std::any recomputeMaxEnd() { return {}; }

// 对位 intervalTree.ts :1275 function intervalCompare
inline std::any intervalCompare() { return {}; }

} // namespace nextpilot::plotscope::editor::intervalTree
