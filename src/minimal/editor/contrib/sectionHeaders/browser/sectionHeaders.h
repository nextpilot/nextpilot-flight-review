// 本文件对位 VSCode 1.148.0 src/vs/editor/common/sectionHeaders/browser/sectionHeaders.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::sectionHeaders_browser_sectionHeaders {

class SectionHeaderDetector;
struct SectionHeaderOccurrence;

// 对位 sectionHeaders/browser/sectionHeaders.ts :19 class SectionHeaderDetector
class SectionHeaderDetector
{
public:
    std::any options;
    std::any decorations;
    std::any computeSectionHeaders;
    std::any computePromise;
    std::any currentOccurrences;
    std::any editor;
    std::any markSectionHeaderRegex;
    std::any blockCommentStartToken;
    std::any blockCommentEndToken;
    std::any findMarkSectionHeaders;
    std::any findRegionSectionHeaders;
    std::any sectionHeader;
    QString decorationId;
    std::any range;
    std::any description;
    std::any stickiness;
    std::any collapseOnReplaceEdit;
    std::any minimap;
    std::any color;
    std::any position;
    std::any sectionHeaderStyle;
    std::any sectionHeaderText;
};

// 对位 sectionHeaders/browser/sectionHeaders.ts :198 interface SectionHeaderOccurrence
struct SectionHeaderOccurrence
{
    std::any sectionHeader;
    QString decorationId;
};

} // namespace nextpilot::plotscope::editor::sectionHeaders_browser_sectionHeaders
