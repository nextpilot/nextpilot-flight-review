// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/editContext/textArea/textAreaEditContextInput.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_textArea_textAreaEditContextInput {

struct ICompositionData;
struct IPasteData;
struct ITextAreaInputHost;
struct ICompositionStartEvent;
struct ICompleteTextAreaWrapper;
struct IBrowser;
class CompositionContext;
class TextAreaInput;
class TextAreaWrapper;

// 对位 controller/editContext/textArea/textAreaEditContextInput.ts :25 namespace TextAreaSyntethicEvents
struct TextAreaSyntethicEvents
{ // 对位 namespace TextAreaSyntethicEvents
    static std::any Tap;
};

// 对位 controller/editContext/textArea/textAreaEditContextInput.ts :29 interface ICompositionData
struct ICompositionData
{
    QString data;
};

// 对位 controller/editContext/textArea/textAreaEditContextInput.ts :34 interface IPasteData
struct IPasteData
{
    QString text;
    std::any metadata;
};

// 对位 controller/editContext/textArea/textAreaEditContextInput.ts :39 interface ITextAreaInputHost
struct ITextAreaInputHost
{
    std::any context;
};

// 对位 controller/editContext/textArea/textAreaEditContextInput.ts :45 interface ICompositionStartEvent
struct ICompositionStartEvent
{
    QString data;
};

// 对位 controller/editContext/textArea/textAreaEditContextInput.ts :49 interface ICompleteTextAreaWrapper
struct ICompleteTextAreaWrapper
{
    std::any onKeyDown;
    std::any onKeyPress;
    std::any onKeyUp;
    std::any onCompositionStart;
    std::any onCompositionUpdate;
    std::any onCompositionEnd;
    std::any onBeforeInput;
    std::any onInput;
    std::any onCut;
    std::any onCopy;
    std::any onPaste;
    std::any onFocus;
    std::any onBlur;
    std::any onSyntheticTap;
    std::any ownerDocument;
};

// 对位 controller/editContext/textArea/textAreaEditContextInput.ts :74 interface IBrowser
struct IBrowser
{
    bool isAndroid;
    bool isFirefox;
    bool isChrome;
    bool isSafari;
};

// 对位 controller/editContext/textArea/textAreaEditContextInput.ts :81 class CompositionContext
class CompositionContext
{
public:
    double lastTypeTextLength;
    std::any text;
    std::any replacePrevCharCnt;
    std::any replaceNextCharCnt;
    std::any positionDelta;
};

// 对位 controller/editContext/textArea/textAreaEditContextInput.ts :110 class TextAreaInput
class TextAreaInput
{
public:
    std::any onFocus;
    std::any onBlur;
    std::any onKeyDown;
    std::any onKeyUp;
    std::any onCut;
    std::any onPaste;
    std::any onWillCopy;
    std::any onWillCut;
    std::any onWillPaste;
    std::any onType;
    std::any onCompositionStart;
    std::any onCompositionUpdate;
    std::any onCompositionEnd;
    std::any onSelectionChangeRequest;
    std::any asyncTriggerCut;
    std::any asyncFocusGainWriteScreenReaderContent;
    std::any textAreaState;
    std::any selectionChangeListener;
    bool hasFocus;
    std::any currentComposition;
    std::any host;
    std::any textArea;
    std::any OS;
    std::any browser;
    std::any text;
    std::any metadata;
    std::any onKeyPress;
    std::any onBeforeInput;
    std::any onInput;
    std::any onCopy;
    std::any onSyntheticTap;
    double ignoreSelectionChangeTime;
    std::any actual;
};

// 对位 controller/editContext/textArea/textAreaEditContextInput.ts :649 class TextAreaWrapper
class TextAreaWrapper
{
public:
    std::any onKeyDown;
    std::any onKeyPress;
    std::any onKeyUp;
    std::any onCompositionStart;
    std::any onCompositionUpdate;
    std::any onCompositionEnd;
    std::any onBeforeInput;
    std::any onInput;
    std::any onCut;
    std::any onCopy;
    std::any onPaste;
    std::any onFocus;
    std::any onBlur;
    std::any onSyntheticTap;
    double ignoreSelectionChangeTime;
    std::any actual;
};

} // namespace nextpilot::plotscope::editor::controller_editContext_textArea_textAreaEditContextInput
