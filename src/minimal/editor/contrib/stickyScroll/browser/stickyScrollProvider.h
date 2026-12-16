#pragma once

#include "editor/common/languages.h"

#include <QVector>

namespace nextpilot::plotscope::editor {

// Sticky scroll 纯逻辑层：对位 VSCode `contrib/stickyScroll/browser/stickyScrollProvider.ts`
// 的 foldingProviderModel 分支——基于折叠层级，返回当前视口首行所在的祖先折叠作用域头行
// （从外到内）。
//
// 输入 foldLevels 为逐行 SCI_GETFOLDLEVEL 的原始值（高 16 位为层级，SC_FOLDLEVELHEADERFLAG
// 标记头行）；firstLine 为 0 基首可见行；maxCount 为 editor.stickyScroll.maxLineCount。
// 输出 0 基行号列表（从最外层祖先到最内层），供渲染层取该行文本固定显示在编辑器顶部。

// 从 SCI_GETFOLDLEVEL 原始值提取折叠层级（低 16 位为标志，高 16 位为 level）。
inline int foldLevelOf(int raw) { return raw >> 16; }
inline bool isFoldHeader(int raw) { return (raw & 0x2000) != 0; } // SC_FOLDLEVELHEADERFLAG

// 计算 sticky 行链：从 firstLine 向上找各层级的折叠头行。
//
// 语义（对位 stickyScrollProvider.ts getStickyLinesForFolding）：
//   - 若 firstLine 自身是某折叠块的头行，则该头行即为最内层 sticky 行；
//   - 再向外找包含该块的祖先头行（层级严格递减），逐层上溯；
//   - 结果从外到内排序，最多 maxCount 行；无折叠结构时返回空。
//
// foldLevels[i] 对应第 i 行（0 基）的 SCI_GETFOLDLEVEL 原始值。
inline QVector<int> computeStickyFoldLines(const QVector<int> &foldLevels, int firstLine, int maxCount)
{
    QVector<int> result;
    if (foldLevels.isEmpty() || maxCount <= 0)
        return result;
    if (firstLine < 0)
        firstLine = 0;
    if (firstLine >= foldLevels.size())
        firstLine = foldLevels.size() - 1;

    // 从 firstLine 向上找最近的折叠头行作为最内层作用域。
    const int baseLevel = foldLevelOf(foldLevels[firstLine]);
    int innerLevel = baseLevel;
    int innerLine = -1;
    for (int i = firstLine; i >= 0 && i <= foldLevels.size() - 1; --i)
    {
        const int raw = foldLevels[i];
        if (isFoldHeader(raw) && foldLevelOf(raw) < innerLevel)
        {
            innerLine = i;
            innerLevel = foldLevelOf(raw);
            break;
        }
    }
    if (innerLine < 0)
        return result; // 首行不在任何折叠块内 → 无 sticky 行。

    // 收集从最内到最外的祖先头行：从 innerLine 继续向上找层级更低的头行。
    QVector<int> innerToOuter;
    innerToOuter.append(innerLine);
    int currentLevel = innerLevel;
    for (int i = innerLine - 1; i >= 0 && innerToOuter.size() < maxCount; --i)
    {
        const int raw = foldLevels[i];
        if (isFoldHeader(raw))
        {
            const int lvl = foldLevelOf(raw);
            if (lvl < currentLevel)
            {
                innerToOuter.append(i);
                currentLevel = lvl;
            }
        }
    }
    // 翻转为从外到内（渲染层按此顺序自上而下固定显示）。
    for (int i = innerToOuter.size() - 1; i >= 0; --i)
        result.append(innerToOuter[i]);
    return result;
}

// 在符号树中深度优先找覆盖 line 的嵌套符号链，把各层 selectionRange 起始行（1 基）追加到 out。
// range 含端点；命中一层后只继续下探该层的子符号（等价 StickyModel 的单条祖先链）。
inline void appendCoveringSymbolLines(const QList<DocumentSymbol> &symbols, int line, int maxCount, QVector<int> *out)
{
    for (const DocumentSymbol &symbol : symbols)
    {
        if (line < symbol.range.startLineNumber || line > symbol.range.endLineNumber)
            continue;
        out->append(symbol.selectionRange.startLineNumber);
        if (out->size() < maxCount)
            appendCoveringSymbolLines(symbol.children, line, maxCount, out);
        return;
    }
}

// outlineModel 分支（基准默认模型）：从文档符号树取覆盖当前首可见行的嵌套符号作用域链
// （基准 StickyModelFromCandidateOutlineProvider 基于 OutlineModel）。返回 1 基
// selectionRange 起始行（从外到内），最多 maxCount 个；无覆盖时为空。
inline QVector<int> computeStickyOutlineLines(const QList<::nextpilot::plotscope::editor::DocumentSymbol> &symbols,
                                              int oneBasedLine, int maxCount)
{
    QVector<int> result;
    if (maxCount <= 0)
        return result;
    appendCoveringSymbolLines(symbols, oneBasedLine, maxCount, &result);
    return result;
}

} // namespace nextpilot::plotscope::editor
