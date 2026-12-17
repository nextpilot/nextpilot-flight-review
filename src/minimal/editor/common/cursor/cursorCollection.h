// 本文件对位 VSCode 1.148.0 src/vs/editor/common/cursor/cursorCollection.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::cursorCollection {

class CursorCollection;

// 对位 cursorCollection.ts :15 class CursorCollection
class CursorCollection
{
public:
    std::any context;
    std::vector<std::any> cursors;
    double lastAddedCursorIndex;
    double index;
    std::any selection;
};

} // namespace nextpilot::plotscope::editor::cursorCollection
