// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewLayout/linesLayout.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewLayout_linesLayout {

struct IPendingChange;
struct IPendingRemove;
class PendingChanges;
class EditorWhitespace;
class LinesLayout;

// 对位 viewLayout/linesLayout.ts :10 interface IPendingChange
struct IPendingChange
{
    // 类型别名式/标记接口
};

// 对位 viewLayout/linesLayout.ts :11 interface IPendingRemove
struct IPendingRemove
{
    // 类型别名式/标记接口
};

// 对位 viewLayout/linesLayout.ts :13 class PendingChanges
class PendingChanges
{
public:
    bool hasPending;
    std::vector<std::any> inserts;
    std::vector<std::any> changes;
    std::vector<std::any> removes;
};

// 对位 viewLayout/linesLayout.ts :59 class EditorWhitespace
class EditorWhitespace
{
public:
    QString id;
    double afterLineNumber;
    double ordinal;
    double height;
    double minWidth;
    double prefixSum;
};

// 对位 viewLayout/linesLayout.ts :83 class LinesLayout
class LinesLayout
{
public:
    QString instanceId;
    std::any pendingChanges;
    double lastWhitespaceId;
    std::vector<std::any> arr;
    double prefixSumValidIndex;
    double minWidth;
    double lineCount;
    double paddingTop;
    double paddingBottom;
    std::any lineHeightsManager;
    std::function<void()> insertOrChangeCustomLineHeight;
    std::function<void()> removeCustomLineHeight;
    std::function<void()> insertWhitespace;
    std::function<void()> changeOneWhitespace;
    std::function<void()> removeWhitespace;
    std::any bigNumbersDelta;
    std::any startLineNumber;
    std::any endLineNumber;
    std::any relativeVerticalOffset;
    std::any centeredLineNumber;
    std::any completelyVisibleStartLineNumber;
    std::any completelyVisibleEndLineNumber;
    std::any lineHeight;
    std::any id;
    std::any afterLineNumber;
    std::any verticalOffset;
    std::any height;
};

} // namespace nextpilot::plotscope::editor::viewLayout_linesLayout
