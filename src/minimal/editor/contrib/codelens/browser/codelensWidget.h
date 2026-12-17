// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/codelens/browser/codelensWidget.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::codelens_browser_codelensWidget {

class CodeLensViewZone;
class CodeLensContentWidget;
struct IDecorationIdCallback;
class CodeLensHelper;
class CodeLensWidget;

// 对位 codelens/browser/codelensWidget.ts :17 class CodeLensViewZone
class CodeLensViewZone
{
public:
    bool suppressMouseDown;
    std::any domNode;
    double afterLineNumber;
    double heightInPx;
    std::optional<double> lastHeight;
    std::function<void()> onHeight;
};

// 对位 codelens/browser/codelensWidget.ts :57 class CodeLensContentWidget
class CodeLensContentWidget
{
public:
    std::any allowEditorOverflow;
    std::any suppressMouseDown;
    QString id;
    std::any domNode;
    std::any editor;
    std::optional<std::any> widgetPosition;
    std::any isEmpty;
    std::any line;
    std::any position;
    std::any preference;
    std::vector<QString> removeDecorations;
    std::vector<std::any> addDecorations;
    std::vector<std::any> addDecorationsCallbacks;
    std::any collapseOnReplaceEdit;
    std::any description;
    std::any viewZone;
    QString viewZoneId;
    std::optional<std::any> contentWidget;
    std::vector<QString> decorationIds;
    std::vector<std::any> data;
    std::any isDisposed;
    std::any helper;
    std::any viewZoneChangeAccessor;
    std::any heightInPx;
    std::function<void()> updateCallback;
    std::any range;
    std::any options;
};

// 对位 codelens/browser/codelensWidget.ts :153 interface IDecorationIdCallback
struct IDecorationIdCallback
{
    // 类型别名式/标记接口
};

// 对位 codelens/browser/codelensWidget.ts :157 class CodeLensHelper
class CodeLensHelper
{
public:
    std::vector<QString> removeDecorations;
    std::vector<std::any> addDecorations;
    std::vector<std::any> addDecorationsCallbacks;
};

// 对位 codelens/browser/codelensWidget.ts :191 class CodeLensWidget
class CodeLensWidget
{
public:
    std::any editor;
    std::any viewZone;
    QString viewZoneId;
    std::optional<std::any> contentWidget;
    std::vector<QString> decorationIds;
    std::vector<std::any> data;
    std::any isDisposed;
    std::any helper;
    std::any viewZoneChangeAccessor;
    std::any heightInPx;
    std::function<void()> updateCallback;
    std::any range;
    std::any options;
};

} // namespace nextpilot::plotscope::editor::codelens_browser_codelensWidget
