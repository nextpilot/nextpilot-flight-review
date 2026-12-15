// 对位基准 1.148.0 src/vs/editor/common/core/wordHelper.ts（逐字移植，方法面全量）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include <QElapsedTimer>
#include <QRegularExpression>
#include <QString>

#include <deque>
#include <functional>
#include <mutex>
#include <optional>

namespace nextpilot::plotscope::editor::core {

// 对位 USUAL_WORD_SEPARATORS（wordHelper.ts:10，逐字）。
// NOLINT(bugprone-throwing-static-initialization)：载体差异——TS 模块顶层常量注册 ↔ C++ 内联静态初始化，
// QStringLiteral 构造实际 noexcept，静态初始化期注册是本层的既有模式（与已合并注册文件口径一致）。
inline const QString USUAL_WORD_SEPARATORS =
    QStringLiteral("`~!@#$%^&*()-=+[{]}\\|;:'\",.<>/?"); // NOLINT(bugprone-throwing-static-initialization)

// 对位 IWordAtPosition（wordHelper.ts:15）。Word inside a model。
struct IWordAtPosition
{
    QString word;        // 对位 readonly word（wordHelper.ts:19）：The word.
    int startColumn = 0; // 对位 readonly startColumn（wordHelper.ts:23）：The column where the word starts.
    int endColumn = 0;   // 对位 readonly endColumn（wordHelper.ts:27）：The column where the word ends.
};

// 对位 createWordRegExp(allowInWords)（wordHelper.ts:37，基准内部函数）。
// 载体差异：JS RegExp → QRegularExpression（PCRE2）。'g' 标志由迭代器语义天然覆盖，
// ignoreCase/multiline/unicode 分别映射 CaseInsensitive/Multiline/UseUnicodePropertiesOption。
inline QRegularExpression createWordRegExp(const QString &allowInWords = QString())
{
    QString source = QStringLiteral("(-?\\d*\\.\\d\\w*)|([^");
    for (const QChar sep : USUAL_WORD_SEPARATORS)
    {
        if (allowInWords.indexOf(sep) >= 0)
        {
            continue;
        }
        source += QLatin1Char('\\');
        source += sep;
    }
    source += QStringLiteral("\\s]+)");
    return QRegularExpression(source);
}

// 对位 DEFAULT_WORD_REGEXP（wordHelper.ts:50）：
// catches numbers (including floating numbers) in the first group, and alphanum in the second
inline const QRegularExpression &DEFAULT_WORD_REGEXP()
{
    static const QRegularExpression regexp = createWordRegExp();
    return regexp;
}

// 对位 ensureValidWordDefinition(wordDefinition)（wordHelper.ts:52）。
// 载体差异：JS global 标志缺失即重建以避免 lastIndex 死循环——QRegularExpressionMatchIterator
// 天然无此问题，本函数承载 options 规范化语义（空入参回落 DEFAULT_WORD_REGEXP）。
inline QRegularExpression ensureValidWordDefinition(const QRegularExpression &wordDefinition = QRegularExpression())
{
    QRegularExpression result = DEFAULT_WORD_REGEXP();

    if (!wordDefinition.pattern().isEmpty())
    {
        QRegularExpression::PatternOptions options;
        if (wordDefinition.patternOptions() & QRegularExpression::CaseInsensitiveOption)
        {
            options |= QRegularExpression::CaseInsensitiveOption;
        }
        if (wordDefinition.patternOptions() & QRegularExpression::MultilineOption)
        {
            options |= QRegularExpression::MultilineOption;
        }
        if (wordDefinition.patternOptions() & QRegularExpression::UseUnicodePropertiesOption)
        {
            options |= QRegularExpression::UseUnicodePropertiesOption;
        }
        result = QRegularExpression(wordDefinition.pattern(), options);
    }

    return result;
}

// 对位 IGetWordAtTextConfig（wordHelper.ts:79）。
struct IGetWordAtTextConfig
{
    int maxLen = 0;     // 对位 maxLen（wordHelper.ts:80）
    int windowSize = 0; // 对位 windowSize（wordHelper.ts:82）
    int timeBudget = 0; // 对位 timeBudget（wordHelper.ts:84）
};

// 对位 const _defaultConfig = new LinkedList<IGetWordAtTextConfig>()（wordHelper.ts:86），
// unshift 默认值 {maxLen: 1000, windowSize: 15, timeBudget: 150}（wordHelper.ts:88-92）。
// 载体差异：LinkedList.unshift → deque.push_front；setDefaultGetWordAtTextConfig 返回
// disposer（对位 toDisposable(rm)，调用即移除对应登记项）。
inline std::deque<IGetWordAtTextConfig> &defaultGetWordAtTextConfigs()
{
    static std::deque<IGetWordAtTextConfig> configs = [] {
        std::deque<IGetWordAtTextConfig> d;
        d.push_back(IGetWordAtTextConfig{1000, 15, 150}); // 对位 _defaultConfig.unshift（wordHelper.ts:88）
        return d;
    }();
    return configs;
}

// 对位 setDefaultGetWordAtTextConfig(value)（wordHelper.ts:93）。
inline std::function<void()> setDefaultGetWordAtTextConfig(const IGetWordAtTextConfig &value)
{
    static std::mutex mutex; // 载体差异：JS 单线程假设 → C++ 静态初始化期登记需互斥
    std::lock_guard<std::mutex> lock(mutex);
    auto &configs = defaultGetWordAtTextConfigs();
    configs.push_front(value);
    return [&configs]() { configs.pop_front(); };
}

// 对位 _findRegexMatchEnclosingPosition(wordDefinition, text, pos, stopPos)（wordHelper.ts:164，基准内部函数）。
// 载体差异：JS 的 wordDefinition.lastIndex 赋值与 exec 推进由「从 startOffset 起的
// 顺序迭代」承载（globalMatch(text, startOffset)）；match.lastIndex 判定对应 capturedEnd()。
inline std::optional<IWordAtPosition> _findRegexMatchEnclosingPosition(const QRegularExpression &wordDefinition,
                                                                       const QString &text, int pos, int stopPos,
                                                                       int startOffset)
{
    QRegularExpressionMatchIterator it = wordDefinition.globalMatch(text, std::max(0, startOffset));
    while (it.hasNext())
    {
        const QRegularExpressionMatch match = it.next();
        const int matchIndex = match.capturedStart(); // 对位 match.index || 0
        const int matchEnd = match.capturedEnd();     // 对位 wordDefinition.lastIndex（global 推进后）
        if (matchIndex <= pos && matchEnd >= pos)
        {
            return IWordAtPosition{match.captured(0), matchIndex, matchEnd};
        }
        else if (stopPos > 0 && matchIndex > stopPos)
        {
            return std::nullopt;
        }
    }
    return std::nullopt;
}

// 对位 getWordAtText(column, wordDefinition, text, textOffset, config)（wordHelper.ts:98）。
inline std::optional<IWordAtPosition> getWordAtText(int column, const QRegularExpression &wordDefinitionRaw,
                                                    const QString &textRaw, int textOffset,
                                                    const std::optional<IGetWordAtTextConfig> &configIn = std::nullopt)
{
    // Ensure the regex has the 'g' flag, otherwise this will loop forever
    // （载体差异：C++ 侧本行为 options 规范化）
    const QRegularExpression wordDefinition = ensureValidWordDefinition(wordDefinitionRaw);

    // 对位 if (!config) config = Iterable.first(_defaultConfig)!（wordHelper.ts:103）
    IGetWordAtTextConfig config;
    if (configIn.has_value())
    {
        config = *configIn;
    }
    else
    {
        config = defaultGetWordAtTextConfigs().front();
    }

    QString text = textRaw;
    int offset = textOffset;

    if (static_cast<int>(text.size()) > config.maxLen)
    {
        // don't throw strings that long at the regexp
        // but use a sub-string in which a word must occur
        int start = column - config.maxLen / 2;
        if (start < 0)
        {
            start = 0;
        }
        else
        {
            offset += start;
        }
        text = text.mid(start, column + config.maxLen / 2 - start);
        return getWordAtText(column, wordDefinition, text, offset, config);
    }

    const QElapsedTimer t1 = [] {
        QElapsedTimer timer;
        timer.start();
        return timer;
    }(); // 对位 const t1 = Date.now()（wordHelper.ts:119）
    const int pos = column - 1 - offset;

    int prevRegexIndex = -1;
    std::optional<IWordAtPosition> match;

    for (int i = 1;; i++)
    {
        // check time budget
        if (t1.elapsed() >= config.timeBudget)
        {
            break;
        }

        // reset the index at which the regexp should start matching, also know where it
        // should stop so that subsequent search don't repeat previous searches
        const int regexIndex = pos - config.windowSize * i;
        const auto thisMatch =
            _findRegexMatchEnclosingPosition(wordDefinition, text, pos, prevRegexIndex, std::max(0, regexIndex));

        if (!thisMatch.has_value() && match.has_value())
        {
            // stop: we have something
            break;
        }

        match = thisMatch;

        // stop: searched at start
        if (regexIndex <= 0)
        {
            break;
        }
        prevRegexIndex = regexIndex;
    }

    if (match.has_value())
    {
        // 对位 result（wordHelper.ts:148-152）：startColumn/endColumn 为 1-based 列。
        return IWordAtPosition{match->word, offset + 1 + match->startColumn,
                               offset + 1 + match->startColumn + static_cast<int>(match->word.size())};
        // 对位 wordDefinition.lastIndex = 0（wordHelper.ts:153）：C++ 迭代器无跨调用状态，无需重置。
    }

    return std::nullopt;
}

} // namespace nextpilot::plotscope::editor::core
