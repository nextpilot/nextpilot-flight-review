// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/guidesTextModelPart.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::guidesTextModelPart {

class GuidesTextModelPart;
class BracketPairGuidesClassNames;

// 对位 guidesTextModelPart.ts :18 class GuidesTextModelPart
class GuidesTextModelPart
{
public:
    std::any textModel;
    std::any languageConfigurationService;
    QString languageId;
    std::any lineNumber;
    std::any minLineNumber;
    double maxLineNumber;
    std::any startLineNumber;
    std::any endLineNumber;
    std::any activePosition;
    std::any options;
    std::any offSide;
    std::any aboveContentLineIndent;
    double belowContentLineIndent;
};

// 对位 guidesTextModelPart.ts :590 class BracketPairGuidesClassNames
class BracketPairGuidesClassNames
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::guidesTextModelPart
