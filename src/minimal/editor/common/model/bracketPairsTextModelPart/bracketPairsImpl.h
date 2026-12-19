#pragma once

#include "editor/common/core/position.h"
#include "editor/common/core/range.h"

#include <QByteArray>
#include <QVariant>
#include <QVector>
#include <functional>
#include <optional>

namespace nextpilot::plotscope::editor {

// 括号对彩色化的纯计算层：对位 VSCode
// `editor/common/model/bracketPairsTextModelPart/`（bracketPairsImpl.ts + bracketPairsTree/）
// —— 为每个括号字符计算嵌套层级（nesting level）；渲染承接在
// colorizedBracketPairsDecorationProvider（基准 :20，本仓由编辑器 widget 以
// Scintilla indicator 承载，属载体差异）。
//
// 本头文件是纯计算：只认括号字符与 UTF-8 字节位置，不依赖 Scintilla / 主题 / 语言服务。
// 语言的 brackets 由调用方按 languageId 传入（本仓默认 ()[]{}，对位 languages.ts 默认集，
// 不在无配置时纳入 <>，与基准 languages/supports/languageBracketsConfiguration.ts 一致）。

// 一个括号字符的着色跨度：position 为 UTF-8 字节偏移，length 恒为 1（括号是 ASCII 单字节）。
// level 从 0 起（最外层 0），取色时 level % kColorPoolSize。
// unmatched=true 表示该闭括号无匹配（对位基准 unexpected-closing-bracket）。
struct BracketSpan
{
    int position = 0;
    int level = 0;
    bool unmatched = false;
};

// 6 色池大小：对位基准 editorBracketHighlightingForeground1..6。
constexpr int kBracketColorPoolSize = 6;

// 默认括号对（顺序：开、闭）。对位 VSCode languages.ts 默认 brackets，未含 <>。
struct BracketPair
{
    char open;
    char close;
};

inline QVector<BracketPair> defaultBracketPairs() { return {{'(', ')'}, {'[', ']'}, {'{', '}'}}; }

// 计算全文括号着色跨度。independentPool=true 时对位基准
// editor.bracketPairColorization.independentColorPoolPerBracketType：每类括号单独计嵌套层级，
// 否则所有类型共享同一嵌套栈深度（基准 nestingLevel）。
//
// 算法：单遍扫描，遇开括号入栈并记 level；遇闭括号与栈顶同类则配对、取栈帧 level、出栈；
// 异类或栈空则标 unmatched。字符串/注释内的括号由调用方在传入前以语言层 mask 处理
// （本仓 lexer 已做 token 化，这里只处理裸括号字符，形态差异如实标注于 docs）。
inline QVector<BracketSpan> computeBracketSpans(const QByteArray &text, bool independentPool,
                                                const QVector<BracketPair> &pairs = defaultBracketPairs())
{
    struct Frame
    {
        char open;
        int level;
    };
    QVector<Frame> stack;
    int perType[256] = {0};
    QVector<BracketSpan> spans;

    auto isOpen = [&](char c, int *typeIndex) {
        for (int i = 0; i < pairs.size(); ++i)
            if (c == pairs[i].open)
            {
                if (typeIndex)
                    *typeIndex = i;
                return true;
            }
        return false;
    };
    auto isClose = [&](char c, int *typeIndex) {
        for (int i = 0; i < pairs.size(); ++i)
            if (c == pairs[i].close)
            {
                if (typeIndex)
                    *typeIndex = i;
                return true;
            }
        return false;
    };

    for (int i = 0; i < text.size(); ++i)
    {
        const char c = text.at(i);
        int type = -1;
        if (isOpen(c, &type))
        {
            const int level = independentPool ? perType[static_cast<unsigned char>(c)] : stack.size();
            ++perType[static_cast<unsigned char>(c)];
            stack.push_back(Frame{c, level});
            spans.push_back(BracketSpan{i, level, false});
        }
        else if (isClose(c, &type))
        {
            const unsigned char oc = static_cast<unsigned char>(pairs[type].open);
            if (!stack.isEmpty() && stack.last().open == pairs[type].open)
            {
                const int level = stack.last().level;
                stack.pop_back();
                if (perType[oc] > 0)
                    --perType[oc];
                spans.push_back(BracketSpan{i, level, false});
            }
            else
            {
                // 失配闭括号：不计层级，标 unmatched，渲染层用错误色。
                spans.push_back(BracketSpan{i, 0, true});
            }
        }
    }
    return spans;
}

// ============================================================================
// 括号匹配查询面（对位 BracketPairsImpl.ts 的 model.bracketPairs 三查询：
// matchBracket / findEnclosingBrackets / findNextBracket）。
// 载体差异（登记）：基准以 bracketPairsTree 增量树 + 20ms 截断承载（调用方
// matchBracket(position, 20)），本仓纯文本全量栈扫描——本仓文档规模远小于基准
// IDE 场景，截断语义以全量扫描承载。
// ============================================================================

// 一对匹配括号：均为 UTF-8 字节偏移（BracketSpan 同约定）。
// 语言差异可豁免：基准是 [Range, Range] 元组（无具名类型），C++ 以 struct 承载；
// open/close 两端语义与基准顺序逐一对位，只换实现形式，功能与结果一致。
struct BracketMatch
{
    int openPos = 0;
    int closePos = 0;
};

inline bool isBracketChar(char c, bool open, const QVector<BracketPair> &pairs)
{
    for (const BracketPair &p : pairs)
        if (open ? c == p.open : c == p.close)
            return true;
    return false;
}

// 对位 BracketPairsImpl.matchBracket(position, 20)：offset 指向开括号 → 向后找
// 配对闭括号；指向闭括号 → 向前找配对开括号；非括号字符 → nullopt。
inline std::optional<BracketMatch> matchBracket(const QByteArray &text, int offset,
                                                const QVector<BracketPair> &pairs = defaultBracketPairs())
{
    if (offset < 0 || offset >= text.size())
        return std::nullopt;
    const char c = text.at(offset);
    for (const BracketPair &p : pairs)
    {
        if (c == p.open)
        {
            int depth = 1;
            for (int i = offset + 1; i < text.size(); ++i)
            {
                const char t = text.at(i);
                if (t == p.open)
                    ++depth;
                else if (t == p.close)
                {
                    if (--depth == 0)
                        return BracketMatch{offset, i};
                }
            }
            return std::nullopt;
        }
        if (c == p.close)
        {
            int depth = 1;
            for (int i = offset - 1; i >= 0; --i)
            {
                const char t = text.at(i);
                if (t == p.close)
                    ++depth;
                else if (t == p.open)
                {
                    if (--depth == 0)
                        return BracketMatch{i, offset};
                }
            }
            return std::nullopt;
        }
    }
    return std::nullopt;
}

// 对位 BracketPairsImpl.findEnclosingBrackets(position, 20)：找包含 offset 的
// 最深括号对（开括号本身不算内含——offset==openPos 归 matchBracket 职责；
// offset==closePos 算内含，同基准 jumpToBracket 落在失配闭括号上的 fallback）。
inline std::optional<BracketMatch> findEnclosingBrackets(const QByteArray &text, int offset,
                                                         const QVector<BracketPair> &pairs = defaultBracketPairs())
{
    if (offset < 0 || offset > text.size())
        return std::nullopt;
    QVector<int> openStack;
    for (int i = 0; i < text.size(); ++i)
    {
        const char c = text.at(i);
        if (isBracketChar(c, true, pairs))
            openStack.push_back(i);
        else if (isBracketChar(c, false, pairs))
        {
            if (!openStack.isEmpty())
            {
                const int openPos = openStack.takeLast();
                // 内层先配对出栈，首个命中即最深。
                if (openPos < offset && offset <= i)
                    return BracketMatch{openPos, i};
            }
        }
    }
    return std::nullopt;
}

// 对位 BracketPairsImpl.findNextBracket(position)：从 offset（含）起向后找第一个
// 括号字符（开或闭）的字节偏移，无则 -1。基准返回 IFoundBracket{range}，
// 本仓以位置承载（BracketMatchingController 落点再转行号，登记）。
inline int findNextBracket(const QByteArray &text, int offset,
                           const QVector<BracketPair> &pairs = defaultBracketPairs())
{
    for (int i = qMax(0, offset); i < text.size(); ++i)
        if (isBracketChar(text.at(i), true, pairs) || isBracketChar(text.at(i), false, pairs))
            return i;
    return -1;
}

// ==================== bracketPairsImpl.ts 具名契约 ====================

// 对位 ContinueBracketSearchPredicate（bracketPairsImpl.ts:847）：() => boolean。
using ContinueBracketSearchPredicate = std::function<bool()>;

// 对位 BracketSearchCanceled（bracketPairsImpl.ts:860）：搜索被超时取消的哨兵。
// 基准为单例（private ctor + INSTANCE）。
class BracketSearchCanceled
{
public:
    static BracketSearchCanceled &INSTANCE()
    {
        static BracketSearchCanceled instance;
        return instance;
    }
    BracketSearchCanceled(const BracketSearchCanceled &) = delete;
    BracketSearchCanceled &operator=(const BracketSearchCanceled &) = delete;

private:
    BracketSearchCanceled() = default;
};

// 对位 BracketPairsTextModelPart extends Disposable（bracketPairsImpl.ts:21）：
// 文本模型的括号对能力面。复杂对象（TextModel/CallbackIterable/各事件）以 QVariant 承载，
// 方法名与参数逐字对齐基准公共契约。
class BracketPairsTextModelPart
{
public:
    virtual ~BracketPairsTextModelPart() = default;

