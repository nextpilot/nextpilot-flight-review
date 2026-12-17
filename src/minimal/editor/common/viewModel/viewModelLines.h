// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewModel/viewModelLines.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewModel_viewModelLines {

// 对位 viewModel/viewModelLines.ts :1132 const enum IndentGuideRepeatOption
enum class IndentGuideRepeatOption
{
    BlockNone = 0,
    BlockSubsequent = 1,
    BlockAll = 2,
};

struct IViewModelLines;
class ViewModelLinesFromProjectedModel;
class ViewLineInfo;
class ViewLineInfoGroupedByModelRange;
class CoordinatesConverter;
class ViewModelLinesFromModelAsIs;

// 对位 viewModel/viewModelLines.ts :22 interface IViewModelLines
struct IViewModelLines
{
};

// 对位 viewModel/viewModelLines.ts :61 class ViewModelLinesFromProjectedModel
class ViewModelLinesFromProjectedModel
{
public:
    double editorId;
    std::any model;
    double validModelVersionId;
    std::any domLineBreaksComputerFactory;
    std::any monospaceLineBreaksComputerFactory;
    std::any fontInfo;
    double tabSize;
    double wrappingColumn;
    std::any wrappingIndent;
    QString wordBreak;
    QString wrappingStrategy;
    bool wrapOnEscapedLineFeeds;
    bool useTwoCellFullwidthCharacters;
    std::any range;
    std::any options;
    std::function<void()> getLineContent;
    std::function<void()> getLineInjectedText;
    std::any startLineNumber;
    std::any endLineNumber;
    std::any indent;
    std::any modelLineNumber;
    std::any modelLineWrappedLineIdx;
    std::any lines;
    std::function<void()> addRequest;
    std::function<void()> finalize;
};

// 对位 viewModel/viewModelLines.ts :1065 class ViewLineInfo
class ViewLineInfo
{
public:
    std::any modelLineNumber;
    std::any modelLineWrappedLineIdx;
};

// 对位 viewModel/viewModelLines.ts :1079 class ViewLineInfoGroupedByModelRange
class ViewLineInfoGroupedByModelRange
{
public:
    // 行为由对位基准承载
};

// 对位 viewModel/viewModelLines.ts :1084 class CoordinatesConverter
class CoordinatesConverter
{
public:
    std::any lines;
    std::any model;
    std::function<void()> addRequest;
    std::function<void()> finalize;
    std::any startLineNumber;
    std::any endLineNumber;
    std::any indent;
};

// 对位 viewModel/viewModelLines.ts :1138 class ViewModelLinesFromModelAsIs
class ViewModelLinesFromModelAsIs
{
public:
    std::any model;
    std::function<void()> addRequest;
    std::function<void()> finalize;
    std::any startLineNumber;
    std::any endLineNumber;
    std::any indent;
};

} // namespace nextpilot::plotscope::editor::viewModel_viewModelLines
