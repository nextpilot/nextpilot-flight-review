#pragma once

// 对位 VSCode `vs/platform/extensionManagement/node/extensionManagementService.ts`
// （1.148.0 / 661626d0）：基准的具体子类
// `ExtensionManagementService extends AbstractExtensionManagementService`，负责把 VSIX
// 落到磁盘、扫已安装、删已安装这条 IO 路径。C++ 承载同步返回（基准 Promise<T>）。
//
// 为什么只有"本地 VSIX"这条入口：本仓扩展是 native/declarative（package.json + C++ 动态库），
// 无 JS 扩展宿主，`IExtensionGalleryService`（远程 marketplace 下载 JS 扩展）对位物不存在
// 且装了也用不了。故 install/update 只走本地 VSIX（本仓 VSIX = 含 package.json 的扩展目录），
// 与基准 `installVSIX`（common/extensionManagementCLI.ts:263）同一条路径——不是空壳，是基准
// install 两条路径中本仓可落地的那条。
//
// 合法例外登记见 docs/design/vscode-alignment.md §3.1（本地 VSIX 承载 + 无 gallery）。

#include "platform/extensionManagement/common/abstractExtensionManagementService.h"
#include "workbench/services/extensions/common/extensions.h"

#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workbench {

// 对位基准 `ExtensionManagementService extends AbstractExtensionManagementService`。
class ExtensionManagementService : public AbstractExtensionManagementService
{
public:
    explicit ExtensionManagementService(QString extensionsRoot, QObject *parent = nullptr);

    // 对位 getInstalled(ExtensionType, profileLocation?)：扫 root 下已安装扩展。
    QList<ILocalExtension> getInstalled() const override;

    // 对位 getManifest(vsix: URI)：读 VSIX 目录的 package.json → 候选；非法返回 false。
    bool getManifest(const QString &vsixDir, NativeExtensionCandidate *out) const;

    // 对位 locateExtension 的数据源：某 id 的安装路径（未安装返回空）。
    QString locate(const QString &identifier) const;

    const QString &extensionsRoot() const { return m_root; }

protected:
    // 对位 installVSIX(vsix, options)：把通过校验的 VSIX 目录安装到 root/<id>。
    // 同名已安装且非 force → 失败（-1 语义由调用方转退出码）。
    ILocalExtension installVSIX(const QString &vsixDir, bool force, QString *error) override;

    // 对位 uninstallExtension(extension, options)：删除已安装扩展目录。
    bool uninstallExtension(const QString &identifier, QString *error) override;

private:
    QString m_root;
};

} // namespace nextpilot::plotscope::workbench
