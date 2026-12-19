#pragma once

// wordDistance.h —— 对位 VSCode `editor/contrib/suggest/browser/wordDistance.ts`
// （1.148.0）。
//
// 基准出处：wordDistance.ts :18 WordDistance 抽象（:20 None 单例 distance→0）、
// :22 create（localityBonus 配置门 + BracketSelectionRangeProvider 括号选择域 +
// editorWorkerService.computeWordRanges 词→行表 + 当前词剔除）、:71 distance
// （Keyword 恒远、未命中词恒远、括号嵌套逐层块距递减）。
//
// 载体差异（登记）：
//   1. editorWorkerService.computeWordRanges（Web Worker 异步词表）→ 编辑器主线程
//      本地扫描承载（同构语义：括号域内 word → 行列表，当前词剔除）。
//   2. BracketSelectionRangeProvider（smartSelect 特性文件）→ 本文件内联括号嵌套扫描
//      （smartSelect 单元未落地前的同构承载，登记）。
//   3. localityBonus 配置门（editor.suggest.localityBonus）→ create 展参开关承载。

#include <QHash>
#include <QList>

#include <memory>

#include "editor/common/core/position.h"

namespace nextpilot::plotscope {
namespace scintillaeditor {
} // namespace scintillaeditor
namespace editor {
struct CompletionItem;
} // namespace editor
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

// 对位 wordDistance.ts :18 WordDistance。
class WordDistance
{
public:
    virtual ~WordDistance() = default;

    // 对位 :71 distance(anchor, suggestion)。
    virtual int distance(const core::Position &anchor, const CompletionItem &item) const = 0;
};

// 对位 :20 WordDistance.None 单例（恒 0）。
// 语言差异可豁免：基准是模块级单例对象（无具名类型），C++ 以空对象子类承载同一语义；
// distance 恒 0 与基准逐一对位，只换实现形式，功能与结果一致。
class NoneWordDistance final : public WordDistance
{
public:
    int distance(const core::Position &, const CompletionItem &) const override { return 0; }
};

// 对位 :22 create：localityBonus 关 → None；开 → 括号域词表扫描承载。
// 返回堆指针（调用方持有，基准异步返回面收敛为同步）。
std::unique_ptr<WordDistance> createWordDistance(editor::ICodeEditor *editor, const core::Position &position,
                                                 bool localityBonus);

} // namespace nextpilot::plotscope::editor
