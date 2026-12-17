// 对位基准 1.148.0 src/vs/editor/common/core/wordCharacterClassifier.ts（逐字移植）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/charCode.h"
#include "editor/common/core/characterClassifier.h"

#include <QString>

#include <cstddef>
#include <list>
#include <map>
#include <mutex>
#include <unordered_map>

namespace nextpilot::plotscope::editor::core {

// 对位 wordCharacterClassifier.ts :98 IntlWordSegmentData extends Intl.SegmentData：
// ICU 断词段数据（segment/index/input + isWordLike）。本仓无 Intl.Segmenter 承载场景
// （头注载体差异），此处仅补具名数据结构契约。
struct IntlWordSegmentData
{
    QString segment;
    int index = 0;
    QString input;
    bool isWordLike = true;
};

// 对位 WordCharacterClass（wordCharacterClassifier.ts:12 const enum）。
// 基准 IntlWordSegmentData/WordSeparators/Whitespace/Regular 四态；本仓 const enum →
// enum class 一比一承载。消费端 word_character_class::* 保留为兼容别名。
enum class WordCharacterClass
{
    Regular = 0,
    Whitespace = 1,
    WordSeparator = 2,
    WordSeparators = 2, // 对位基准 WordSeparators 同值
};

namespace word_character_class {
constexpr WordCharacterClass Regular = WordCharacterClass::Regular;
constexpr WordCharacterClass Whitespace = WordCharacterClass::Whitespace;
constexpr WordCharacterClass WordSeparator = WordCharacterClass::WordSeparator;
} // namespace word_character_class

// 兼容重载：CharacterClassifier::get() 返回 unsigned int（分类值），与 enum class 比较时
// 按底层值比较（const enum → enum class 承载的兼容面）。
inline bool operator==(unsigned int lhs, WordCharacterClass rhs) { return lhs == static_cast<unsigned int>(rhs); }
inline bool operator==(WordCharacterClass lhs, unsigned int rhs) { return static_cast<unsigned int>(lhs) == rhs; }
inline bool operator!=(unsigned int lhs, WordCharacterClass rhs) { return !(lhs == rhs); }
inline bool operator!=(WordCharacterClass lhs, unsigned int rhs) { return !(lhs == rhs); }

// 对位 WordCharacterClassifier extends CharacterClassifier<WordCharacterClass>（wordCharacterClassifier.ts:18）。
//
// 载体差异（登记）：基准的 Intl.Segmenter 侧（intlSegmenterLocales 字段、_segmenter、
// findPrevIntlWordBeforeOrAtOffset / findNextIntlWordAtOrAfterOffset /
// _getIntlSegmenterWordsOnLine / _filterWordSegments / _isWordLike、IntlWordSegmentData，
// wordCharacterClassifier.ts:20-98）依赖 ICU 断词器（Intl.Segmenter granularity:'word'），
// Qt/本产品当前无对应承载场景，不承载；构造函数的 intlSegmenterLocales 形参随之收窄。
// 词分类核心（分隔符/空白分类）逐字对位。
class WordCharacterClassifier : public CharacterClassifier
{
public:
    // 对位 constructor(wordSeparators, intlSegmenterLocales)（wordCharacterClassifier.ts:25，
    // locales 形参因上文载体差异不承载）。
    explicit WordCharacterClassifier(const QString &wordSeparators)
        : CharacterClassifier(static_cast<int>(word_character_class::Regular))
    {
        const std::u16string u16 = wordSeparators.toStdU16String();
        for (size_t i = 0; i < u16.size(); i++)
        {
            set(static_cast<int>(u16[i]), static_cast<int>(word_character_class::WordSeparator));
        }

        set(static_cast<int>(foundation::CharCode::Space), static_cast<int>(word_character_class::Whitespace));
        set(static_cast<int>(foundation::CharCode::Tab), static_cast<int>(word_character_class::Whitespace));
    }
};

// 对位 const wordClassifierCache = new LRUCache<string, WordCharacterClassifier>(10)
// （wordCharacterClassifier.ts:102）：容量 10 逐字。C++ 侧以 std::list + unordered_map 承载。
class WordClassifierCache
{
public:
    // 对位 getMapForWordSeparators(wordSeparators, intlSegmenterLocales)（wordCharacterClassifier.ts:104，
    // locales 形参因上文载体差异不承载；缓存 key 相应收窄为 wordSeparators）。
    static WordCharacterClassifier &getMapForWordSeparators(const QString &wordSeparators)
    {
        std::lock_guard<std::mutex> lock(m_mutex());
        auto &cache = instance();
        const auto it = cache.m_index.find(wordSeparators);
        if (it != cache.m_index.end())
        {
            cache.m_order.splice(cache.m_order.begin(), cache.m_order, it->second);
            return *it->second->second;
        }
        cache.m_order.emplace_front(wordSeparators, std::make_unique<WordCharacterClassifier>(wordSeparators));
        cache.m_index[wordSeparators] = cache.m_order.begin();
        if (cache.m_order.size() > 10)
        {
            cache.m_index.erase(cache.m_order.back().first);
            cache.m_order.pop_back();
        }
        return *cache.m_order.front().second;
    }

private:
    static WordClassifierCache &instance()
    {
        static WordClassifierCache cache;
        return cache;
    }
    static std::mutex &m_mutex()
    {
        static std::mutex mutex;
        return mutex;
    }
    std::list<std::pair<QString, std::unique_ptr<WordCharacterClassifier>>> m_order;
    std::map<QString, decltype(m_order)::iterator> m_index;
};

} // namespace nextpilot::plotscope::editor::core
