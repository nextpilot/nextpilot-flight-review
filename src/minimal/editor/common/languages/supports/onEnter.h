// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/supports/onEnter.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::supports_onEnter {

struct IOnEnterSupportOptions;
struct IProcessedBracketPair;
class OnEnterSupport;

// 对位 supports/onEnter.ts :11 interface IOnEnterSupportOptions
struct IOnEnterSupportOptions
{
    std::optional<std::vector<std::any>> brackets;
    std::optional<std::vector<std::any>> onEnterRules;
};

// 对位 supports/onEnter.ts :16 interface IProcessedBracketPair
struct IProcessedBracketPair
{
    QString open;
    QString close;
    std::any openRegExp;
    std::any closeRegExp;
};

// 对位 supports/onEnter.ts :23 class OnEnterSupport
class OnEnterSupport
{
public:
    std::vector<std::any> brackets;
    std::vector<std::any> regExpRules;
    std::any open;
    std::any openRegExp;
    std::any close;
    std::any closeRegExp;
    std::any reg;
    std::any text;
};

} // namespace nextpilot::plotscope::editor::supports_onEnter
