// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewLayout/lineHeights.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewLayout_lineHeights {

// 对位 viewLayout/lineHeights.ts :13 const enum PendingChangeKind
enum class PendingChangeKind
{
    InsertOrChange = 0,
    Remove = 1,
    LinesDeleted = 2,
    LinesInserted = 3,
};

class CustomLine;
class LineHeightsManager;
class CustomLineHeightData;
template <typename K, typename T> class ArrayMap;

// 对位 viewLayout/lineHeights.ts :26 class CustomLine
class CustomLine
{
public:
    double index;
    double lineNumber;
    double specialHeight;
    double prefixSum;
    double maximumSpecialHeight;
    QString decorationId;
    bool deleted;
};

// 对位 viewLayout/lineHeights.ts :73 class LineHeightsManager
class LineHeightsManager
{
public:
    std::any decorationIDToCustomLine;
    std::vector<std::any> orderedCustomLines;
    std::vector<std::any> pendingChanges;
    std::any invalidIndex;
    double defaultLineHeight;
    std::any hasPending;
    std::any decorationId;
    std::any startLineNumber;
    std::any endLineNumber;
    double lineHeight;
    std::any map;
};

// 对位 viewLayout/lineHeights.ts :444 class CustomLineHeightData
class CustomLineHeightData
{
public:
    std::any decorationId;
    std::any startLineNumber;
    std::any endLineNumber;
    double lineHeight;
};

// 对位 viewLayout/lineHeights.ts :467 class ArrayMap
template <typename K, typename T> class ArrayMap
{
public:
    std::any map;
};

} // namespace nextpilot::plotscope::editor::viewLayout_lineHeights
