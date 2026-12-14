---
name: w54-indent-guides-verify
description: W54 任务交接：文件树缩进参考线 onHover 对齐 VSCode。代码已在分支 feat/explorer-indent-guides-onhover 实现并推送（三个 commit），issue IL2LZ8 载明验收标准。接手人做实机悬停视觉验收（4 条标准），异常时调 explorerIndentGuides.h 几何参数并同步契约测试。触发词：W54、缩进参考线、导引线、indent guides、悬停、验收、IL2LZ8。
---

# W54 文件树缩进参考线 onHover —— 验收与收尾

需求与验收载体：issue **IL2LZ8**（https://gitee.com/nextpilot/nextpilot-advance-plotscope/issues/IL2LZ8）。
代码载体：分支 `feat/explorer-indent-guides-onhover`（已推送，基于 origin/main 47abb67b）。

## 现状

三个 commit 已完成实现与单测：

| commit   | 内容                                                                                            |
| -------- | ----------------------------------------------------------------------------------------------- |
| 2729676e | onHover 显隐（mouse tracking）/ 1px pen / twistie 断开                                          |
| 16868350 | 层级口径修复：explorerViewDepth 从 rootIndex 起算（隐藏根也 valid，老口径多算一层全线错位一列） |
| 9117454f | 贯通规则 + pen.setCosmetic(true) 1 物理像素 + twistie 孔 18px                                   |

改动文件：`src/minimal/workbench/contrib/files/browser/explorerIndentGuides.h`（新增，纯函数）、`explorerViewlet.cpp`（ExplorerTreeView）、`tests/test_file_explorer.cpp`（契约用例）。

已验证：offscreen 单测 153 断言全绿；Release 构建全绿（MSVC 14.41 / Qt 6.12.0）。

## 接手步骤

1. 按工作流（`ai-develop-workflow`）领取 issue IL2LZ8，从本分支继续或按其说明整合。
2. **实机悬停视觉验收**（本地未完成的部分），4 条标准见 issue：
   - 不悬停时全树无线；
   - 悬停顶层文件夹无线（根层不画）；
   - 悬停子项：祖先列亮线且贯通同块所有行（含兄弟行），离开即消；
   - 连接段在展开箭头处上下断开、箭头可点击；线宽 1 物理像素。
3. 异常时调 `explorerIndentGuides.h` 的几何参数（`kExplorerIndentGuideTwistieGapHalf` 等），同步改契约测试；对位基准 `vs/base/browser/ui/tree/abstractTree.ts` IndentGuidesRenderer（renderIndentGuides 默认 onHover）。
4. 走标准流程：rebase origin/main → 过 push 门禁 → PR（描述首行 `Closes #IL2LZ8`）→ 用户验收 → 合并后显式关 issue。

## 构建备案（Windows 本机，vcvars 被沙箱拦时）

configure 显式传 `-DCMAKE_C_COMPILER/-DCMAKE_CXX_COMPILER`(cl 全路径) `-DCMAKE_MT` `-DCMAKE_RC_COMPILER` `-DCMAKE_AR` `-DCMAKE_MAKE_PROGRAM`，并先 export INCLUDE/LIB。worktree `D:/nextpilot/nextpilot-flight-review/wt-indent-guides/build-local` 已配好，增量构建 `cmake --build build-local --target ps_test_file_explorer plotscope`，测试 `QT_QPA_PLATFORM=offscreen <build>/tests/ps_test_file_explorer.exe`。

注意：链接 `plotscope.exe` 前先确认没有残留 plotscope 进程占用文件（LNK1104）。
