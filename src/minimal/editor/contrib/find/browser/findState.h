// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/find/browser/findState.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::find_browser_findState {

// 对位 find/browser/findState.ts :32 const enum FindOptionOverride
enum class FindOptionOverride
{
    NotSet = 0,
    True = 1,
    False = 2,
};

struct FindReplaceStateChangedEvent;
struct INewFindReplaceState;
template <typename T> class FindReplaceState;

// 对位 find/browser/findState.ts :11 interface FindReplaceStateChangedEvent
struct FindReplaceStateChangedEvent
{
    bool moveCursor;
    bool updateHistory;
    bool searchString;
    bool replaceString;
    bool isRevealed;
    bool isReplaceRevealed;
    bool isRegex;
    bool wholeWord;
    bool matchCase;
    bool preserveCase;
    bool searchScope;
    bool matchesPosition;
    bool matchesCount;
    bool currentMatch;
    bool loop;
    bool isSearching;
    bool filters;
};

// 对位 find/browser/findState.ts :38 interface INewFindReplaceState
struct INewFindReplaceState
{
    // 类型别名式/标记接口
};

// 对位 find/browser/findState.ts :67 class FindReplaceState
template <typename T> class FindReplaceState
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::find_browser_findState
