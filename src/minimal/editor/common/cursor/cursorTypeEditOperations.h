// 本文件对位 VSCode 1.148.0 src/vs/editor/common/cursor/cursorTypeEditOperations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::cursorTypeEditOperations {

class AutoIndentOperation;
class AutoClosingOvertypeOperation;
class AutoClosingOvertypeWithInterceptorsOperation;
class AutoClosingOpenCharTypeOperation;
class CompositionEndOvertypeOperation;
class SurroundSelectionOperation;
class InterceptorElectricCharOperation;
class SimpleCharacterTypeOperation;
class EnterOperation;
class PasteOperation;
class CompositionOperation;
class TypeWithoutInterceptorsOperation;
class TabOperation;
class BaseTypeWithAutoClosingCommand;
class TypeWithAutoClosingCommand;
class TypeWithIndentationAndAutoClosingCommand;

// 对位 cursorTypeEditOperations.ts :29 class AutoIndentOperation
class AutoIndentOperation
{
public:
    std::function<void()> shiftIndent;
    std::function<void()> unshiftIndent;
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
    std::any followUp;
    std::any lineNumber;
    std::any column;
    std::function<void()> normalizeIndentation;
    std::any isUnshift;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any useTabStops;
    std::any autoIndent;
    QString openCharacter;
    QString closeCharacter;
    std::any closeCharacterRange;
    std::any enclosingRange;
    std::any autoIndentationEdit;
    std::any autoClosingEdit;
};

// 对位 cursorTypeEditOperations.ts :115 class AutoClosingOvertypeOperation
class AutoClosingOvertypeOperation
{
public:
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
};

// 对位 cursorTypeEditOperations.ts :139 class AutoClosingOvertypeWithInterceptorsOperation
class AutoClosingOvertypeWithInterceptorsOperation
{
public:
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
    std::any followUp;
    std::any lineNumber;
    std::any column;
    std::function<void()> unshiftIndent;
    std::function<void()> shiftIndent;
    std::function<void()> normalizeIndentation;
    std::any isUnshift;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any useTabStops;
    std::any autoIndent;
    QString openCharacter;
    QString closeCharacter;
    std::any closeCharacterRange;
    std::any enclosingRange;
    std::any autoIndentationEdit;
    std::any autoClosingEdit;
};

// 对位 cursorTypeEditOperations.ts :154 class AutoClosingOpenCharTypeOperation
class AutoClosingOpenCharTypeOperation
{
public:
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
    std::any followUp;
    std::any lineNumber;
    std::any column;
    std::function<void()> unshiftIndent;
    std::function<void()> shiftIndent;
    std::function<void()> normalizeIndentation;
    std::any isUnshift;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any useTabStops;
    std::any autoIndent;
    QString openCharacter;
    QString closeCharacter;
    std::any closeCharacterRange;
    std::any enclosingRange;
    std::any autoIndentationEdit;
    std::any autoClosingEdit;
};

// 对位 cursorTypeEditOperations.ts :413 class CompositionEndOvertypeOperation
class CompositionEndOvertypeOperation
{
public:
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
};

// 对位 cursorTypeEditOperations.ts :428 class SurroundSelectionOperation
class SurroundSelectionOperation
{
public:
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
    std::any lineNumber;
    std::any column;
    std::function<void()> unshiftIndent;
    std::function<void()> shiftIndent;
    std::function<void()> normalizeIndentation;
    std::any isUnshift;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any useTabStops;
    std::any autoIndent;
    QString openCharacter;
    QString closeCharacter;
    std::any closeCharacterRange;
    std::any enclosingRange;
    std::any autoIndentationEdit;
    std::any autoClosingEdit;
};

