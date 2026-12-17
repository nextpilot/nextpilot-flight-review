#pragma once

// 对位 VSCode src/vs/workbench/contrib/files/browser/views/explorerView.ts 的命令声明面。
//
// 本仓 Explorer 视图本体是 contrib/files/browser/explorerViewlet（Qt 承载），本文件承载
// 基准 explorerView.ts 里的视图标题条命令 id 与注册入口（字面量只留在本文件）：
//   workbench.files.action.createFileFromExplorer    explorerView.ts:1113
//   workbench.files.action.createFolderFromExplorer  explorerView.ts:1136
//   workbench.files.action.refreshFilesExplorer      explorerView.ts:1159
//   workbench.files.action.collapseExplorerFolders   explorerView.ts:1187

#include "base/common/lifecycle.h"
#include "platform/actions/common/actions.h"

#include <memory>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::workbench {
class IViewsService;
}

namespace nextpilot::plotscope::workbench::files {

constexpr const char *CREATE_FILE_FROM_EXPLORER_COMMAND_ID = "workbench.files.action.createFileFromExplorer";
constexpr const char *CREATE_FOLDER_FROM_EXPLORER_COMMAND_ID = "workbench.files.action.createFolderFromExplorer";
constexpr const char *REFRESH_EXPLORER_COMMAND_ID = "workbench.files.action.refreshFilesExplorer";
constexpr const char *COLLAPSE_EXPLORER_FOLDERS_COMMAND_ID = "workbench.files.action.collapseExplorerFolders";

// 注册视图标题条命令（对位 explorerView.ts:1113-1195 的 registerAction2/registerCommand）。
// views/viewId 供 refreshFilesExplorer 的 openView 使用（基准 run 先 openView 再 refresh）。
std::vector<std::unique_ptr<base::IDisposable>>
registerExplorerViewActions(commands::CommandsRegistry &commands, IViewsService *viewsService, const QString &viewId);

} // namespace nextpilot::plotscope::workbench::files
