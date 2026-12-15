// 对位基准 1.148.0 src/vs/base/common/arraysFind.ts（本次承载 E0 组③所需子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include <vector>

namespace nextpilot::plotscope::foundation {

// 对位基准 arraysFind.ts:69 findLastIdxMonotonous(array, predicate, startIdx = 0, endIdxEx = array.length)：
// 二分查找最后一个谓词为真的项下标。谓词必须单调（[true,...,true,false,...,false]）。
// 全部为假返回 -1。
template <typename T, typename F>
inline int findLastIdxMonotonous(const std::vector<T> &array, F predicate, int startIdx = 0, int endIdxEx = -1)
{
    if (endIdxEx < 0)
    {
        endIdxEx = static_cast<int>(array.size());
    }
    int i = startIdx;
    int j = endIdxEx;
    while (i < j)
    {
        const int k = (i + j) / 2;
        if (predicate(array[static_cast<size_t>(k)]))
        {
            i = k + 1;
        }
        else
        {
            j = k;
        }
    }
    return i - 1;
}

} // namespace nextpilot::plotscope::foundation
