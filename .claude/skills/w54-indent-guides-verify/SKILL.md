---
name: w54-indent-guides-verify
description: W54 任务交接：文件树缩进参考线 onHover 1:1 对齐 VSCode TreeRenderer。已按基准原文重写（只亮悬停链 → 全树双色 guide、纵向断孔 → 列左缘水平避让），用户实测后终版改为与三角形同列 + 从三角形下缘起画，offscreen 截图像素级验证通过。触发词：W54、缩进参考线、导引线、indent guides、悬停、验收、IL2LZ8。
---

# W54 文件树缩进参考线 onHover —— 已按基准重写，验证与收尾记录

需求与验收载体：issue **IL2LZ8**（<https://gitee.com/nextpilot/nextpilot-advance-plotscope/issues/IL2LZ8>）。
代码载体：分支 `feat/explorer-indent-guides-onhover`。

## 重要更正（接手人必读）

前三版实现（2729676e/16868350/9117454f）**语义偏离基准**：只亮悬停链几列 + 连接段纵向断孔。
对照 `vs/base/browser/ui/tree/abstractTree.ts` **原文**核对后已重写：

| 基准（abstractTree.ts + CSS）                                                              | 重写后本仓                                                                                                                                                     |
| ------------------------------------------------------------------------------------------ | -------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `_renderIndentGuides`：每行沿 parent 链每层一个 guide，行全高                              | 每行画 depth 条 guide，归属 `explorerGuideOwner` 纯函数                                                                                                        |
| `_onDidChangeActiveNodes`：active 集 = focus/selection 展开项自身或其父，**与 hover 无关** | `isActiveGuideNode` 同规则，selection/current/expand 变化全视口重绘                                                                                            |
| CSS `:hover` 整树开关：hover 时**全树所有 guide** opacity:1（inactive 色），离开全隐       | viewport 事件过滤器收 Enter/Leave（QAbstractScrollArea 不转发到 view 本体）                                                                                    |
| guide 画列左缘（.indent-guide border-left），indent 容器 -16px 水平避让 twistie            | 第四版（用户实测拍板）：guide 落笔**缩进列中心**（与三角形同列）；本行 twistie 层（level==depth-1 且有子）从三角形**下缘**起画（不与图标重叠），其余层整行贯通 |
| 双色：active `tree.indentGuidesStroke` / inactive `transparent(active,0.4)`                | 新登记 token `tree.inactiveIndentGuidesStroke`（#a9a9a966/#58585866)                                                                                           |

用户四条实测反馈的最终口径：长度不够 = 只亮悬停链（基准是全树）；与三角形重贴 → 终版同列但纵向让位（三角形下缘起画）；
不够细 = cosmetic 1 物理像素（保留）；竖线位置不对（应在三角形下边开始）→ 列中心 + 纵向下缘起点。

## 已验证

- 全量 ctest **237/237**（契约用例改为 explorerViewDepth/explorerGuideOwner 判定）
- offscreen 截图像素级验证（`PS_W54_SHOT_DIR` 门控探针 `explorer indentGuides hover screenshots`）：
  - 不悬停/离开：零竖线
  - 悬停：全树 depth≥1 行全部 guide；depth-0 行无线；块内贯通（如 User 块 161..249 连续）
  - 选中已展开 B：其列高亮 #a9a9a9 精确 1 列，其余 inactive 浅色
- clang-format 23.1.5 干净；preflightcheck HEAD/push 口径 FAIL=0

## 异常处置

- 几何参数只有 `indentation()` 参与，无魔法数可调；视觉异常先怀疑**行深度口径**（explorerViewDepth）
  与**越界 level**（explorerGuideOwner 返回无效 index 即不画）。
- 悬停不显示：查 viewport 事件过滤器是否仍挂（构造函数 installEventFilter）。
- 颜色不区分：查 `tree.inactiveIndentGuidesStroke` token 登记（miscColors.cpp）。

## 构建备案（Windows 本机，vcvars 被沙箱拦时）

configure 显式传 `-DCMAKE_C_COMPILER/-DCMAKE_CXX_COMPILER`(cl 全路径) `-DCMAKE_MT` `-DCMAKE_RC_COMPILER` `-DCMAKE_AR` `-DCMAKE_MAKE_PROGRAM`，并先 export INCLUDE/LIB。
注意：**先删旧 build-local 再构建**（IL2K1T 虚表槽位错位教训；!495 已修 ccache MSVC 依赖，但旧产物目录仍须重建）。
链接 `plotscope.exe` 前确认无残留进程占用（LNK1104）。
