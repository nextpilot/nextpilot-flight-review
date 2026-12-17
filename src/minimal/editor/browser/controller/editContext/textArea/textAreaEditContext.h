// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/editContext/textArea/textAreaEditContext.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_textArea_textAreaEditContext {

struct IVisibleRangeProvider;
class VisibleTextAreaData;
class TextAreaEditContext;
struct IRenderData;

// 对位 controller/editContext/textArea/textAreaEditContext.ts :45 interface IVisibleRangeProvider
struct IVisibleRangeProvider
{
};

// 对位 controller/editContext/textArea/textAreaEditContext.ts :50 class VisibleTextAreaData
class VisibleTextAreaData
{
public:
    std::any visibleTextAreaBrand;
    std::any startPosition;
    std::any endPosition;
    std::any visibleTextareaStart;
    std::any visibleTextareaEnd;
    std::any previousPresentation;
    std::any context;
    std::any modelLineNumber;
    std::any distanceToModelLineStart;
    std::any widthOfHiddenLineTextBefore;
    std::any distanceToModelLineEnd;
    std::any foreground;
    std::any italic;
    std::any bold;
    std::any underline;
    std::any strikethrough;
    std::any viewController;
    std::any visibleRangeProvider;
    double scrollLeft;
    double scrollTop;
    double contentLeft;
    double contentWidth;
    double contentHeight;
    std::any fontInfo;
    bool emptySelectionClipboard;
    std::any visibleTextArea;
    std::vector<std::any> selections;
    std::vector<std::any> modelSelections;
    std::any lastRenderPosition;
    std::any textArea;
    std::any textAreaCover;
    std::any textAreaInput;
    std::any ownerID;
    std::any overflowGuardContainer;
    std::function<void()> getScreenReaderContent;
    std::function<void()> deduceModelPosition;
    std::any isAndroid;
    std::any isChrome;
    std::any isFirefox;
    std::any isSafari;
    std::any primaryCursorPosition;
    std::any primaryCursorVisibleRange;
    std::any top;
    std::any left;
    std::any width;
    std::any height;
    std::any useCover;
    std::any color;
    std::optional<std::any> fontSize;
};

// 对位 controller/editContext/textArea/textAreaEditContext.ts :114 class TextAreaEditContext
class TextAreaEditContext
{
public:
    std::any viewController;
    std::any visibleRangeProvider;
    double scrollLeft;
    double scrollTop;
    double contentLeft;
    double contentWidth;
    double contentHeight;
    std::any fontInfo;
    bool emptySelectionClipboard;
    std::any visibleTextArea;
    std::vector<std::any> selections;
    std::vector<std::any> modelSelections;
    std::any lastRenderPosition;
    std::any textArea;
    std::any textAreaCover;
    std::any textAreaInput;
    std::any ownerID;
    std::any context;
    std::any overflowGuardContainer;
    std::function<void()> getScreenReaderContent;
    std::function<void()> deduceModelPosition;
    std::any isAndroid;
    std::any isChrome;
    std::any isFirefox;
    std::any isSafari;
    std::any primaryCursorPosition;
    std::any primaryCursorVisibleRange;
    std::any top;
    std::any left;
    std::any width;
    std::any height;
    std::any useCover;
    std::any color;
    std::any italic;
    std::any bold;
    std::any underline;
    std::any strikethrough;
    std::optional<std::any> fontSize;
};

// 对位 controller/editContext/textArea/textAreaEditContext.ts :881 interface IRenderData
struct IRenderData
{
    std::any lastRenderPosition;
    double top;
    double left;
    double width;
    double height;
    bool useCover;
    std::optional<std::any> fontSize;
    std::optional<std::any> color;
    std::optional<bool> italic;
    std::optional<bool> bold;
    std::optional<bool> underline;
    std::optional<bool> strikethrough;
};

} // namespace nextpilot::plotscope::editor::controller_editContext_textArea_textAreaEditContext
