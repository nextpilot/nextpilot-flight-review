// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/currentLineHighlight/currentLineHighlight.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_currentLineHighlight_currentLineHighlight {

class AbstractLineHighlightOverlay;
class CurrentLineHighlightOverlay;
class CurrentLineMarginHighlightOverlay;

// 对位 viewParts/currentLineHighlight/currentLineHighlight.ts :19 class AbstractLineHighlightOverlay
class AbstractLineHighlightOverlay
{
public:
    std::any context;
    QString renderLineHighlight;
    bool wordWrap;
    double contentLeft;
    double contentWidth;
    bool selectionIsEmpty;
    bool renderLineHighlightOnlyWhenFocus;
    bool focused;
    std::vector<double> cursorLineNumbers;
    std::vector<std::any> selections;
    std::any renderData;
};

// 对位 viewParts/currentLineHighlight/currentLineHighlight.ts :207 class CurrentLineHighlightOverlay
class CurrentLineHighlightOverlay
{
public:
    // 行为由对位基准承载
};

// 对位 viewParts/currentLineHighlight/currentLineHighlight.ts :224 class CurrentLineMarginHighlightOverlay
class CurrentLineMarginHighlightOverlay
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::viewParts_currentLineHighlight_currentLineHighlight
