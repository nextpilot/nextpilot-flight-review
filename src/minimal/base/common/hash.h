// 对位基准 1.148.0 src/vs/base/common/hash.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include <QString>

namespace nextpilot::plotscope::foundation {
namespace hash {

// 对位 hash.ts:44 numberHash(val, initialHashVal)：hashVal * 31 + val，保持 int32。
// 基准的 `| 0` 是截断到 int32；C++ 以无符号运算承载同一截断，避免有符号溢出。
inline int numberHash(int val, int initialHashVal)
{
    const unsigned int acc = (static_cast<unsigned int>(initialHashVal) << 5) -
                             static_cast<unsigned int>(initialHashVal) + static_cast<unsigned int>(val);
    return static_cast<int>(acc);
}

// 对位 hash.ts:48 booleanHash(b, initialHashVal)。
inline int booleanHash(bool b, int initialHashVal) { return numberHash(b ? 433 : 863, initialHashVal); }

// 对位 hash.ts:52 stringHash(s, hashVal)。
inline int stringHash(const QString &s, int hashVal)
{
    hashVal = numberHash(149417, hashVal);
    for (int i = 0, length = s.size(); i < length; i++)
    {
        hashVal = numberHash(s.at(i).unicode(), hashVal);
    }
    return hashVal;
}

// 对位 hash.ts:69 ConstantStringHash：把 stringHash 对固定串的仿射变换预计算成乘数 + 加数。
class ConstantStringHash
{
public:
    explicit ConstantStringHash(const QString &value)
    {
        int m = 31; // 计入 stringHash 的种子步
        for (int i = 0; i < value.size(); i++)
        {
            m = static_cast<int>(static_cast<unsigned int>(m) * 31u);
        }
        m_multiplier = m;
        m_addend = stringHash(value, 0);
    }

    // 对位 hash.ts:85 apply(hashVal)：等价于 stringHash(value, hashVal)，hashVal 为 int32。
    int apply(int hashVal) const
    {
        const unsigned int acc = static_cast<unsigned int>(hashVal) * static_cast<unsigned int>(m_multiplier) +
                                 static_cast<unsigned int>(m_addend);
        return static_cast<int>(acc);
    }

private:
    int m_multiplier;
    int m_addend;
};

// 对位 hash.ts:91 ARRAY_HASH_SEED / :94 OBJECT_HASH_SEED。
inline constexpr int ARRAY_HASH_SEED = 104579;
inline constexpr int OBJECT_HASH_SEED = 181387;

// 对位 hash.ts:18 hash(obj) 与 :22 doHash(obj, hashVal)。
// 基准按 typeof 分派；C++ 以重载承载同一分派（每个重载对应基准的一个分支）。
inline int doHash(std::nullptr_t, int hashVal) { return numberHash(349, hashVal); }
inline int doHash(const QString &obj, int hashVal) { return stringHash(obj, hashVal); }
inline int doHash(bool obj, int hashVal) { return booleanHash(obj, hashVal); }
inline int doHash(int obj, int hashVal) { return numberHash(obj, hashVal); }

inline int hash(const QString &obj) { return doHash(obj, 0); }
inline int hash(bool obj) { return doHash(obj, 0); }
inline int hash(int obj) { return doHash(obj, 0); }

} // namespace hash
} // namespace nextpilot::plotscope::foundation
