#include "platform/extensionManagement/common/abstractExtensionManagementService.h"

namespace nextpilot::plotscope::workbench {

AbstractExtensionManagementService::AbstractExtensionManagementService(QObject *parent) : QObject(parent) {}

bool AbstractExtensionManagementService::hasPendingExtension(const QString &identifier) const
{
    return m_pendingExtensions.contains(identifier);
}

ILocalExtension AbstractExtensionManagementService::install(const QString &vsixDir, bool force, QString *error)
{
    if (vsixDir.trimmed().isEmpty())
    {
        if (error)
            *error = QStringLiteral("empty vsix path");
        return {};
    }
    // 对位基准 `install`：先把条目放进 installingExtensions，落地完成（成功或失败）后清掉。
    // 基准的键是 getInstallExtensionTaskKey（扩展标识 + profileLocation），要解包读 manifest 才拿到；
    // 本仓"解包"就是读目录里的 package.json，由子类在 installVSIX 内完成，故这里以 VSIX 目录
    // 路径作为重入键（同一路径并发安装即重入，与本仓无异步语义的承载一致）。
    if (hasPendingExtension(vsixDir))
    {
        if (error)
            *error = QStringLiteral("install already in progress");
        return {};
    }
    m_pendingExtensions.insert(vsixDir);

    const ILocalExtension installed = installVSIX(vsixDir, force, error);

    m_pendingExtensions.remove(vsixDir); // 对位基准 finally 分支的清理。

    if (installed.isValid())
        emit onDidInstallExtension(installed);
    return installed;
}

bool AbstractExtensionManagementService::uninstall(const QString &identifier, QString *error)
{
    // 对位基准 `uninstall`：先在 getInstalled 结果里取到目标条目（找不到即失败），
    // 再做 pending 检查，最后交子类删目录，成功才发事件。
    ILocalExtension target;
    const QList<ILocalExtension> installed = getInstalled();
    for (const ILocalExtension &candidate : installed)
    {
        if (candidate.identifier == identifier)
        {
            target = candidate;
            break;
        }
    }
    if (!target.isValid())
    {
        if (error)
            *error = QStringLiteral("extension '%1' is not installed").arg(identifier);
        return false;
    }
    if (hasPendingExtension(identifier))
    {
        if (error)
            *error = QStringLiteral("extension '%1' is being installed").arg(identifier);
        return false;
    }
    if (!uninstallExtension(identifier, error))
        return false;

    emit onDidUninstallExtension(target);
    return true;
}

} // namespace nextpilot::plotscope::workbench
