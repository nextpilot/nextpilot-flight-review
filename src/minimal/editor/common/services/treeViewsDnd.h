// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/treeViewsDnd.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::treeViewsDnd {

struct ITreeViewsDnDService;
template <typename T> class TreeViewsDnDService;
class DraggedTreeItemsIdentifier;

// 对位 treeViewsDnd.ts :6 interface ITreeViewsDnDService
struct ITreeViewsDnDService
{
    std::any serviceBrand;
};

// 对位 treeViewsDnd.ts :13 class TreeViewsDnDService
template <typename T> class TreeViewsDnDService
{
public:
    std::any serviceBrand;
    std::any dragOperations;
};

// 对位 treeViewsDnd.ts :32 class DraggedTreeItemsIdentifier
class DraggedTreeItemsIdentifier
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::treeViewsDnd
