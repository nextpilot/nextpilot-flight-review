// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/editorWorker.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::editorWorker {

struct IStringEditFromDiff;
struct IStringDiffOptions;
struct IEditorWorkerService;
struct IDiffComputationResult;
struct IUnicodeHighlightsResult;

// 对位 editorWorker.ts :18 const IEditorWorkerService
inline const std::any IEditorWorkerService{};

// 对位 editorWorker.ts :20 type DiffAlgorithmName
using DiffAlgorithmName = QString;

// 对位 editorWorker.ts :22 interface IStringEditFromDiff
struct IStringEditFromDiff
{
    std::any edit;
    bool isCoarse;
};

// 对位 editorWorker.ts :28 interface IStringDiffOptions
struct IStringDiffOptions
{
    double maxComputationTimeMs;
    std::optional<bool> computeRawChanges;
};

// 对位 editorWorker.ts :68 interface IDiffComputationResult
struct IDiffComputationResult
{
    bool quitEarly;
    std::vector<std::any> changes;
    bool identical;
    std::vector<std::any> moves;
    std::optional<std::any> validity;
    std::optional<std::any> fallback;
};

// 对位 editorWorker.ts :79 type ILineChange
using ILineChange = std::any;

// 对位 editorWorker.ts :87 type ICharChange
using ICharChange = std::any;

// 对位 editorWorker.ts :99 type ITextMove
using ITextMove = std::any;

// 对位 editorWorker.ts :107 interface IUnicodeHighlightsResult
struct IUnicodeHighlightsResult
{
    std::vector<std::any> ranges;
    bool hasMore;
    double nonBasicAsciiCharacterCount;
    double invisibleCharacterCount;
    double ambiguousCharacterCount;
};

} // namespace nextpilot::plotscope::editor::editorWorker
