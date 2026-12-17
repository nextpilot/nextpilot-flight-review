// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/whitespace/whitespace.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_whitespace_whitespace {

class WhitespaceOverlay;
class WhitespaceOptions;

// 对位 viewParts/whitespace/whitespace.ts :25 class WhitespaceOverlay
class WhitespaceOverlay
{
public:
    std::any context;
    std::any options;
    std::vector<std::any> selection;
    std::any renderResult;
    QString renderWhitespace;
    bool renderWithSVG;
    double spaceWidth;
    double middotWidth;
    double wsmiddotWidth;
    bool canUseHalfwidthRightwardsArrow;
    double lineHeight;
    double stopRenderingLineAfter;
};

// 对位 viewParts/whitespace/whitespace.ts :284 class WhitespaceOptions
class WhitespaceOptions
{
public:
    QString renderWhitespace;
    bool renderWithSVG;
    double spaceWidth;
    double middotWidth;
    double wsmiddotWidth;
    bool canUseHalfwidthRightwardsArrow;
    double lineHeight;
    double stopRenderingLineAfter;
};

} // namespace nextpilot::plotscope::editor::viewParts_whitespace_whitespace
