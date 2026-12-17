#pragma once

// 对位 VSCode src/vs/workbench/contrib/files/browser/fileConstants.ts。
//
// 本仓先承载与本仓已落地能力对应的子集（基准常量名逐字沿用）：
//   OPEN_TO_SIDE_COMMAND_ID        fileConstants.ts:11
//   OPEN_WITH_EXPLORER_COMMAND_ID  fileConstants.ts:12
// 其余常量（save/saveAs/compare 系）随对应命令落地补齐。

namespace nextpilot::plotscope::workbench::files {

// 对位 fileConstants.ts:11 `export const OPEN_TO_SIDE_COMMAND_ID`。
constexpr const char *OPEN_TO_SIDE_COMMAND_ID = "explorer.openToSide";

// 对位 fileConstants.ts:12 `export const OPEN_WITH_EXPLORER_COMMAND_ID`。
constexpr const char *OPEN_WITH_EXPLORER_COMMAND_ID = "explorer.openWith";

} // namespace nextpilot::plotscope::workbench::files
