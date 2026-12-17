#include "workbench/contrib/files/browser/views/explorerView.h"

#include "workbench/contrib/files/browser/explorerViewlet.h" // activeExplorerView / refreshTree / collapseAll
#include "workbench/contrib/files/browser/fileActions.h"     // NEW_FILE_COMMAND_ID / NEW_FOLDER_COMMAND_ID
#include "workbench/services/views/common/viewsService.h"    // IViewsService::openView

namespace nextpilot::plotscope::workbench::files {

std::vector<std::unique_ptr<base::IDisposable>>
registerExplorerViewActions(commands::CommandsRegistry &commands, IViewsService *viewsService, const QString &viewId)
{
    std::vector<std::unique_ptr<base::IDisposable>> registrations;

    // 对位 explorerView.ts:1113/1136：createFile/createFolderFromExplorer 的 run 就是转发
    // NEW_FILE/NEW_FOLDER 命令（基准 executeCommand），本仓对位 registerCommandAlias。
    registrations.push_back(commands.registerCommandAlias(QString::fromLatin1(CREATE_FILE_FROM_EXPLORER_COMMAND_ID),
                                                          QString::fromLatin1(NEW_FILE_COMMAND_ID)));
    registrations.push_back(commands.registerCommandAlias(QString::fromLatin1(CREATE_FOLDER_FROM_EXPLORER_COMMAND_ID),
                                                          QString::fromLatin1(NEW_FOLDER_COMMAND_ID)));

    // 对位 explorerView.ts:1159：run = openView + explorerService.refresh()。
    // 本仓 refresh = 重建 QFileSystemModel 根并按旧展开集恢复（explorerViewlet.refreshTree）。
    commands::ICommandHandler refresh = [viewsService, viewId](const instantiation::ServicesAccessor &,
                                                               const QVariantMap &) -> QVariant {
        if (viewsService && !viewId.isEmpty())
            (void)viewsService->openView(viewId);
        if (auto *view = activeExplorerView())
            view->refreshTree();
        return QVariant();
    };
    registrations.push_back(commands.registerCommand(QString::fromLatin1(REFRESH_EXPLORER_COMMAND_ID), refresh));

    // 对位 explorerView.ts:1187：run = view.collapseAll()。
    commands::ICommandHandler collapse = [](const instantiation::ServicesAccessor &, const QVariantMap &) -> QVariant {
        if (auto *view = activeExplorerView())
            view->collapseAll();
        return QVariant();
    };
    registrations.push_back(
        commands.registerCommand(QString::fromLatin1(COLLAPSE_EXPLORER_FOLDERS_COMMAND_ID), collapse));

    return registrations;
}

} // namespace nextpilot::plotscope::workbench::files
