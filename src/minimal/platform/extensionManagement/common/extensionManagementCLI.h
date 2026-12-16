#pragma once

// 扩展管理命令行，对位 VSCode `src/vs/platform/extensionManagement/common/extensionManagementCLI.ts`
// 的 `ExtensionManagementCLI`（`--list-extensions` / `--install-extension` / `--uninstall-extension`
// / `--update-extensions` / `--locate-extension` 的判据输出）。
//
// 位置说明：基准把该类放 common，构造时注入 `IExtensionManagementService`，具体实现由
// 各自入口（electron-main / server）提供。本仓同一口径：本层只声明与打印，落地实现由
// 入口侧构造 `ExtensionManagementService`（node 子类）后传入，common 不引用 node。
//
// 契约对位（基准公开方法，方法名 1:1）：
//   listExtensions      → listExtensions(root, showVersions, category)
//   installExtensions   → installExtensions(service, vsixPaths, force)
//   updateExtensions    → updateExtensions(service, vsixSources)
//   uninstallExtensions → uninstallExtensions(service, ids, force)
//   locateExtension     → locateExtension(service, ids)
// C++ 承载差异：基准返回 Promise<void>，本仓同步返回 int 退出码（0=成功，非 0=失败）；
// install/update 只走本地 VSIX（本仓 VSIX = 含 package.json 的扩展目录），无远程 gallery
// （本仓无 JS 扩展宿主，下载 JS 扩展无用，登记）。
// listExtensions 仍收扫描根（基准从服务取已安装列表）：它输出的是「扫描+校验+加载」全量报告，
// 比已安装列表多出被拒绝的 issue 与 provider 装配结果，属诊断用承载差异。

#include "base/common/uri.h"
#include "platform/extensionManagement/common/abstractExtensionManagementService.h"

#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workbench {

class AbstractExtensionManagementService;

// 对位基准 extensionManagementCLI.ts:23 InstallVSIXInfo = { vsix: URI; installOptions: InstallOptions }。
struct InstallVSIXInfo
{
    foundation::URI vsix;
    InstallOptions installOptions;
};

// 对位基准 extensionManagementCLI.ts:24 InstallGalleryExtensionInfo
// = { id: string; version?: string; installOptions: InstallOptions }。
struct InstallGalleryExtensionInfo
{
    QString id;
    std::optional<QString> version;
    InstallOptions installOptions;
};

class ExtensionManagementCLI
{
public:
    // 对位基准 listExtensions(showVersions, category?, profileLocation?)：
    // 扫描/校验/加载结果逐行打印，供 CI 断言。返回 int 退出码承载 Promise<void>。
    // 单条 manifest 校验失败只影响该扩展（记 issue 并跳过），不中断整体输出。
    static int listExtensions(const QString &root, bool showVersions = false, const QString &category = QString());

    // 对位基准 installExtensions(extensions, builtinExtensions, installOptions, force)：
    // 从本地 VSIX 目录安装。vsixPaths 为待装目录；force 覆盖同名已安装。
    static int installExtensions(AbstractExtensionManagementService &service, const QStringList &vsixPaths,
                                 bool force = false);

    // 对位基准 updateExtensions(profileLocation?)：把已安装扩展按本地同名 VSIX 候选升级
    // （仅当 VSIX 版本严格大于已装版本，对位基准 semver.gt）。sources 为 VSIX 目录列表。
    static int updateExtensions(AbstractExtensionManagementService &service, const QStringList &vsixSources);

    // 对位基准 uninstallExtensions(extensions, force, profileLocation?)：按 id 删除已安装扩展。
    static int uninstallExtensions(AbstractExtensionManagementService &service, const QStringList &ids,
                                   bool force = false);

    // 对位基准 locateExtension(extensions)：打印每个 id 的安装路径（未安装不输出）。
    static int locateExtension(AbstractExtensionManagementService &service, const QStringList &ids);
};

} // namespace nextpilot::plotscope::workbench
