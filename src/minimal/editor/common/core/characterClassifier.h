// 对位基准 1.148.0 src/vs/editor/common/core/characterClassifier.ts（逐字移植，方法面全量）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/uint.h"

#include <array>
#include <cstddef>
#include <map>

namespace nextpilot::plotscope::editor::core {

// 对位 CharacterClassifier<T extends number>（characterClassifier.ts:11）。
// 载体差异：TS 泛型 T 归一为 unsigned int（所有基准用法均为 number 枚举，
// 值经 toUint8 归一，与基准 _defaultValue/_value 的 toUint8 处理一致）。
class CharacterClassifier
{
public:
    // 对位 constructor(_defaultValue)（characterClassifier.ts:24）。
    explicit CharacterClassifier(int _defaultValue)
    {
        const unsigned int defaultValue = foundation::toUint8(_defaultValue);

        m_defaultValue = defaultValue;
        m_asciiMap = _createAsciiMap(defaultValue);
    }

    // 对位 set(charCode, _value)（characterClassifier.ts:38）。
    void set(int charCode, int _value)
    {
        const unsigned int value = foundation::toUint8(_value);

        if (charCode >= 0 && charCode < 256)
        {
            m_asciiMap[static_cast<size_t>(charCode)] = value;
        }
        else
        {
            m_map[charCode] = value;
        }
    }

    // 对位 get(charCode)（characterClassifier.ts:48）。
    unsigned int get(int charCode) const
    {
        if (charCode >= 0 && charCode < 256)
        {
            return m_asciiMap[static_cast<size_t>(charCode)];
        }
        const auto it = m_map.find(charCode);
        return (it != m_map.end()) ? it->second : m_defaultValue;
    }

    // 对位 clear()（characterClassifier.ts:55）。
    void clear()
    {
        m_asciiMap.fill(m_defaultValue);
        m_map.clear();
    }

private:
    // 对位 _createAsciiMap(defaultValue)（characterClassifier.ts:32）。
    static std::array<unsigned int, 256> _createAsciiMap(unsigned int defaultValue)
    {
        std::array<unsigned int, 256> asciiMap{};
        asciiMap.fill(defaultValue);
        return asciiMap;
    }

    // 对位 _asciiMap（characterClassifier.ts:15）：ASCII 快速通道。
    std::array<unsigned int, 256> m_asciiMap{};
    // 对位 _map（characterClassifier.ts:20）：稀疏 map。
    std::map<int, unsigned int> m_map;
    // 对位 _defaultValue（characterClassifier.ts:24 字段）。
    unsigned int m_defaultValue = 0;
};

// 对位 const enum Boolean（characterClassifier.ts:61-64）。
// 基准 const enum → enum class 一比一承载；boolean_enum::* 保留为兼容别名。
enum class Boolean
{
    False = 0,
    True = 1,
};
namespace boolean_enum {
constexpr Boolean False = Boolean::False;
constexpr Boolean True = Boolean::True;
} // namespace boolean_enum

// 对位 CharacterSet（characterClassifier.ts:68）。
class CharacterSet
{
public:
    CharacterSet() : m_actual(static_cast<int>(boolean_enum::False)) {} // 对位 constructor（characterClassifier.ts:72）

    // 对位 add(charCode)（characterClassifier.ts:77）。
    void add(int charCode) { m_actual.set(charCode, static_cast<int>(boolean_enum::True)); }

    // 对位 has(charCode)（characterClassifier.ts:81）。
    bool has(int charCode) const { return (m_actual.get(charCode) == static_cast<int>(boolean_enum::True)); }

    // 对位 clear()（characterClassifier.ts:85）。
    void clear() { m_actual.clear(); }

private:
    CharacterClassifier m_actual; // 对位 _actual（characterClassifier.ts:70）
};

} // namespace nextpilot::plotscope::editor::core
