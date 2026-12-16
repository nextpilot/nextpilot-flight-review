#include "platform/extensionManagement/common/extensionManagementCLI.h"

#include "platform/extensionManagement/common/abstractExtensionManagementService.h"
#include "platform/extensionManagement/common/extensionsScannerService.h"

#include <cstdio>

namespace nextpilot::plotscope::workbench {

namespace {

// 对位基准 `gt(version, other)`（semver/semver.ts）：严格 MAJOR.MINOR.PATCH 比较。
// 本仓 scanner 只接受严格三段数字 SemVer，故这里按数值逐段比较即可。
bool versionGreater(const QString &a, const QString &b)
{
    const QStringList pa = a.split(QLatin1Char('.'));
    const QStringList pb = b.split(QLatin1Char('.'));
    for (int i = 0; i < 3 && i < pa.size() && i < pb.size(); ++i)
    {
        const int va = pa.at(i).toInt();
        const int vb = pb.at(i).toInt();
        if (va != vb)
            return va > vb;
    }
    return false;
}

} // namespace

// 对位基准 listExtensions(showVersions, category?)：本仓以扫描根为输入（承载差异），
// showVersions 控制是否输出 version 段，category 预留给按类别过滤（当前扩展无 category 元数据）。
int ExtensionManagementCLI::listExtensions(const QString &root, bool showVersions, const QString &category)
{
    (void)category; // 本仓扩展 manifest 暂无 category 元数据，过滤为空操作（非丢弃语义）。
    const NativeScanReport report = scanNativeExtensions(root);
    for (const QString &dir : report.scannedDirs)
        std::printf("scanned %s\n", qPrintable(dir));
    for (const ParseIssue &issue : report.issues)
        std::printf("issue %s: %s\n", qPrintable(issue.keyPath), qPrintable(issue.message));
    // 对位基准 showVersions：为真时输出 version= 段；为假时省略（基准 listExtensions 行为）。
    for (const NativeExtensionCandidate &cand : report.candidates)
    {
        const QString ver = showVersions ? QStringLiteral(" version=%1").arg(cand.version) : QString();
        if (!cand.hasNative)
        {
            std::printf("extension %s%s kind=declarative\n", qPrintable(cand.identifier), qPrintable(ver));
            continue;
        }
        // 加载结果即为"能不能用"判据：role 全匹配且 probe 通过才打 role-ok。
        const NativeLoadResult loaded = loadNativeProvider(cand.mainFilePath, cand.native.providers);
        if (loaded.error.isEmpty())
        {
            for (const NativeProvider &p : loaded.providers)
                std::printf("extension %s%s kind=native provider=%s role-ok\n", qPrintable(cand.identifier),
                            qPrintable(ver), qPrintable(p.providerId));
        }
        else
        {
            std::printf("extension %s%s kind=native load-error: %s\n", qPrintable(cand.identifier), qPrintable(ver),
                        qPrintable(loaded.error));
        }
    }
    std::printf("extensions: %d candidates: %d issues: %d\n", static_cast<int>(report.scannedDirs.size()),
                static_cast<int>(report.candidates.size()), static_cast<int>(report.issues.size()));
    return 0;
}

// 对位基准 installExtensions：逐 VSIX 安装；失败记入 failed 汇总（基准最后抛
// "Failed Installing Extensions: ..."，本仓以非零退出码承载）。
int ExtensionManagementCLI::installExtensions(AbstractExtensionManagementService &service, const QStringList &vsixPaths,
                                              bool force)
{
    QStringList failed;
    for (const QString &vsix : vsixPaths)
    {
        QString error;
        const ILocalExtension installed = service.install(vsix, force, &error);
        if (!installed.isValid())
        {
            std::printf("error %s: %s\n", qPrintable(vsix), qPrintable(error));
            failed.append(vsix);
        }
        else
        {
            std::printf("Extension '%s' was successfully installed.\n", qPrintable(installed.location));
        }
    }
    if (!failed.isEmpty())
    {
        std::printf("Failed Installing Extensions: %s\n", qPrintable(failed.join(QStringLiteral(", "))));
        return 1;
    }
    return 0;
}

// 对位基准 updateExtensions：对每个已安装扩展，在 sources 中找同 id 且版本更高的 VSIX，
// 满足 semver.gt 才覆盖安装（对位基准 extensionsToUpdate 过滤）。
int ExtensionManagementCLI::updateExtensions(AbstractExtensionManagementService &service,
                                             const QStringList &vsixSources)
{
    const QList<ILocalExtension> installed = service.getInstalled();
    int updated = 0;
    for (const ILocalExtension &local : installed)
    {
        for (const QString &source : vsixSources)
        {
            NativeExtensionCandidate cand;
            if (!scanNativeExtensionManifest(source, &cand) || cand.identifier != local.identifier)
                continue;
            if (!versionGreater(cand.version, local.version))
                continue; // 对位基准 semver.gt：只有更高版本才升级。
            QString error;
            const ILocalExtension updatedExtension = service.install(source, /*force=*/true, &error);
            if (!updatedExtension.isValid())
            {
                std::printf("error %s: %s\n", qPrintable(source), qPrintable(error));
            }
            else
            {
                std::printf("Extension '%s' was successfully updated to %s.\n", qPrintable(local.identifier),
                            qPrintable(cand.version));
                ++updated;
            }
            break;
        }
    }
    if (updated == 0)
        std::printf("No extension to update\n"); // 对位基准 updateExtensionsNoExtensions。
    return 0;
}

// 对位基准 uninstallExtensions：按 id 删除；未安装报错，非 force 的内置扩展拒删（本仓
// VSIX 安装的扩展一律非内置，故 force 只影响提示，不改变删除决策）。
int ExtensionManagementCLI::uninstallExtensions(AbstractExtensionManagementService &service, const QStringList &ids,
                                                bool force)
{
    (void)force; // 本仓 VSIX 安装扩展无 isBuiltin 标记，force 语义对位但不改变结果。
    int failed = 0;
    for (const QString &id : ids)
    {
        QString error;
        if (!service.uninstall(id, &error))
        {
            std::printf("error %s: %s\n", qPrintable(id), qPrintable(error));
            ++failed;
        }
        else
        {
            std::printf("Extension '%s' was successfully uninstalled!\n", qPrintable(id));
        }
    }
    return failed == 0 ? 0 : 1;
}

// 对位基准 locateExtension：打印每个 id 的安装路径（本仓无 URI scheme，location 即 fsPath）。
int ExtensionManagementCLI::locateExtension(AbstractExtensionManagementService &service, const QStringList &ids)
{
    const QList<ILocalExtension> installed = service.getInstalled();
    for (const QString &id : ids)
    {
        for (const ILocalExtension &local : installed)
        {
            if (local.identifier == id)
            {
                std::printf("%s\n", qPrintable(local.location));
                break;
            }
        }
    }
    return 0;
}

} // namespace nextpilot::plotscope::workbench
