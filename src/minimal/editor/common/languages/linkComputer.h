// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/linkComputer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::linkComputer {

// 对位 linkComputer.ts :15 const enum State
enum class State
{
    Invalid = 0,
    Start = 1,
    H = 2,
    HT = 3,
    HTT = 4,
    HTTP = 5,
    F = 6,
    FI = 7,
    FIL = 8,
    BeforeColon = 9,
    AfterColon = 10,
    AlmostThere = 11,
    End = 12,
    Accept = 13,
    LastKnownState = 14,
    None = 0,
    ForceTermination = 1,
    CannotEndIn = 2,
};

// 对位 linkComputer.ts :146 const enum CharacterClass
enum class CharacterClass
{
    None = 0,
    ForceTermination = 1,
    CannotEndIn = 2,
};

struct ILinkComputerTarget;
class Uint8Matrix;
class StateMachine;
class LinkComputer;

// 对位 linkComputer.ts :10 interface ILinkComputerTarget
struct ILinkComputerTarget
{
};

// 对位 linkComputer.ts :33 type Edge
using Edge = std::any;

// 对位 linkComputer.ts :35 class Uint8Matrix
class Uint8Matrix
{
public:
    std::any data;
    double rows;
    double cols;
};

// 对位 linkComputer.ts :61 class StateMachine
class StateMachine
{
public:
    std::any states;
    double maxCharCode;
};

// 对位 linkComputer.ts :171 class LinkComputer
class LinkComputer
{
public:
    std::any range;
    std::any startLineNumber;
    std::any startColumn;
    std::any endLineNumber;
    std::any endColumn;
    std::any url;
};

// 对位 linkComputer.ts :345 function computeLinks
inline std::any computeLinks() { return {}; }

} // namespace nextpilot::plotscope::editor::linkComputer
