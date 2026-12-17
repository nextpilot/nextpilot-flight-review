// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/folding/browser/foldingModel.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::folding_browser_foldingModel {

struct IDecorationProvider;
struct FoldingModelChangeEvent;
struct ILineMemento;
class FoldingModel;

// 对位 folding/browser/foldingModel.ts :14 interface IDecorationProvider
struct IDecorationProvider
{
};

// 对位 folding/browser/foldingModel.ts :20 interface FoldingModelChangeEvent
struct FoldingModelChangeEvent
{
    std::any model;
    std::optional<std::vector<std::any>> collapseStateChanged;
};

// 对位 folding/browser/foldingModel.ts :25 interface ILineMemento
struct ILineMemento
{
    std::optional<double> checksum;
    std::optional<bool> isCollapsed;
    std::optional<std::any> source;
};

// 对位 folding/browser/foldingModel.ts :31 type CollapseMemento
using CollapseMemento = std::vector<std::any>;

// 对位 folding/browser/foldingModel.ts :33 class FoldingModel
class FoldingModel
{
public:
    std::any textModel;
    std::any decorationProvider;
    std::any regions;
    std::vector<QString> editorDecorationIds;
    std::any onDidChange;
    std::any startLineNumber;
    std::any startColumn;
    std::any endLineNumber;
    std::any endColumn;
    std::any type;
    std::any isCollapsed;
    std::any source;
    std::any checksum;
};

// 对位 folding/browser/foldingModel.ts :326 function toggleCollapseState
inline std::any toggleCollapseState() { return {}; }

// 对位 folding/browser/foldingModel.ts :349 function setCollapseStateLevelsDown
inline std::any setCollapseStateLevelsDown() { return {}; }

// 对位 folding/browser/foldingModel.ts :377 function setCollapseStateLevelsUp
inline std::any setCollapseStateLevelsUp() { return {}; }

// 对位 folding/browser/foldingModel.ts :391 function setCollapseStateUp
inline std::any setCollapseStateUp() { return {}; }

// 对位 folding/browser/foldingModel.ts :407 function setCollapseStateAtLevel
inline std::any setCollapseStateAtLevel() { return {}; }

// 对位 folding/browser/foldingModel.ts :418 function setCollapseStateForRest
inline std::any setCollapseStateForRest() { return {}; }

// 对位 folding/browser/foldingModel.ts :435 function setCollapseStateForMatchingLines
inline std::any setCollapseStateForMatchingLines() { return {}; }

// 对位 folding/browser/foldingModel.ts :454 function setCollapseStateForType
inline std::any setCollapseStateForType() { return {}; }

// 对位 folding/browser/foldingModel.ts :472 function getParentFoldLine
inline std::any getParentFoldLine() { return {}; }

// 对位 folding/browser/foldingModel.ts :497 function getPreviousFoldLine
inline std::any getPreviousFoldLine() { return {}; }

// 对位 folding/browser/foldingModel.ts :555 function getNextFoldLine
inline std::any getNextFoldLine() { return {}; }

} // namespace nextpilot::plotscope::editor::folding_browser_foldingModel
