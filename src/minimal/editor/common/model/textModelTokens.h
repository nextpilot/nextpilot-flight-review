// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/textModelTokens.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::textModelTokens {

// 对位 textModelTokens.ts :23 const enum Constants
enum class Constants
{
    CHEAP_TOKENIZATION_LENGTH_LIMIT = 2048,
};

template <typename TState> class TokenizerWithStateStore;
template <typename TState> class TokenizerWithStateStoreAndTextModel;
template <typename TState> class TrackingTokenizationStateStore;
template <typename TState> class TokenizationStateStore;
struct RangePriorityQueue;
class RangePriorityQueueImpl;
class DefaultBackgroundTokenizer;

// 对位 textModelTokens.ts :27 class TokenizerWithStateStore
template <typename TState> class TokenizerWithStateStore
{
public:
    std::any store;
    std::any lineCount;
    std::any tokenizationSupport;
};

// 对位 textModelTokens.ts :49 class TokenizerWithStateStoreAndTextModel
template <typename TState> class TokenizerWithStateStoreAndTextModel
{
public:
    std::any lineCount;
    std::any tokenizationSupport;
    std::any textModel;
    std::any languageIdCodec;
    std::vector<std::any> ranges;
    std::any tokenizerWithStateStore;
    std::any backgroundTokenStore;
};

// 对位 textModelTokens.ts :187 function findLikelyRelevantLines
inline std::any findLikelyRelevantLines() { return {}; }

// 对位 textModelTokens.ts :216 class TrackingTokenizationStateStore
template <typename TState> class TrackingTokenizationStateStore
{
public:
    std::vector<std::any> ranges;
    std::any tokenizerWithStateStore;
    std::any backgroundTokenStore;
};

// 对位 textModelTokens.ts :290 class TokenizationStateStore
template <typename TState> class TokenizationStateStore
{
public:
    std::vector<std::any> ranges;
    std::any tokenizerWithStateStore;
    std::any backgroundTokenStore;
};

// 对位 textModelTokens.ts :327 interface RangePriorityQueue
struct RangePriorityQueue
{
};

// 对位 textModelTokens.ts :336 class RangePriorityQueueImpl
class RangePriorityQueueImpl
{
public:
    std::vector<std::any> ranges;
};

// 对位 textModelTokens.ts :445 class DefaultBackgroundTokenizer
class DefaultBackgroundTokenizer
{
public:
    std::any tokenizerWithStateStore;
    std::any backgroundTokenStore;
};

} // namespace nextpilot::plotscope::editor::textModelTokens
