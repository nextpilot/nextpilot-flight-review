// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/wordWrapIndicator/wordWrapIndicator.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_wordWrapIndicator_wordWrapIndicator {

class WordWrapIndicatorOverlay;
class WordWrapIndicatorOptions;

// 对位 viewParts/wordWrapIndicator/wordWrapIndicator.ts :23 class WordWrapIndicatorOverlay
class WordWrapIndicatorOverlay
{
public:
    std::any context;
    std::any options;
    std::any renderResult;
    bool wordWrapIndicator;
    bool isWrapping;
    double indicatorLeft;
};

// 对位 viewParts/wordWrapIndicator/wordWrapIndicator.ts :127 class WordWrapIndicatorOptions
class WordWrapIndicatorOptions
{
public:
    bool wordWrapIndicator;
    bool isWrapping;
    double indicatorLeft;
};

} // namespace nextpilot::plotscope::editor::viewParts_wordWrapIndicator_wordWrapIndicator