    // 对位 handleLanguageConfigurationServiceChange（:23）。
    virtual void handleLanguageConfigurationServiceChange(const QVariant &e) { Q_UNUSED(e); }
    // 对位 handleDidChangeOptions（:30）。
    virtual void handleDidChangeOptions(const QVariant &e) { Q_UNUSED(e); }
    // 对位 handleDidChangeLanguage（:35）。
    virtual void handleDidChangeLanguage(const QVariant &e) { Q_UNUSED(e); }
    // 对位 handleDidChangeContent（:40）。
    virtual void handleDidChangeContent(const QVariant &change) { Q_UNUSED(change); }
    // 对位 handleDidChangeBackgroundTokenizationState（:44）。
    virtual void handleDidChangeBackgroundTokenizationState() {}
    // 对位 handleDidChangeTokens（:48）。
    virtual void handleDidChangeTokens(const QVariant &e) { Q_UNUSED(e); }
    // 对位 getBracketPairsInRange（:99）。
    virtual QVariant getBracketPairsInRange(const core::Range &range)
    {
        Q_UNUSED(range);
        return QVariant();
    }
    // 对位 getBracketPairsInRangeWithMinIndentation（:105）。
    virtual QVariant getBracketPairsInRangeWithMinIndentation(const core::Range &range)
    {
        Q_UNUSED(range);
        return QVariant();
    }
    // 对位 getBracketsInRange（:111）。
    virtual QVariant getBracketsInRange(const core::Range &range, bool onlyColorizedBrackets = false)
    {
        Q_UNUSED(range);
        Q_UNUSED(onlyColorizedBrackets);
        return QVariant();
    }
    // 对位 hasUnmatchedClosingBracketAfter（:118）。
    virtual bool hasUnmatchedClosingBracketAfter(const core::Position &position, const QString &openingBracket)
    {
        Q_UNUSED(position);
        Q_UNUSED(openingBracket);
        return false;
    }
    // 对位 findMatchingBracketUp（:122）。
    virtual std::optional<core::Range> findMatchingBracketUp(const QString &bracket, const core::Position &position,
                                                             std::optional<int> maxDuration = std::nullopt)
    {
        Q_UNUSED(bracket);
        Q_UNUSED(position);
        Q_UNUSED(maxDuration);
        return std::nullopt;
    }
};

} // namespace nextpilot::plotscope::editor
