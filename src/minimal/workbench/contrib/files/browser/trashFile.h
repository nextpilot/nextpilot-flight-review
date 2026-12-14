// trashFile.h —— 对位 VSCode 删除路径：基准 fileCommands.ts 的 deleteFile 默认走
// trash（files.enableTrash 默认 true），移入系统回收站；只有 Shift+Delete / 永久删除才真删。

#pragma once

#include <QString>

namespace nextpilot::plotscope::workbench::files {

// 系统回收站能力是否可用（Linux: gio trash；Windows: SHFileOperation；macOS: ~/.Trash）。
bool trashAvailable();

// 把路径移入系统回收站；失败返回 false（调用方降级为永久删除并确认）。
bool moveToTrash(const QString &path);

} // namespace nextpilot::plotscope::workbench::files
