// 对位基准 1.148.0 src/vs/base/common/sequence.ts（逐成员移植，带基准行号）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/event.h"

#include <algorithm>
#include <vector>

namespace nextpilot::plotscope::foundation {

// 对位 ISplice<T>（sequence.ts:8）：一次 splice 的坐标与代价。
// 基准字段 readonly，但基准内部 IMutableSplice 在合并相邻 splice 时会改 deleteCount / toInsert，
// C++ 不区分两者，字段按可改承载。
template <typename T> struct ISplice
{
    int start = 0;           // sequence.ts:9
    int deleteCount = 0;     // sequence.ts:10
    std::vector<T> toInsert; // sequence.ts:11
};

// 对位 ISpliceable<T>（sequence.ts:14）：可接受 splice 操作。
template <typename T> class ISpliceable
{
public:
    virtual ~ISpliceable() = default;
    virtual void splice(int start, int deleteCount, const std::vector<T> &toInsert) = 0;
};

// 对位 ISequence<T>（sequence.ts:18）：元素表 + splice 事件。
template <typename T> class ISequence
{
public:
    virtual ~ISequence() = default;
    virtual const std::vector<T> &elements() const = 0;
    virtual Event<ISplice<T>> onDidSplice() const = 0;
};

// 对位 Sequence<T>（sequence.ts:23）：splice 后向监听者广播同一次操作的描述。
// C++ 承载：`elements` / `onDidSplice` 基准是公开只读字段，这里按本仓约定暴露为访问器。
template <typename T> class Sequence final : public ISequence<T>, public ISpliceable<T>
{
public:
    Sequence() : m_onDidSpliceEvent(m_onDidSplice.event()) {}

    const std::vector<T> &elements() const override { return m_elements; }
    Event<ISplice<T>> onDidSplice() const override { return m_onDidSpliceEvent; }

    // 对位 splice(start, deleteCount, toInsert = [])：等价 Array.prototype.splice 的替换语义。
    void splice(int start, int deleteCount, const std::vector<T> &toInsert = {}) override
    {
        const int size = static_cast<int>(m_elements.size());
        const int from = start < 0 ? std::max(start + size, 0) : std::min(start, size);
        const int removeEnd = std::min(from + std::max(deleteCount, 0), size);
        m_elements.erase(m_elements.begin() + from, m_elements.begin() + removeEnd);
        m_elements.insert(m_elements.begin() + from, toInsert.begin(), toInsert.end());
        m_onDidSplice.fire(ISplice<T>{start, deleteCount, toInsert});
    }

private:
    std::vector<T> m_elements;            // 对位 elements
    Emitter<ISplice<T>> m_onDidSplice;    // 对位 _onDidSplice
    Event<ISplice<T>> m_onDidSpliceEvent; // 对位 onDidSplice
};

} // namespace nextpilot::plotscope::foundation
