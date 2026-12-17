// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/semanticTokens/browser/viewportSemanticTokens.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::semanticTokens_browser_viewportSemanticTokens {

class ViewportSemanticTokensContribution;

// 对位 semanticTokens/browser/viewportSemanticTokens.ts :25 class ViewportSemanticTokensContribution
class ViewportSemanticTokensContribution
{
public:
    std::any editor;
    std::any provider;
    std::any debounceInformation;
    std::any tokenizeViewport;
    std::vector<std::any> outstandingRequests;
    std::vector<std::any> rangeProvidersChangeListeners;
};

} // namespace nextpilot::plotscope::editor::semanticTokens_browser_viewportSemanticTokens
