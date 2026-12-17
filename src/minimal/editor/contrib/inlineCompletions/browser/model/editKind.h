// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/model/editKind.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_editKind {

struct SingleLineTextShape;
struct MultiLineTextShape;
struct InsertLocationRelativeToCursor;
struct InsertProperties;
struct DeleteProperties;
struct ReplaceProperties;
struct IInlineSuggestionEditKindEdit;
class InlineSuggestionEditKind;

// 对位 inlineCompletions/browser/model/editKind.ts :25 interface SingleLineTextShape
struct SingleLineTextShape
{
    std::any kind;
    bool isSingleCharacter;
    std::any singleCharacterKind;
    bool isWord;
    bool isMultipleWords;
    bool isMultipleWhitespace;
    bool hasDuplicatedWhitespace;
};

// 对位 inlineCompletions/browser/model/editKind.ts :35 interface MultiLineTextShape
struct MultiLineTextShape
{
    std::any kind;
    double lineCount;
};

// 对位 inlineCompletions/browser/model/editKind.ts :88 interface InsertLocationRelativeToCursor
struct InsertLocationRelativeToCursor
{
    bool atCursor;
    bool beforeCursorOnSameLine;
    bool afterCursorOnSameLine;
    std::any linesAbove;
    std::any linesBelow;
};

// 对位 inlineCompletions/browser/model/editKind.ts :96 interface InsertProperties
struct InsertProperties
{
    std::any textShape;
    std::any locationShape;
    std::any relativeToCursor;
};

// 对位 inlineCompletions/browser/model/editKind.ts :102 interface DeleteProperties
struct DeleteProperties
{
    std::any textShape;
    bool isAtEndOfLine;
    bool deletesEntireLineContent;
};

// 对位 inlineCompletions/browser/model/editKind.ts :108 interface ReplaceProperties
struct ReplaceProperties
{
    bool isWordToWordReplacement;
    bool isAdditive;
    bool isSubtractive;
    bool isSingleLineToSingleLine;
    bool isSingleLineToMultiLine;
    bool isMultiLineToSingleLine;
};

// 对位 inlineCompletions/browser/model/editKind.ts :119 interface IInlineSuggestionEditKindEdit
struct IInlineSuggestionEditKindEdit
{
    std::any operation;
    std::any properties;
    double charactersInserted;
    double charactersDeleted;
    double linesInserted;
    double linesDeleted;
};

// 对位 inlineCompletions/browser/model/editKind.ts :127 class InlineSuggestionEditKind
class InlineSuggestionEditKind
{
public:
    // 行为由对位基准承载
};

// 对位 inlineCompletions/browser/model/editKind.ts :134 function computeEditKind
inline std::any computeEditKind() { return {}; }

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_editKind
