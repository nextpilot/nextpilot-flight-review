// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/components/diffEditorViewZones/renderLines.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_components_diffEditorViewZones_renderLines {

class LineSource;
class RenderOptions;
class RenderLinesResult;
class RenderLineOutputWithOffset;

// 对位 widget/diffEditor/components/diffEditorViewZones/renderLines.ts :23 function renderLines
inline std::any renderLines() { return {}; }

// 对位 widget/diffEditor/components/diffEditorViewZones/renderLines.ts :94 class LineSource
class LineSource
{
public:
    std::any lineTokens;
    std::function<void()> lineBreakData;
    std::any mightContainNonBasicASCII;
    std::any mightContainRTL;
};

// 对位 widget/diffEditor/components/diffEditorViewZones/renderLines.ts :103 class RenderOptions
class RenderOptions
{
public:
    std::any tabSize;
    std::any fontInfo;
    std::any disableMonospaceOptimizations;
    std::any typicalHalfwidthCharacterWidth;
    std::any scrollBeyondLastColumn;
    std::any lineHeight;
    std::any lineDecorationsWidth;
    std::any stopRenderingLineAfter;
    std::any renderWhitespace;
    std::any renderControlCharacters;
    std::any fontLigatures;
    std::any verticalScrollbarSize;
    std::any useTwoCellFullwidthCharacters;
};

// 对位 widget/diffEditor/components/diffEditorViewZones/renderLines.ts :185 class RenderLinesResult
class RenderLinesResult
{
public:
    std::any heightInLines;
    std::any minWidthInPx;
    std::any viewLineCounts;
    std::any renderOutputs;
    std::any source;
    std::any viewLineIdx;
    std::any lineTokens;
    std::any decorations;
    std::any hasCharChanges;
    std::any mightContainNonBasicASCII;
    std::any mightContainRTL;
    std::any options;
    std::any sb;
    std::any noExtra;
};

// 对位 widget/diffEditor/components/diffEditorViewZones/renderLines.ts :258 class RenderLineOutputWithOffset
class RenderLineOutputWithOffset
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_components_diffEditorViewZones_renderLines
