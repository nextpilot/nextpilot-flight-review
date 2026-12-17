// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/findSectionHeaders.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::findSectionHeaders {

struct ISectionHeaderFinderTarget;
struct FindSectionHeaderOptions;
struct SectionHeader;

// 对位 findSectionHeaders.ts :11 interface ISectionHeaderFinderTarget
struct ISectionHeaderFinderTarget
{
};

// 对位 findSectionHeaders.ts :16 interface FindSectionHeaderOptions
struct FindSectionHeaderOptions
{
    std::optional<std::any> foldingRules;
    bool findRegionSectionHeaders;
    bool findMarkSectionHeaders;
    QString markSectionHeaderRegex;
    std::optional<QString> blockCommentStartToken;
    std::optional<QString> blockCommentEndToken;
};

// 对位 findSectionHeaders.ts :30 interface SectionHeader
struct SectionHeader
{
    std::any range;
    QString text;
    bool hasSeparatorLine;
    bool shouldBeInComments;
};

// 对位 findSectionHeaders.ts :61 function findSectionHeaders
inline std::any findSectionHeaders() { return {}; }

// 对位 findSectionHeaders.ts :104 function collectMarkHeaders
inline std::any collectMarkHeaders() { return {}; }

} // namespace nextpilot::plotscope::editor::findSectionHeaders
