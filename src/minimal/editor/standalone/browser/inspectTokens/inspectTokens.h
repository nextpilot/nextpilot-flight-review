// 本文件对位 VSCode 1.148.0 src/vs/editor/common/browser/inspectTokens/inspectTokens.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::browser_inspectTokens_inspectTokens {

class InspectTokensController;
class InspectTokens;
struct ICompleteLineTokenization;
struct IDecodedMetadata;
class InspectTokensWidget;

// 对位 browser/inspectTokens/inspectTokens.ts :25 class InspectTokensController
class InspectTokensController
{
public:
    std::any editor;
    std::any languageService;
    std::any widget;
};

// 对位 browser/inspectTokens/inspectTokens.ts :76 class InspectTokens
class InspectTokens
{
public:
    std::any id;
    std::any label;
    std::any alias;
    std::any precondition;
};

// 对位 browser/inspectTokens/inspectTokens.ts :93 interface ICompleteLineTokenization
struct ICompleteLineTokenization
{
    std::any startState;
    std::vector<std::any> tokens1;
    std::any tokens2;
    std::any endState;
};

// 对位 browser/inspectTokens/inspectTokens.ts :100 interface IDecodedMetadata
struct IDecodedMetadata
{
    QString languageId;
    std::any tokenType;
    std::any fontStyle;
    std::any foreground;
    std::any background;
};

// 对位 browser/inspectTokens/inspectTokens.ts :141 class InspectTokensWidget
class InspectTokensWidget
{
public:
    std::any editor;
    std::any languageService;
    std::any tokenizationSupport;
    std::any model;
    std::any domNode;
    std::any languageId;
    std::any tokenType;
    std::any fontStyle;
    std::any foreground;
    std::any background;
    std::any default_;
    std::any startState;
    std::any tokens1;
    std::any tokens2;
    std::any endState;
    std::any position;
    std::any preference;
};

} // namespace nextpilot::plotscope::editor::browser_inspectTokens_inspectTokens
