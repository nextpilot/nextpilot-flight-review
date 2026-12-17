// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/overviewRuler/decorationsOverviewRuler.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_overviewRuler_decorationsOverviewRuler {

// 对位 viewParts/overviewRuler/decorationsOverviewRuler.ts :213 const enum Constants
enum class Constants
{
    MIN_DECORATION_HEIGHT = 6,
};

// 对位 viewParts/overviewRuler/decorationsOverviewRuler.ts :217 const enum OverviewRulerLane
enum class OverviewRulerLane
{
    Left = 1,
    Center = 2,
    Right = 4,
    Full = 7,
};

// 对位 viewParts/overviewRuler/decorationsOverviewRuler.ts :229 const enum ShouldRenderValue
enum class ShouldRenderValue
{
    NotNeeded = 0,
    Maybe = 1,
    Needed = 2,
};

class Settings;
class DecorationsOverviewRuler;

// 对位 viewParts/overviewRuler/decorationsOverviewRuler.ts :22 class Settings
class Settings
{
public:
    double lineHeight;
    double pixelRatio;
    double overviewRulerLanes;
    bool renderBorder;
    std::any borderColor;
    bool hideCursor;
    std::any cursorColorSingle;
    std::any cursorColorPrimary;
    std::any cursorColorSecondary;
    QString themeType;
    std::any backgroundColor;
    double top;
    double right;
    double domWidth;
    double domHeight;
    double canvasWidth;
    double canvasHeight;
    std::vector<double> x;
    std::vector<double> w;
    std::any position;
    std::any color;
    std::any actualShouldRender;
    std::any tokensColorTrackerListener;
    std::any domNode;
    std::vector<std::any> cursorPositions;
    std::vector<std::any> renderedDecorations;
    std::vector<std::any> renderedCursorPositions;
};

// 对位 viewParts/overviewRuler/decorationsOverviewRuler.ts :235 class DecorationsOverviewRuler
class DecorationsOverviewRuler
{
public:
    std::any actualShouldRender;
    std::any tokensColorTrackerListener;
    std::any domNode;
    std::vector<std::any> cursorPositions;
    std::vector<std::any> renderedDecorations;
    std::vector<std::any> renderedCursorPositions;
};

} // namespace nextpilot::plotscope::editor::viewParts_overviewRuler_decorationsOverviewRuler
