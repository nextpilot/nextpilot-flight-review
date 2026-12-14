#pragma once

// 文件树缩进参考线的纯几何裁决（对位 VSCode vs/base/browser/ui/tree/abstractTree.ts
// 的 IndentGuidesRenderer，renderIndentGuides 默认 onHover）。
// 只算"该画哪几段、每段的纵向区间"，不碰 Qt UI：ExplorerTreeView 负责把 level 映射成
// 像素 x 并落笔，test_file_explorer.cpp 直接验证这里的裁决，无需真渲染。

#include <vector>

#include <QModelIndex>

namespace nextpilot::plotscope::workbench::files {

// 行的可见层级，与 QTreeView 的 branch 几何同口径：从 rootIndex 起算，rootIndex 的
// 直接子节点为 0。不能按 parent().isValid() 一路数到模型根——文件树用 setRootIndex
// 隐藏了根，隐藏根也是 valid 的，多算这一层会让所有导引线相对 twistie 错位一列
// （穿透展开箭头、连接段落到错误缩进列）。
inline int explorerViewDepth(const QModelIndex &index, const QModelIndex &rootIndex)
{
    int depth = 0;
    for (QModelIndex p = index.parent(); p.isValid() && p != rootIndex; p = p.parent())
        ++depth;
    return depth;
}

// 一条参考线段：level 为缩进列序号（0 = 最外层），[top, bottom] 为行内像素区间（含两端）。
struct ExplorerIndentGuideSegment
{
    int level;
    int top;
    int bottom;
};

// twistie（展开箭头）纵向留空半径：连接段在箭头处断开，各留 7px。
// 对位 VSCode twistie 16px 高的一半再收 1px，保证线不压箭头、也不留过大豁口。
inline constexpr int kExplorerIndentGuideTwistieGapHalf = 7;

// 裁决一行画哪些参考线段。行为对位 VSCode onHover：
// - 无悬停（hoverDepth < 0）→ 不画；
// - 该行不在悬停行的祖先链上（含悬停行自身）→ 不画；
// - 根层（rowDepth <= 0）→ 不画（VSCode 不给根层 guide）；
// - 悬停行自身：画 0..hoverDepth-1 整段（悬停行自己的祖先列）；
// - 严格祖先行（rowDepth < hoverDepth）：画 0..rowDepth-1 整段，另加 level = rowDepth 的
//   连接段（通向悬停行的那条竖线），在 twistie 处上下断开——"不遮挡折叠"的来源。
inline std::vector<ExplorerIndentGuideSegment>
explorerIndentGuideSegments(int rowDepth, int hoverDepth, bool rowOnHoverChain, int rowHeight,
                            int twistieGapHalf = kExplorerIndentGuideTwistieGapHalf)
{
    std::vector<ExplorerIndentGuideSegment> segments;
    if (hoverDepth < 0 || !rowOnHoverChain || rowDepth <= 0)
        return segments;

    const int fullTop = 0;
    const int fullBottom = rowHeight - 1;
    for (int level = 0; level < rowDepth; ++level)
        segments.push_back({level, fullTop, fullBottom});

    if (rowDepth < hoverDepth)
    {
        // 连接段：穿过 twistie 列的那条竖线，中段留空给展开箭头。
        const int center = rowHeight / 2;
        if (center - twistieGapHalf > fullTop)
            segments.push_back({rowDepth, fullTop, center - twistieGapHalf});
        if (center + twistieGapHalf < fullBottom)
            segments.push_back({rowDepth, center + twistieGapHalf, fullBottom});
    }
    return segments;
}

} // namespace nextpilot::plotscope::workbench::files
