// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/editContext/native/screenReaderContentRich.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_native_screenReaderContentRich {

class RichScreenReaderContent;
class RichRenderedScreenReaderLine;
class LineInterval;
class RichScreenReaderState;
class RichPagedScreenReaderStrategy;

// 对位 controller/editContext/native/screenReaderContentRich.ts :29 class RichScreenReaderContent
class RichScreenReaderContent
{
public:
    std::any accessibilityPageSize;
    std::any ignoreSelectionChangeTime;
    std::any state;
    std::any strategy;
    std::any renderedLines;
    std::any renderedSelection;
    std::any domNode;
    std::any context;
    std::any viewController;
    std::any characterMapping;
    std::any startLine;
    double endLine;
    QString value;
    std::function<void()> getLineContent;
    std::function<void()> getLineCount;
    std::function<void()> getLineMaxColumn;
    std::function<void()> getValueInRange;
    std::function<void()> getValueLengthInRange;
    std::function<void()> modifyPosition;
};

// 对位 controller/editContext/native/screenReaderContentRich.ts :328 class RichRenderedScreenReaderLine
class RichRenderedScreenReaderLine
{
public:
    std::any domNode;
    std::any characterMapping;
};

// 对位 controller/editContext/native/screenReaderContentRich.ts :335 class LineInterval
class LineInterval
{
public:
    std::any startLine;
    double endLine;
};

// 对位 controller/editContext/native/screenReaderContentRich.ts :342 class RichScreenReaderState
class RichScreenReaderState
{
public:
    QString value;
    std::function<void()> getLineContent;
    std::function<void()> getLineCount;
    std::function<void()> getLineMaxColumn;
    std::function<void()> getValueInRange;
    std::function<void()> getValueLengthInRange;
    std::function<void()> modifyPosition;
};

// 对位 controller/editContext/native/screenReaderContentRich.ts :373 class RichPagedScreenReaderStrategy
class RichPagedScreenReaderStrategy
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::controller_editContext_native_screenReaderContentRich
