// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/model/ghostText.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_ghostText {

class GhostText;
struct IGhostTextLine;
class GhostTextPart;
class GhostTextReplacement;

// 对位 inlineCompletions/browser/model/ghostText.ts :16 class GhostText
class GhostText
{
public:
    std::any lineNumber;
    std::any parts;
};

// 对位 inlineCompletions/browser/model/ghostText.ts :68 interface IGhostTextLine
struct IGhostTextLine
{
    QString line;
    std::vector<std::any> lineDecorations;
};

// 对位 inlineCompletions/browser/model/ghostText.ts :74 class GhostTextPart
class GhostTextPart
{
public:
    std::vector<std::any> lines;
    std::any column;
    std::any text;
    std::any preview;
    std::any inlineDecorations;
    std::any lineDecorations;
};

// 对位 inlineCompletions/browser/model/ghostText.ts :103 class GhostTextReplacement
class GhostTextReplacement
{
public:
    std::vector<std::any> parts;
    std::vector<QString> newLines;
    std::any lineNumber;
    std::any columnRange;
    std::any text;
    std::any additionalReservedLineCount;
};

// 对位 inlineCompletions/browser/model/ghostText.ts :159 type GhostTextOrReplacement
using GhostTextOrReplacement = std::any;

// 对位 inlineCompletions/browser/model/ghostText.ts :161 function ghostTextsOrReplacementsEqual
inline std::any ghostTextsOrReplacementsEqual() { return {}; }

// 对位 inlineCompletions/browser/model/ghostText.ts :165 function ghostTextOrReplacementEquals
inline std::any ghostTextOrReplacementEquals() { return {}; }

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_ghostText
