#pragma once

// 对位 VSCode `vs/platform/extensionManagement/common/abstractExtensionManagementService.ts`
// （1.148.0 / 661626d0）。基准把 `IExtensionManagementService`（extensionManagement.ts:632）
// 的实现骨架收在这一个抽象基类里：pending 已安装队列、install / update / uninstall 的编排、
// 安装与卸载事件；具体的"把 VSIX 落到磁盘"留给子类（基准侧子类是
// `electron-main/extensionManagementService.ts` 的 `ExtensionManagementService`）。
//
// 本仓对位方式：
// - 抽象骨架原样落地（pendingExtensions、install/uninstall 编排、两个事件）。
// - 子类 `LocalExtensionManagementService` 承载"本地 VSIX 目录复制"这条落地路径，
//   对位基准子类 `ExtensionManagementService`。
// - 未对位的基准成员及其客观理由（不是历史债，是本仓无对位物）：
//   1. `installFromGallery` / `updateFromGallery` / `IExtensionGalleryService`：本仓无远程
//      marketplace，扩展是 native/declarative（package.json + C++ 动态库），无 JS 宿主。
//   2. `IExtensionSignatureVerificationService`：本仓 VSIX 来源是本地目录，无签名链。
//   3. profile / `IUserDataProfileService`：本仓单 profile，`getInstalled` 无 profileLocation 参数。
//   4. `IExtensionManifestPropertiesService` / `IExtensionsScannerService`：本仓 manifest 校验
//      由 `scanNativeExtensions`（native extension scanner）承载，注册表在
//      `workbench/services/extensions/common/extensions.h`。

#include <QList>
#include <QObject>
#include <QSet>
#include <QString>

namespace nextpilot::plotscope::workbench {

// 对位基准 `ILocalExtension`（extensionManagement.ts）：已安装扩展的身份 + 落盘位置。
// 本仓无 URI scheme，`location` 直接是目录绝对路径（对位基准 `location.fsPath`）。
struct ILocalExtension
{
    QString identifier;     // 扩展 id（package.json 的 id）
    QString version;        // manifest.version
    QString location;       // 安装目录绝对路径
    bool isBuiltin = false; // 内置 contribution 提供的扩展一律 true，VSIX 安装的为 false

    // 对位基准"返回 undefined 表示失败"的 C++ 承载：空 identity 即无效。
    bool isValid() const { return !identifier.isEmpty() && !location.isEmpty(); }
};

// 对位基准 `PendingExtension`（abstractExtensionManagementService.ts）：安装进行中的条目。
struct PendingExtension
{
    QString identifier; // VSIX manifest 解析出的扩展 id（安装前即可知）
    QString version;    // manifest.version
};

// 对位基准 `AbstractExtensionManagementService extends Disposable
// implements IExtensionManagementService`。
class AbstractExtensionManagementService : public QObject
{
    Q_OBJECT

public:
    explicit AbstractExtensionManagementService(QObject *parent = nullptr);

    // 对位 `getInstalled(type?, profileLocation?)`：只返回通过 manifest 校验的已安装扩展。
    virtual QList<ILocalExtension> getInstalled() const = 0;

    // 对位 `install(vsix: URI, options?)` 的编排骨架：登记 pending → 交给子类落地 → 发事件。
    // 失败返回无效 `ILocalExtension`（对位基准 reject / undefined）；`error` 带走原因文案。
    ILocalExtension install(const QString &vsixDir, bool force, QString *error = nullptr);

    // 对位 `uninstall(extension, options?)` 的编排骨架：子类落地删目录 → 发事件。
    bool uninstall(const QString &identifier, QString *error = nullptr);

signals:
    // 对位 `onDidInstallExtension` / `onDidUninstallExtension`。
    void onDidInstallExtension(const nextpilot::plotscope::workbench::ILocalExtension &extension);
    void onDidUninstallExtension(const nextpilot::plotscope::workbench::ILocalExtension &extension);

protected:
    // 对位 `installVSIX(vsix, options)`：子类决定 VSIX 的落地方式（本仓 = 目录复制）。
    virtual ILocalExtension installVSIX(const QString &vsixDir, bool force, QString *error) = 0;

    // 对位 `uninstallExtension(extension, options)`：子类决定删除方式。
    virtual bool uninstallExtension(const QString &identifier, QString *error) = 0;

    // 对位 `pendingExtension` 的查询：同一 id 正在安装时拒绝重入。
    bool hasPendingExtension(const QString &identifier) const;

private:
    // 对位 `protected readonly pendingExtensions = new Set<PendingExtension>()`。
    QSet<QString> m_pendingExtensions;
};

} // namespace nextpilot::plotscope::workbench
