// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/minimap/minimapDirtyRows.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_minimap_minimapDirtyRows {

struct IDirtyRows;
class RowSignatures;
struct IRecordedDrawing;
class RecordedFrame;

// 对位 viewParts/minimap/minimapDirtyRows.ts :9 interface IDirtyRows
struct IDirtyRows
{
    double start;
    double end;
};

// 对位 viewParts/minimap/minimapDirtyRows.ts :18 class RowSignatures
class RowSignatures
{
public:
    std::vector<QString> rows;
    double top;
    double bottom;
    std::function<void()> draw;
    std::vector<std::any> drawings;
};

// 对位 viewParts/minimap/minimapDirtyRows.ts :67 interface IRecordedDrawing
struct IRecordedDrawing
{
    double top;
    double bottom;
    std::function<void()> draw;
};

// 对位 viewParts/minimap/minimapDirtyRows.ts :77 class RecordedFrame
class RecordedFrame
{
public:
    std::vector<std::any> drawings;
    std::any rows;
};

} // namespace nextpilot::plotscope::editor::viewParts_minimap_minimapDirtyRows
