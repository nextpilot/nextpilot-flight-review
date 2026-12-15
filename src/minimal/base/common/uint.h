// 对位基准 1.148.0 src/vs/base/common/uint.ts（逐字移植，方法面全量）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include <cstdint>

namespace nextpilot::plotscope::foundation {

// 对位 Constants（uint.ts:8-37）。
namespace uint_constants {
// MAX SMI (SMall Integer) as defined in v8.
constexpr int MAX_SAFE_SMALL_INTEGER = 1 << 30;                      // uint.ts:16
constexpr int MIN_SAFE_SMALL_INTEGER = -(1 << 30);                   // uint.ts:23
constexpr unsigned int MAX_UINT_8 = 255;                             // 2^8 - 1（uint.ts:29）
constexpr unsigned int MAX_UINT_16 = 65535;                          // 2^16 - 1（uint.ts:34）
constexpr unsigned int MAX_UINT_32 = 4294967295u;                    // 2^32 - 1（uint.ts:39）
constexpr unsigned int UNICODE_SUPPLEMENTARY_PLANE_BEGIN = 0x010000; // uint.ts:42
} // namespace uint_constants

// 对位 toUint8(v)（uint.ts:41-48）。
inline unsigned int toUint8(int v)
{
    if (v < 0)
    {
        return 0;
    }
    if (v > static_cast<int>(uint_constants::MAX_UINT_8))
    {
        return uint_constants::MAX_UINT_8;
    }
    return static_cast<unsigned int>(v);
}

// 对位 toUint32(v)（uint.ts:50-57）。
inline unsigned int toUint32(int v)
{
    if (v < 0)
    {
        return 0;
    }
    if (v > static_cast<int>(uint_constants::MAX_UINT_32))
    {
        return uint_constants::MAX_UINT_32;
    }
    return static_cast<unsigned int>(v);
}

} // namespace nextpilot::plotscope::foundation
