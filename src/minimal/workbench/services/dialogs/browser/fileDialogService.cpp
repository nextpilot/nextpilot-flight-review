#include "workbench/services/dialogs/browser/fileDialogService.h"

#include <QDir>
#include <QStandardPaths>

namespace nextpilot::plotscope::dialogs {

namespace {
// 默认路径回落用户主目录（本仓只有 file: scheme）。
URI homeUri()
{
    const QString home = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    return URI::file(home.isEmpty() ? QStringLiteral("/") : home);
}
} // namespace

URI FileDialogService::defaultFilePath(const std::optional<QString> &) { return homeUri(); }

URI FileDialogService::defaultFolderPath(const std::optional<QString> &) { return homeUri(); }

URI FileDialogService::defaultWorkspacePath(const std::optional<QString> &) { return homeUri(); }

URI FileDialogService::preferredHome(const std::optional<QString> &) { return homeUri(); }

std::optional<URI> FileDialogService::pickFileToSave(const URI &defaultUri, const QStringList &)
{
    ISaveDialogOptions options;
    options.defaultUri = defaultUri;
    return showSaveDialog(options);
}

void FileDialogService::pickAndOpen(const IPickAndOpenOptions &options, bool files, bool folders, bool many)
{
    IOpenDialogOptions openOptions;
    openOptions.defaultUri = options.defaultUri;
    openOptions.canSelectFiles = files;
    openOptions.canSelectFolders = folders;
    openOptions.canSelectMany = many;
    const QList<URI> picked = showOpenDialog(openOptions);
    if (!picked.isEmpty() && m_openFilesHandler)
        m_openFilesHandler(picked);
}

void FileDialogService::pickFileFolderAndOpen(const IPickAndOpenOptions &options)
{
    pickAndOpen(options, true, true, false);
}

void FileDialogService::pickFileAndOpen(const IPickAndOpenOptions &options)
{
    pickAndOpen(options, true, false, false);
}

void FileDialogService::pickFolderAndOpen(const IPickAndOpenOptions &options)
{
    pickAndOpen(options, false, true, false);
}

void FileDialogService::pickWorkspaceAndOpen(const IPickAndOpenOptions &options)
{
    pickAndOpen(options, false, true, false);
}

std::optional<URI> FileDialogService::showSaveDialog(const ISaveDialogOptions &options)
{
    if (m_saveHandler)
        return m_saveHandler(options);
    return std::nullopt; // headless：用户取消
}

ConfirmResult FileDialogService::showSaveConfirm(const QList<std::variant<QString, URI>> &fileNamesOrResources)
{
    if (m_saveConfirmHandler)
        return m_saveConfirmHandler(fileNamesOrResources);
    return ConfirmResult::CANCEL; // headless 安全默认
}

QList<URI> FileDialogService::showOpenDialog(const IOpenDialogOptions &options)
{
    if (m_openHandler)
        return m_openHandler(options);
    return {}; // headless：用户取消
}

} // namespace nextpilot::plotscope::dialogs
