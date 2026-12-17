// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/tokens/treeSitter/tokenStore.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_treeSitter_tokenStore {

// 对位 tokens/treeSitter/tokenStore.ts :88 enum TokenQuality
enum class TokenQuality
{
    None = 0,
    ViewportGuess = 1,
    EditGuess = 2,
    Accurate = 3,
};

class ListNode;
struct LeafNode;
struct TokenUpdate;
class TokenStore;

// 对位 tokens/treeSitter/tokenStore.ts :10 class ListNode
class ListNode
{
public:
    std::optional<std::any> parent;
    std::vector<std::any> children;
    std::any length;
};

// 对位 tokens/treeSitter/tokenStore.ts :98 interface LeafNode
struct LeafNode
{
    double length;
    double token;
    std::any tokenQuality;
    std::any height;
};

// 对位 tokens/treeSitter/tokenStore.ts :105 interface TokenUpdate
struct TokenUpdate
{
    double startOffsetInclusive;
    double length;
    double token;
};

// 对位 tokens/treeSitter/tokenStore.ts :203 class TokenStore
class TokenStore
{
public:
    std::any root;
    std::any length;
    std::any token;
    std::any height;
    std::any tokenQuality;
};

} // namespace nextpilot::plotscope::editor::tokens_treeSitter_tokenStore
