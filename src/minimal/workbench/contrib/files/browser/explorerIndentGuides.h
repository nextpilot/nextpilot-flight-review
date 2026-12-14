#pragma once

// 文件树缩进参考线的纯几何裁决（1:1 对位 VSCode vs/base/browser/ui/tree/abstractTree.ts
// 的 TreeRenderer::_renderIndentGuides —— 基准无独立 IndentGuidesRenderer 类，逻辑内嵌
// TreeRenderer；渲染开关 renderIndentGuides 默认 onHover）。
// 基准语义（本文件只承载几何裁决，颜色/显隐由 ExplorerTreeView 对位 CSS）：
// - 每行画 depth 条 guide（列 0..depth-1，行全高），归属节点 = 该行的深度 level 祖先；
// - guide 画在缩进列左缘（基准 .indent-guide 的 border-left），与列内 twistie 水平错开，
//   不做纵向断孔（基准靠 indent 容器宽度 -16px 预留 twistie，同为水平避让）；
// - hover 期间全树全部 guide 可见：active 链（focus/selection 产生）用
//   tree.indentGuidesStroke，其余用 tree.inactiveIndentGuidesStroke（active 色 40% alpha）；
// - 不悬停：全部隐藏（基准 CSS .monaco-list:hover 才置 opacity:1）。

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

// guide 归属节点：行在可见深度 level 的祖先。对位基准 _renderIndentGuides 从 node
// 沿 parent 链向上收集（每个 parent 一条 guide，画在该 parent 所在缩进列）。
// level ∈ [0, explorerViewDepth(index, rootIndex))；level 越界返回无效 index。
inline QModelIndex explorerGuideOwner(const QModelIndex &index, int level, const QModelIndex &rootIndex)
{
    const int depth = explorerViewDepth(index, rootIndex);
    if (level < 0 || level >= depth)
        return {};
    QModelIndex p = index;
    for (int d = depth; d > level && p.isValid(); --d)
        p = p.parent();
    return p;
}

} // namespace nextpilot::plotscope::workbench::files
