// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/editStack.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::editStack {

class SingleModelEditStackData;
struct IUndoRedoDelegate;
class SingleModelEditStackElement;
class MultiModelEditStackElement;
class EditStack;

// 对位 editStack.ts :24 class SingleModelEditStackData
class SingleModelEditStackData
{
public:
    std::any beforeVersionId;
    std::any afterVersionId;
    std::any beforeEOL;
    std::any afterEOL;
    std::any beforeCursorState;
    std::any afterCursorState;
    std::vector<std::any> changes;
    std::any model;
    std::any data;
    std::any label;
    std::any code;
    bool isOpen;
    std::vector<std::any> editStackElementsArr;
    std::any editStackElementsMap;
    std::any delegate;
    std::vector<std::any> editStackElements;
    std::any undoRedoService;
};

// 对位 editStack.ts :145 interface IUndoRedoDelegate
struct IUndoRedoDelegate
{
};

// 对位 editStack.ts :149 class SingleModelEditStackElement
class SingleModelEditStackElement
{
public:
    std::any model;
    std::any data;
    std::any label;
    std::any code;
    std::any beforeCursorState;
    bool isOpen;
    std::vector<std::any> editStackElementsArr;
    std::any editStackElementsMap;
    std::any delegate;
    std::vector<std::any> editStackElements;
    std::any undoRedoService;
};

// 对位 editStack.ts :243 class MultiModelEditStackElement
class MultiModelEditStackElement
{
public:
    bool isOpen;
    std::vector<std::any> editStackElementsArr;
    std::any editStackElementsMap;
    std::any delegate;
    std::any label;
    std::any code;
    std::vector<std::any> editStackElements;
    std::any model;
    std::any undoRedoService;
};

// 对位 editStack.ts :366 type EditStackElement
using EditStackElement = std::any;

// 对位 editStack.ts :377 function isEditStackElement
inline std::any isEditStackElement() { return {}; }

// 对位 editStack.ts :384 class EditStack
class EditStack
{
public:
    std::any model;
    std::any undoRedoService;
};

} // namespace nextpilot::plotscope::editor::editStack
