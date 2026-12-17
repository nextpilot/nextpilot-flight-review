// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/bracketPairsTextModelPart/bracketPairsTree/smallImmutableSet.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_smallImmutableSet {

template <typename T> class SmallImmutableSet;
struct IDenseKeyProvider;
template <typename T> class DenseKeyProvider;

// 对位 bracketPairsTextModelPart/bracketPairsTree/smallImmutableSet.ts :12 class SmallImmutableSet
template <typename T> class SmallImmutableSet
{
public:
    std::any items;
    std::vector<double> additionalItems;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/smallImmutableSet.ts :134 interface IDenseKeyProvider
struct IDenseKeyProvider
{
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/smallImmutableSet.ts :138 const identityKeyProvider
inline const struct
{ // const 对象 identityKeyProvider
} identityKeyProvider{};

// 对位 bracketPairsTextModelPart/bracketPairsTree/smallImmutableSet.ts :147 class DenseKeyProvider
template <typename T> class DenseKeyProvider
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_smallImmutableSet
