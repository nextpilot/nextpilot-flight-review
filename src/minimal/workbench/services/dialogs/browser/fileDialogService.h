#pragma once

// IFileDialogService 实现：common 层无 Widgets、headless 可测；GUI 由组合根注入原生渲染委托，
// 未注入走安全默认（取消）。pick*AndOpen 的打开动作由 openHandler 承担。

#include "platform/dialogs/common/dialogs.h"

#include <functional>

namespace nextpilot::plotscope::dialogs {

class FileDialogService final : public IFileDialogService
{
public:
    // 原生渲染委托（返回 URI，nullopt/空列表 = 用户取消）。
    using OpenHandler = std::function<QList<URI>(const IOpenDialogOptions &)>;
    using SaveHandler = std::function<std::optional<URI>(const ISaveDialogOptions &)>;
    using SaveConfirmHandler = std::function<ConfirmResult(const QList<std::variant<QString, URI>> &)>;
    // pick*AndOpen 的"打开"动作：入参为选中 URI 列表。
    using OpenFilesHandler = std::function<void(const QList<URI> &)>;

    void setOpenHandler(OpenHandler handler) { m_openHandler = std::move(handler); }
    void setSaveHandler(SaveHandler handler) { m_saveHandler = std::move(handler); }
    void setSaveConfirmHandler(SaveConfirmHandler handler) { m_saveConfirmHandler = std::move(handler); }
    void setOpenFilesHandler(OpenFilesHandler handler) { m_openFilesHandler = std::move(handler); }

    URI defaultFilePath(const std::optional<QString> &schemeFilter = std::nullopt) override;
    URI defaultFolderPath(const std::optional<QString> &schemeFilter = std::nullopt) override;
    URI defaultWorkspacePath(const std::optional<QString> &schemeFilter = std::nullopt) override;

    void pickFileFolderAndOpen(const IPickAndOpenOptions &options) override;
    void pickFileAndOpen(const IPickAndOpenOptions &options) override;
    void pickFolderAndOpen(const IPickAndOpenOptions &options) override;
    void pickWorkspaceAndOpen(const IPickAndOpenOptions &options) override;

    std::optional<URI> pickFileToSave(const URI &defaultUri, const QStringList &availableFileSystems = {}) override;

    URI preferredHome(const std::optional<QString> &schemeFilter = std::nullopt) override;

    std::optional<URI> showSaveDialog(const ISaveDialogOptions &options) override;
    ConfirmResult showSaveConfirm(const QList<std::variant<QString, URI>> &fileNamesOrResources) override;
    QList<URI> showOpenDialog(const IOpenDialogOptions &options) override;

private:
    // pick* 公共：构造打开选项 → showOpenDialog → 调 openFilesHandler。
    void pickAndOpen(const IPickAndOpenOptions &options, bool files, bool folders, bool many);

    OpenHandler m_openHandler;
    SaveHandler m_saveHandler;
    SaveConfirmHandler m_saveConfirmHandler;
    OpenFilesHandler m_openFilesHandler;
};

} // namespace nextpilot::plotscope::dialogs
