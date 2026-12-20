---
name: indent-guides-verify
description: 文件树缩进参考线（indent guides）的 onHover 行为验收与异常处置：缩进列中心落笔、活动链双色、viewport 事件过滤器、offscreen 截图像素级验证。触发词：缩进参考线、导引线、indent guides、悬停、验收。
---

# 文件树缩进参考线 onHover —— 验收与异常处置

代码载体：`src/minimal/workbench/contrib/files/`（树渲染，深度与归属由 `explorerViewDepth` / `explorerGuideOwner` 纯函数求值）。

## 基准口径

| 基准（`vs/base/browser/ui/tree/abstractTree.ts` + CSS）                                | 本仓                                                                                                               |
| -------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------ |
| `_renderIndentGuides`：每行沿 parent 链每层一个 guide，行全高                          | 每行画 depth 条 guide，归属由 `explorerGuideOwner` 求值                                                            |
| `_onDidChangeActiveNodes`：active 集 = focus/selection 展开项自身或其父，与 hover 无关 | `isActiveGuideNode` 同规则，selection/current/expand 变化全视口重绘                                                |
| CSS `:hover` 整树开关：hover 时全树所有 guide opacity 1（inactive 色），离开全隐       | viewport 事件过滤器收 Enter/Leave（`QAbstractScrollArea` 不把事件转发到 view 本体）                                |
| guide 画列左缘（`.indent-guide` border-left），indent 容器 -16px 水平避让 twistie      | guide 落笔缩进列中心（与三角形同列）；本行 twistie 层（`level == depth-1` 且有子）从三角形下缘起画，其余层整行贯通 |
| 双色：active `tree.indentGuidesStroke` / inactive `transparent(active, 0.4)`           | 另登记 token `tree.inactiveIndentGuidesStroke`（#a9a9a966 / #58585866）                                            |

## 已验证

- 全量 ctest 通过（契约用例按 `explorerViewDepth` / `explorerGuideOwner` 判定）
- offscreen 截图像素级验证（`PS_EXPLORER_GUIDE_SHOT_DIR` 门控探针 `explorer indentGuides hover screenshots`）：
  - 不悬停 / 离开：零竖线
  - 悬停：全树 depth ≥ 1 的行全部有 guide；depth 0 行无线；块内纵向贯通
  - 选中已展开项：该列高亮 #a9a9a9 精确 1 列，其余为 inactive 浅色
- clang-format 23.1.5 干净；`psc check --stage push` FAIL=0

## 异常处置

- 几何参数只有 `indentation()` 参与，没有可调魔法数；视觉异常先查行深度口径（`explorerViewDepth`）与越界 level（`explorerGuideOwner` 返回无效 index 即不画）。
- 悬停不显示：查 viewport 事件过滤器是否仍挂（构造函数 `installEventFilter`）。
- 颜色不区分：查 `tree.inactiveIndentGuidesStroke` token 登记（`miscColors.cpp`）。

## 构建备案（Windows 本机，vcvars 被沙箱拦时）

configure 显式传 `-DCMAKE_C_COMPILER` / `-DCMAKE_CXX_COMPILER`（cl 全路径）、`-DCMAKE_MT`、`-DCMAKE_RC_COMPILER`、`-DCMAKE_AR`、`-DCMAKE_MAKE_PROGRAM`，并先 export INCLUDE / LIB。

先删旧 build-local 再构建（ccache 下陈旧产物会撞虚表槽位错位）。链接 `plotscope.exe` 前确认无残留进程占用（LNK1104）。
