// 本文件对位 VSCode 1.148.0 src/vs/editor/common/diff/documentDiffProvider.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::documentDiffProvider {

struct IDocumentDiffProvider;
struct IDocumentDiffProviderOptions;
struct IDocumentDiff;

// 对位 documentDiffProvider.ts :17 interface IDocumentDiffProvider
struct IDocumentDiffProvider
{
    std::any onDidChange;
};

// 对位 documentDiffProvider.ts :34 interface IDocumentDiffProviderOptions
struct IDocumentDiffProviderOptions
{
    bool ignoreTrimWhitespace;
    double maxComputationTimeMs;
    bool computeMoves;
    std::optional<bool> extendToSubwords;
};

// 对位 documentDiffProvider.ts :57 interface IDocumentDiff
struct IDocumentDiff
{
    bool identical;
    bool quitEarly;
    std::vector<std::any> changes;
    std::vector<std::any> moves;
    std::optional<std::any> validity;
    std::optional<std::any> fallback;
};

// 对位 documentDiffProvider.ts :95 type DiffFallbackReason
using DiffFallbackReason = QString;

// 对位 documentDiffProvider.ts :98 const nullDocumentDiff
inline const struct
{ // const 对象 nullDocumentDiff
    std::any identical;
    std::any quitEarly;
    std::any changes;
    std::any moves;
} nullDocumentDiff{};

} // namespace nextpilot::plotscope::editor::documentDiffProvider
