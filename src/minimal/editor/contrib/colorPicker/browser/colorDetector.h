// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/colorPicker/browser/colorDetector.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::colorPicker_browser_colorDetector {

class ColorDetector;
class DecoratorLimitReporter;

// 对位 colorPicker/browser/colorDetector.ts :26 const ColorDecorationInjectedTextMarker
inline const std::any ColorDecorationInjectedTextMarker{};

// 对位 colorPicker/browser/colorDetector.ts :29 class ColorDetector
class ColorDetector
{
public:
    std::any computePromise;
    std::any timeoutTimer;
    std::any debounceInformation;
    std::vector<std::any> decorationsIds;
    std::any colorDecoratorIds;
    bool isColorDecoratorsEnabled;
    QString defaultColorDecoratorsEnablement;
    std::any ruleFactory;
    std::any editor;
    std::any range;
    std::any startLineNumber;
    std::any startColumn;
    std::any endLineNumber;
    std::any endColumn;
    std::any options;
    std::any backgroundColor;
    std::any description;
    std::any before;
    std::any content;
    std::any inlineClassName;
    std::any inlineClassNameAffectsLetterSpacing;
    std::any attachedData;
    std::any onDidChange;
    std::any computed;
    std::any limited;
};

// 对位 colorPicker/browser/colorDetector.ts :303 class DecoratorLimitReporter
class DecoratorLimitReporter
{
public:
    std::any onDidChange;
    std::any computed;
    std::any limited;
};

} // namespace nextpilot::plotscope::editor::colorPicker_browser_colorDetector
