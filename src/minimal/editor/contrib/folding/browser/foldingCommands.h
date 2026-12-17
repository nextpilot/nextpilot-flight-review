#pragma once

// foldingCommands.h —— 历史分文件（基准 folding.ts 的 EditorAction 命令面）。
//
// 一比一收敛：基准单一 `folding.ts` 的 29 个具名契约（RangeProvider/FoldingAction/
// 20 个折叠动作类等）已全部落到对位主干 `folding.h`（同名 .ts 对位），本头仅保留
// 兼容 include，供既有 include 点与 CMake 头文件列表通过；不再承载任何独立声明。
// 实现位于 folding.cpp / foldingCommands.cpp（对位 folding.ts 的同名主干 .cpp）。

#include "editor/contrib/folding/browser/folding.h"
