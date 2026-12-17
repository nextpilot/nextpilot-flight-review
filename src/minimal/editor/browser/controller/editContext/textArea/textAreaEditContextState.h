// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/editContext/textArea/textAreaEditContextState.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_textArea_textAreaEditContextState {

struct ITextAreaWrapper;
struct ITypeData;
class TextAreaState;

// 对位 controller/editContext/textArea/textAreaEditContextState.ts :12 const _debugComposition
inline const std::any _debugComposition{};

// 对位 controller/editContext/textArea/textAreaEditContextState.ts :14 interface ITextAreaWrapper
struct ITextAreaWrapper
{
};

// 对位 controller/editContext/textArea/textAreaEditContextState.ts :23 interface ITypeData
struct ITypeData
{
    QString text;
    double replacePrevCharCnt;
    double replaceNextCharCnt;
    double positionDelta;
};

// 对位 controller/editContext/textArea/textAreaEditContextState.ts :30 class TextAreaState
class TextAreaState
{
public:
    std::any value;
    std::any selectionStart;
    std::any selectionEnd;
    std::any selection;
    std::any newlineCountBeforeSelection;
    std::any text;
    std::any replacePrevCharCnt;
    std::any replaceNextCharCnt;
    std::any positionDelta;
};

} // namespace nextpilot::plotscope::editor::controller_editContext_textArea_textAreaEditContextState
