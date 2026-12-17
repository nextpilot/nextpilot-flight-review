// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/wordHighlighter/browser/textualHighlightProvider.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::wordHighlighter_browser_textualHighlightProvider {

class TextualDocumentHighlightProvider;
class TextualMultiDocumentHighlightFeature;

// 对位 wordHighlighter/browser/textualHighlightProvider.ts :17 class TextualDocumentHighlightProvider
class TextualDocumentHighlightProvider
{
public:
    std::any selector;
    std::any lineNumber;
    std::any column;
    std::any range;
    std::any kind;
};

// 对位 wordHighlighter/browser/textualHighlightProvider.ts :81 class TextualMultiDocumentHighlightFeature
class TextualMultiDocumentHighlightFeature
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::wordHighlighter_browser_textualHighlightProvider
