// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/viewLines/viewLineOptions.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_viewLines_viewLineOptions {

class ViewLineOptions;

// 对位 viewParts/viewLines/viewLineOptions.ts :10 class ViewLineOptions
class ViewLineOptions
{
public:
    std::any themeType;
    QString renderWhitespace;
    QString experimentalWhitespaceRendering;
    bool renderControlCharacters;
    double spaceWidth;
    double middotWidth;
    double wsmiddotWidth;
    bool useMonospaceOptimizations;
    bool canUseHalfwidthRightwardsArrow;
    double lineHeight;
    double stopRenderingLineAfter;
    QString fontLigatures;
    double verticalScrollbarSize;
    bool useGpu;
    bool useTwoCellFullwidthCharacters;
};

} // namespace nextpilot::plotscope::editor::viewParts_viewLines_viewLineOptions
