#pragma once

// 文件树缩进参考线的纯几何裁决（对位 VSCode vs/base/browser/ui/tree/abstractTree.ts
// 的 IndentGuidesRenderer，renderIndentGuides 默认 onHover）。
// 只算"该画哪几段、每段的纵向区间"，不碰 Qt UI：ExplorerTreeView 负责筛列、把 level
// 映射成像素 x 并落笔，test_file_explorer.cpp 直接验证这里的裁决，无需真渲染。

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

// twistie（展开箭头）纵向留空半径：连接段在箭头处断开，上下各留 9px。
// 实测 Qt6 windows style 箭头约 16px 高：7px 半径只有 14px 孔，仍会压到三角边缘
// （用户实测"还是与三角形重叠"），18px 孔才能完整让开。
inline constexpr int kExplorerIndentGuideTwistieGapHalf = 9;

// 裁决一行画哪些段。
// levels：本行要亮的缩进列（调用方按"列归属节点在悬停路径上"筛出，顺序不限），
//         每列画整行高——线因此贯通行块内的所有行（对位 VSCode 的连续观感）。
// connectingLevel >= 0：本行在悬停路径上且悬停行更深，从本行往子层引一条连接段，
//         在 twistie 处上下断开（"不遮挡折叠"的来源）。
inline std::vector<ExplorerIndentGuideSegment>
explorerGuideSegments(const std::vector<int> &levels, int connectingLevel, int rowHeight,
                      int twistieGapHalf = kExplorerIndentGuideTwistieGapHalf)
{
    std::vector<ExplorerIndentGuideSegment> segments;
    const int fullTop = 0;
    const int fullBottom = rowHeight - 1;
    for (int level : levels)
        segments.push_back({level, fullTop, fullBottom});

    if (connectingLevel >= 0)
    {
        const int center = rowHeight / 2;
        if (center - twistieGapHalf > fullTop)
            segments.push_back({connectingLevel, fullTop, center - twistieGapHalf});
        if (center + twistieGapHalf < fullBottom)
            segments.push_back({connectingLevel, center + twistieGapHalf, fullBottom});
    }
    return segments;
}

} // namespace nextpilot::plotscope::workbench::files
