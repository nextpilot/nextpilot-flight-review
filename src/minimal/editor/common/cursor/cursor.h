// 本文件对位 VSCode 1.148.0 src/vs/editor/common/cursor/cursor.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::cursor {

class CursorsController;
class CursorModelState;
class AutoClosedAction;
struct IExecContext;
struct ICommandData;
struct ICommandsData;
class CommandExecutor;
class CompositionLineState;
class CompositionState;

// 对位 cursor.ts :27 class CursorsController
class CursorsController
{
public:
    std::any model;
    double knownModelVersionId;
    std::any viewModel;
    std::any coordinatesConverter;
    std::any context;
    std::any cursors;
    bool hasFocus;
    bool isHandling;
    std::any compositionState;
    std::any columnSelectData;
    std::vector<std::any> autoClosedActions;
    std::any prevEditOperationType;
    std::any inSelectionMode;
    std::any selectionStart;
    std::any lineNumber;
    std::any column;
    std::any position;
    std::any selectionStartLineNumber;
    std::any selectionStartColumn;
    std::any positionLineNumber;
    std::any positionColumn;
    std::any isReal;
    std::any fromViewLineNumber;
    std::any fromViewVisualColumn;
    std::any toViewLineNumber;
    std::any toViewVisualColumn;
    std::any range;
    std::any options;
    std::any description;
    std::any inlineClassName;
    std::any stickiness;
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
    std::any modelVersionId;
    std::any cursorState;
    std::vector<QString> autoClosedCharactersDecorations;
    std::vector<QString> autoClosedEnclosingDecorations;
    std::vector<std::any> selectionsBefore;
    std::vector<QString> trackedRanges;
    std::vector<std::any> trackedRangesDirection;
    std::vector<std::any> operations;
    bool hadTrackedEditOperation;
    std::function<void()> getInverseEditOperations;
    std::function<void()> getTrackedSelection;
    std::any identifier;
    std::any major;
    std::any minor;
    std::any text;
    std::any forceMoveMarkers;
    std::any isAutoWhitespaceEdit;
    std::any addEditOperation;
    std::any addTrackedEditOperation;
    std::any trackSelection;
    std::any startSelectionOffset;
    double endSelectionOffset;
    std::any original;
};

// 对位 cursor.ts :652 class CursorModelState
class CursorModelState
{
public:
    std::any modelVersionId;
    std::any cursorState;
};

// 对位 cursor.ts :682 class AutoClosedAction
class AutoClosedAction
{
public:
    std::any model;
    std::vector<QString> autoClosedCharactersDecorations;
    std::vector<QString> autoClosedEnclosingDecorations;
    std::vector<std::any> selectionsBefore;
    std::vector<QString> trackedRanges;
    std::vector<std::any> trackedRangesDirection;
    std::vector<std::any> operations;
    bool hadTrackedEditOperation;
    std::function<void()> getInverseEditOperations;
    std::function<void()> getTrackedSelection;
    std::any identifier;
    std::any major;
    std::any minor;
    std::any range;
    std::any text;
    std::any forceMoveMarkers;
    std::any isAutoWhitespaceEdit;
    std::any addEditOperation;
    std::any addTrackedEditOperation;
    std::any trackSelection;
    std::any lineNumber;
    std::any startSelectionOffset;
    double endSelectionOffset;
    std::any original;
};

// 对位 cursor.ts :750 interface IExecContext
struct IExecContext
{
    std::any model;
    std::vector<std::any> selectionsBefore;
    std::vector<QString> trackedRanges;
    std::vector<std::any> trackedRangesDirection;
};

// 对位 cursor.ts :757 interface ICommandData
struct ICommandData
{
    std::vector<std::any> operations;
    bool hadTrackedEditOperation;
};

// 对位 cursor.ts :762 interface ICommandsData
struct ICommandsData
{
    std::vector<std::any> operations;
    bool hadTrackedEditOperation;
};

// 对位 cursor.ts :767 class CommandExecutor
class CommandExecutor
{
public:
    std::any model;
    std::any selectionsBefore;
    std::any trackedRanges;
    std::vector<std::any> trackedRangesDirection;
    std::function<void()> getInverseEditOperations;
    std::function<void()> getTrackedSelection;
    std::any operations;
    std::any hadTrackedEditOperation;
    std::any identifier;
    std::any major;
    std::any minor;
    std::any range;
    std::any text;
    std::any forceMoveMarkers;
    std::any isAutoWhitespaceEdit;
    std::any addEditOperation;
    std::any addTrackedEditOperation;
    std::any trackSelection;
    std::any lineNumber;
    std::any startSelectionOffset;
    double endSelectionOffset;
    std::any original;
};

// 对位 cursor.ts :1044 class CompositionLineState
class CompositionLineState
{
public:
    std::any text;
    std::any lineNumber;
    std::any startSelectionOffset;
    double endSelectionOffset;
};

// 对位 cursor.ts :1053 class CompositionState
class CompositionState
{
public:
    std::any original;
};

} // namespace nextpilot::plotscope::editor::cursor
