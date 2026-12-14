#pragma once

#include <QByteArray>
#include <QVector>

namespace nextpilot::plotscope::editor {

// 括号对彩色化的纯计算层：对位 VSCode
// `editor/common/model/bracketPairsTextModelPart/`（bracketPairsImpl.ts + bracketPairsTree/）
// —— 为每个括号字符计算嵌套层级（nesting level）；渲染承接在
// colorizedBracketPairsDecorationProvider（基准 :20，本仓由编辑器 widget 以
// Scintilla indicator 承载，属载体差异）。
//
// 本头文件是纯计算：只认括号字符与 UTF-8 字节位置，不依赖 Scintilla / 主题 / 语言服务。
// 语言的 brackets 由调用方按 languageId 传入（本仓默认 ()[]{}，对位 languages.ts 默认集，
// 不在无配置时纳入 <>，与基准 languageBracketsConfiguration.ts 一致）。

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

} // namespace nextpilot::plotscope::editor
