// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/glyphMargin/glyphMargin.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_glyphMargin_glyphMargin {

// 对位 viewParts/glyphMargin/glyphMargin.ts :470 const enum GlyphRenderRequestType
enum class GlyphRenderRequestType
{
    Decoration = 0,
    Widget = 1,
};

class DecorationToRender;
class LineDecorationToRender;
class VisibleLineDecorationsToRender;
class DedupOverlay;
class GlyphMarginWidgets;
struct IWidgetData;
struct IRenderInfo;
class DecorationBasedGlyphRenderRequest;
class WidgetBasedGlyphRenderRequest;
class DecorationBasedGlyph;

// 对位 viewParts/glyphMargin/glyphMargin.ts :24 class DecorationToRender
class DecorationToRender
{
public:
    std::any decorationToRenderBrand;
    double zIndex;
    std::any startLineNumber;
    std::any endLineNumber;
    std::any className;
    std::any tooltip;
};

// 对位 viewParts/glyphMargin/glyphMargin.ts :43 class LineDecorationToRender
class LineDecorationToRender
{
public:
    std::any className;
    std::any zIndex;
    std::any tooltip;
};

// 对位 viewParts/glyphMargin/glyphMargin.ts :54 class VisibleLineDecorationsToRender
class VisibleLineDecorationsToRender
{
public:
    std::vector<std::any> decorations;
};

// 对位 viewParts/glyphMargin/glyphMargin.ts :67 class DedupOverlay
class DedupOverlay
{
public:
    std::any domNode;
    double lineHeight;
    bool glyphMargin;
    double glyphMarginLeft;
    double glyphMarginWidth;
    double glyphMarginDecorationLaneCount;
    std::vector<std::any> managedDomNodes;
    std::vector<std::any> decorationGlyphsToRender;
    std::any widgets;
    std::any widget;
    std::any preference;
    std::any renderInfo;
    std::any lineNumber;
    std::any laneIndex;
    std::any zIndex;
    std::any className;
    QString combinedClassName;
};

// 对位 viewParts/glyphMargin/glyphMargin.ts :121 class GlyphMarginWidgets
class GlyphMarginWidgets
{
public:
    std::any domNode;
    double lineHeight;
    bool glyphMargin;
    double glyphMarginLeft;
    double glyphMarginWidth;
    double glyphMarginDecorationLaneCount;
    std::vector<std::any> managedDomNodes;
    std::vector<std::any> decorationGlyphsToRender;
    std::any widgets;
    std::any widget;
    std::any preference;
    std::any renderInfo;
    std::any lineNumber;
    std::any laneIndex;
    std::any zIndex;
    std::any className;
    QString combinedClassName;
};

// 对位 viewParts/glyphMargin/glyphMargin.ts :454 interface IWidgetData
struct IWidgetData
{
    std::any widget;
    std::any preference;
    std::any domNode;
    std::any renderInfo;
};

// 对位 viewParts/glyphMargin/glyphMargin.ts :465 interface IRenderInfo
struct IRenderInfo
{
    double lineNumber;
    double laneIndex;
};

// 对位 viewParts/glyphMargin/glyphMargin.ts :478 class DecorationBasedGlyphRenderRequest
class DecorationBasedGlyphRenderRequest
{
public:
    std::any lineNumber;
    std::any laneIndex;
    std::any zIndex;
    std::any className;
};

// 对位 viewParts/glyphMargin/glyphMargin.ts :496 class WidgetBasedGlyphRenderRequest
class WidgetBasedGlyphRenderRequest
{
public:
    std::any lineNumber;
    std::any laneIndex;
    std::any zIndex;
    std::any widget;
};

// 对位 viewParts/glyphMargin/glyphMargin.ts :509 class DecorationBasedGlyph
class DecorationBasedGlyph
{
public:
    std::any lineNumber;
    std::any laneIndex;
    QString combinedClassName;
};

} // namespace nextpilot::plotscope::editor::viewParts_glyphMargin_glyphMargin
