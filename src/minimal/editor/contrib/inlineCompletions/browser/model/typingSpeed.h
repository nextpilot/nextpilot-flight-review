// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/model/typingSpeed.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_typingSpeed {

struct TypingSession;
struct TypingIntervalResult;
class TypingInterval;

// 对位 inlineCompletions/browser/model/typingSpeed.ts :11 interface TypingSession
struct TypingSession
{
    double startTime;
    double endTime;
    double characterCount;
    double averageInterval;
    std::vector<std::any> typingSessions;
    std::any currentSession;
    std::any cachedTypingIntervalResult;
};

// 对位 inlineCompletions/browser/model/typingSpeed.ts :17 interface TypingIntervalResult
struct TypingIntervalResult
{
    double averageInterval;
    double characterCount;
    std::vector<std::any> typingSessions;
    std::any currentSession;
    std::any cachedTypingIntervalResult;
    std::any startTime;
    std::any endTime;
};

// 对位 inlineCompletions/browser/model/typingSpeed.ts :26 class TypingInterval
class TypingInterval
{
public:
    std::vector<std::any> typingSessions;
    std::any currentSession;
    std::any cachedTypingIntervalResult;
    std::any startTime;
    std::any endTime;
    std::any characterCount;
    std::any averageInterval;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_typingSpeed