// 对位 cursorTypeEditOperations.ts :487 class InterceptorElectricCharOperation
class InterceptorElectricCharOperation
{
public:
    std::any lineNumber;
    std::any column;
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
    std::function<void()> unshiftIndent;
    std::function<void()> shiftIndent;
    std::function<void()> normalizeIndentation;
    std::any isUnshift;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any useTabStops;
    std::any autoIndent;
    QString openCharacter;
    QString closeCharacter;
    std::any closeCharacterRange;
    std::any enclosingRange;
    std::any autoIndentationEdit;
    std::any autoClosingEdit;
};

// 对位 cursorTypeEditOperations.ts :555 class SimpleCharacterTypeOperation
class SimpleCharacterTypeOperation
{
public:
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
    std::function<void()> unshiftIndent;
    std::function<void()> shiftIndent;
    std::function<void()> normalizeIndentation;
    std::any isUnshift;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any useTabStops;
    std::any autoIndent;
    QString openCharacter;
    QString closeCharacter;
    std::any closeCharacterRange;
    std::any enclosingRange;
    std::any autoIndentationEdit;
    std::any autoClosingEdit;
};

// 对位 cursorTypeEditOperations.ts :573 class EnterOperation
class EnterOperation
{
public:
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
    std::function<void()> unshiftIndent;
    std::function<void()> shiftIndent;
    std::function<void()> normalizeIndentation;
    std::any isUnshift;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any useTabStops;
    std::any autoIndent;
    QString openCharacter;
    QString closeCharacter;
    std::any closeCharacterRange;
    std::any enclosingRange;
    std::any autoIndentationEdit;
    std::any autoClosingEdit;
};

// 对位 cursorTypeEditOperations.ts :709 class PasteOperation
class PasteOperation
{
public:
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
    std::any isUnshift;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any useTabStops;
    std::any autoIndent;
    QString openCharacter;
    QString closeCharacter;
    std::any closeCharacterRange;
    std::any enclosingRange;
    std::any autoIndentationEdit;
    std::any autoClosingEdit;
};

// 对位 cursorTypeEditOperations.ts :804 class CompositionOperation
class CompositionOperation
{
public:
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
    std::any isUnshift;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any useTabStops;
    std::any autoIndent;
    QString openCharacter;
    QString closeCharacter;
    std::any closeCharacterRange;
    std::any enclosingRange;
    std::any autoIndentationEdit;
    std::any autoClosingEdit;
};

// 对位 cursorTypeEditOperations.ts :829 class TypeWithoutInterceptorsOperation
class TypeWithoutInterceptorsOperation
{
public:
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
};

// 对位 cursorTypeEditOperations.ts :844 class TabOperation
class TabOperation
{
public:
    std::any isUnshift;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any useTabStops;
    std::any autoIndent;
    QString openCharacter;
    QString closeCharacter;
    std::any closeCharacterRange;
    std::any enclosingRange;
    std::any autoIndentationEdit;
    std::any autoClosingEdit;
};

// 对位 cursorTypeEditOperations.ts :942 class BaseTypeWithAutoClosingCommand
class BaseTypeWithAutoClosingCommand
{
public:
    QString openCharacter;
    QString closeCharacter;
    std::any closeCharacterRange;
    std::any enclosingRange;
};

// 对位 cursorTypeEditOperations.ts :964 class TypeWithAutoClosingCommand
class TypeWithAutoClosingCommand
{
public:
    // 行为由对位基准承载
};

// 对位 cursorTypeEditOperations.ts :980 class TypeWithIndentationAndAutoClosingCommand
class TypeWithIndentationAndAutoClosingCommand
{
public:
    std::any autoIndentationEdit;
    std::any autoClosingEdit;
};

// 对位 cursorTypeEditOperations.ts :1098 function shiftIndent
inline std::any shiftIndent() { return {}; }

// 对位 cursorTypeEditOperations.ts :1103 function unshiftIndent
inline std::any unshiftIndent() { return {}; }

// 对位 cursorTypeEditOperations.ts :1108 function shouldSurroundChar
inline std::any shouldSurroundChar() { return {}; }

} // namespace nextpilot::plotscope::editor::cursorTypeEditOperations
