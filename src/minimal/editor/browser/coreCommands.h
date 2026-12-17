// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/coreCommands.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::coreCommands {

// 对位 coreCommands.ts :353 const enum NavigationCommandRevealType
enum class NavigationCommandRevealType
{
    Regular = 0,
    Minimal = 1,
    None = 2,
};

template <typename T> class CoreEditorCommand;
class EditorOrNativeTextInputCommand;
class EditorHandlerCommand;

// 对位 coreCommands.ts :38 class CoreEditorCommand
template <typename T> class CoreEditorCommand
{
public:
    std::any description;
    std::any args;
    std::any name;
    std::any constraint;
    std::any schema;
    std::any Up;
    std::any Right;
    std::any Down;
    std::any Left;
    std::any Line;
    std::any WrappedLine;
    std::any Page;
    std::any HalfPage;
    std::any Editor;
    std::any Column;
    QString to;
    std::optional<QString> by;
    std::optional<double> value;
    std::optional<bool> revealCursor;
    std::optional<bool> select;
    std::any direction;
    std::any unit;
    std::optional<std::any> lineNumber;
    std::optional<QString> at;
    std::any Top;
    std::any Center;
    std::any Bottom;
    std::optional<std::any> source;
    std::any position;
    std::optional<std::any> viewPosition;
    std::any revealType;
    bool inSelectionMode;
    std::any id;
    std::any precondition;
    std::any isReal;
    std::any fromViewLineNumber;
    std::any fromViewVisualColumn;
    std::any toViewLineNumber;
    std::any toViewVisualColumn;
    double mouseColumn;
    bool doColumnSelect;
    std::any kbOpts;
    std::any weight;
    std::any kbExpr;
    std::any primary;
    std::any linux;
    bool isPaged;
    std::any metadata;
    std::optional<double> pageSize;
    std::any staticArgs;
    std::any mac;
    std::any secondary;
    std::optional<bool> wholeLine;
    std::optional<bool> sticky;
    std::any type;
    std::any properties;
    std::any default_;
    std::any win;
    std::any selection;
    std::any when;
    QString handlerId;
};

// 对位 coreCommands.ts :51 namespace EditorScroll_
struct EditorScroll_
{ // 对位 namespace EditorScroll_
    static std::any metadata;
    static std::any RawDirection;
    static std::any RawUnit;
    static std::any enum_;
    static std::any RawAtArgument;
    static std::any MoveTo;
    static std::any MoveToSelect;
    static std::any ColumnSelect;
    static std::any CursorColumnSelectLeft;
    static std::any CursorColumnSelectRight;
    static std::any CursorColumnSelectUp;
    static std::any CursorColumnSelectPageUp;
    static std::any CursorColumnSelectDown;
    static std::any CursorColumnSelectPageDown;
    static std::any CursorMove;
    static std::any CursorLeft;
    static std::any CursorLeftSelect;
    static std::any CursorRight;
    static std::any CursorRightSelect;
    static std::any CursorUp;
    static std::any CursorUpSelect;
    static std::any CursorPageUp;
    static std::any CursorPageUpSelect;
    static std::any CursorDown;
    static std::any CursorDownSelect;
    static std::any CursorPageDown;
    static std::any CursorPageDownSelect;
    static std::any CreateCursor;
    static std::any LastCursorMoveToSelect;
    static std::any CursorHome;
    static std::any CursorHomeSelect;
    static std::any CursorLineStart;
    static std::any CursorLineStartSelect;
    static std::any CursorEnd;
    static std::any CursorEndSelect;
    static std::any CursorLineEnd;
    static std::any CursorLineEndSelect;
    static std::any CursorTop;
    static std::any CursorTopSelect;
    static std::any CursorBottom;
    static std::any CursorBottomSelect;
    static std::any EditorScroll;
    static std::any ScrollLineUp;
    static std::any ScrollPageUp;
    static std::any ScrollEditorTop;
    static std::any ScrollLineDown;
    static std::any ScrollPageDown;
    static std::any ScrollEditorBottom;
    static std::any ScrollLeft;
    static std::any ScrollRight;
    static std::any WordSelect;
    static std::any WordSelectDrag;
    static std::any LastCursorWordSelect;
    static std::any LineSelect;
    static std::any LineSelectDrag;
    static std::any LastCursorLineSelect;
    static std::any LastCursorLineSelectDrag;
    static std::any CancelSelection;
    static std::any RemoveSecondaryCursors;
    static std::any RevealLine;
    static std::any SelectAll;
    static std::any SetSelection;
    static std::any LineBreakInsert;
    static std::any Outdent;
    static std::any Tab;
    static std::any DeleteLeft;
    static std::any DeleteRight;
    static std::any Undo;
    static std::any Redo;
};

