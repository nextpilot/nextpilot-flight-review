// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/codeAction/browser/codeActionKeybindingResolver.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::codeAction_browser_codeActionKeybindingResolver {

struct ResolveCodeActionKeybinding;
class CodeActionKeybindingResolver;

// 对位 codeAction/browser/codeActionKeybindingResolver.ts :14 interface ResolveCodeActionKeybinding
struct ResolveCodeActionKeybinding
{
    std::any kind;
    bool preferred;
    std::any resolvedKeybinding;
};

// 对位 codeAction/browser/codeActionKeybindingResolver.ts :20 class CodeActionKeybindingResolver
class CodeActionKeybindingResolver
{
public:
    std::any resolvedKeybinding;
    std::any kind;
    std::any apply;
    std::any action;
    std::vector<std::any> candidates;
};

} // namespace nextpilot::plotscope::editor::codeAction_browser_codeActionKeybindingResolver