// 对位 coreCommands.ts :237 namespace RevealLine_
struct RevealLine_
{ // 对位 namespace RevealLine_
    static std::any metadata;
    static std::any RawAtArgument;
};

// 对位 coreCommands.ts :305 class EditorOrNativeTextInputCommand
class EditorOrNativeTextInputCommand
{
public:
    std::optional<std::any> source;
    std::any position;
    std::optional<std::any> viewPosition;
    std::any revealType;
    bool inSelectionMode;
    std::any id;
    std::any precondition;
    std::any isReal;
    std::any fromViewLineNumber;
    std::any fromViewVisualColumn;
    std::any toViewLineNumber;
    std::any toViewVisualColumn;
    double mouseColumn;
    bool doColumnSelect;
    std::any kbOpts;
    std::any weight;
    std::any kbExpr;
    std::any primary;
    std::any linux;
    bool isPaged;
    std::any metadata;
    std::optional<double> pageSize;
    std::any staticArgs;
    std::any direction;
    std::any unit;
    std::any select;
    std::any value;
    std::any args;
    std::any mac;
    std::any secondary;
    std::optional<bool> wholeLine;
    std::optional<bool> sticky;
    std::any description;
    std::any name;
    std::any schema;
    std::any type;
    std::any properties;
    std::any default_;
    std::any to;
    std::any by;
    std::any revealCursor;
    std::any win;
    std::any selection;
    std::any when;
    QString handlerId;
};

// 对位 coreCommands.ts :368 namespace CoreNavigationCommands
struct CoreNavigationCommands
{ // 对位 namespace CoreNavigationCommands
    static std::any MoveTo;
    static std::any MoveToSelect;
    static std::any ColumnSelect;
    static std::any CursorColumnSelectLeft;
    static std::any CursorColumnSelectRight;
    static std::any CursorColumnSelectUp;
    static std::any CursorColumnSelectPageUp;
    static std::any CursorColumnSelectDown;
    static std::any CursorColumnSelectPageDown;
    static std::any CursorMove;
    static std::any CursorLeft;
    static std::any CursorLeftSelect;
    static std::any CursorRight;
    static std::any CursorRightSelect;
    static std::any CursorUp;
    static std::any CursorUpSelect;
    static std::any CursorPageUp;
    static std::any CursorPageUpSelect;
    static std::any CursorDown;
    static std::any CursorDownSelect;
    static std::any CursorPageDown;
    static std::any CursorPageDownSelect;
    static std::any CreateCursor;
    static std::any LastCursorMoveToSelect;
    static std::any CursorHome;
    static std::any CursorHomeSelect;
    static std::any CursorLineStart;
    static std::any CursorLineStartSelect;
    static std::any CursorEnd;
    static std::any CursorEndSelect;
    static std::any CursorLineEnd;
    static std::any CursorLineEndSelect;
    static std::any CursorTop;
    static std::any CursorTopSelect;
    static std::any CursorBottom;
    static std::any CursorBottomSelect;
    static std::any EditorScroll;
    static std::any ScrollLineUp;
    static std::any ScrollPageUp;
    static std::any ScrollEditorTop;
    static std::any ScrollLineDown;
    static std::any ScrollPageDown;
    static std::any ScrollEditorBottom;
    static std::any ScrollLeft;
    static std::any ScrollRight;
    static std::any WordSelect;
    static std::any WordSelectDrag;
    static std::any LastCursorWordSelect;
    static std::any LineSelect;
    static std::any LineSelectDrag;
    static std::any LastCursorLineSelect;
    static std::any LastCursorLineSelectDrag;
    static std::any CancelSelection;
    static std::any RemoveSecondaryCursors;
    static std::any RevealLine;
    static std::any SelectAll;
    static std::any SetSelection;
    static std::any LineBreakInsert;
    static std::any Outdent;
    static std::any Tab;
    static std::any DeleteLeft;
    static std::any DeleteRight;
    static std::any Undo;
    static std::any Redo;
};

// 对位 coreCommands.ts :1966 namespace CoreEditingCommands
struct CoreEditingCommands
{ // 对位 namespace CoreEditingCommands
    static std::any LineBreakInsert;
    static std::any Outdent;
    static std::any Tab;
    static std::any DeleteLeft;
    static std::any DeleteRight;
    static std::any Undo;
    static std::any Redo;
};

// 对位 coreCommands.ts :2130 class EditorHandlerCommand
class EditorHandlerCommand
{
public:
    QString handlerId;
    std::any id;
    std::any precondition;
};

} // namespace nextpilot::plotscope::editor::coreCommands
