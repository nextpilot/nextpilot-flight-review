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

#include "base/common/uri.h"

#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QVariant>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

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

// === 以下逐项对位 abstractExtensionManagementService.ts 的具名契约 ===
// 依赖的 gallery/product/manifest 类型本仓尚未建模，用 QVariant/前向声明承载其字段位置；
// 字段/方法名逐项对齐基准，Promise<T> 用 std::function 回调承载（C++ 语言差异）。

// 对位基准 extensionManagement.ts:392 InstallOperation（const enum）。
enum class InstallOperation
{
    Install = 1,
    Update = 2,
    Reinstall = 3,
    Download = 4,
    InstallVSIX = 5
};

// 对位基准 extensionManagement.ts:592 InstallOptions（本仓最小字段面 + context）。
struct InstallOptions
{
    std::optional<bool> isBuiltin;
    std::optional<bool> isWorkspaceScoped;
    std::optional<bool> isMachineScoped;
    std::optional<bool> isApplicationScoped;
    std::optional<bool> pinned;
    std::optional<bool> donotIncludePackAndDependencies;
    std::optional<bool> installGivenVersion;
    std::optional<bool> preRelease;
    std::optional<bool> installPreReleaseVersion;
    std::optional<bool> donotVerifySignature;
    std::optional<InstallOperation> operation;
    std::optional<foundation::URI> profileLocation;
    std::optional<bool> keepExisting;
    std::optional<bool> downloadExtensionsLocally;
    QVariant context;
};

// 对位基准 extensionManagement.ts:614 UninstallOptions。
struct UninstallOptions
{
    std::optional<foundation::URI> profileLocation;
    std::optional<bool> donotIncludePack;
    std::optional<bool> donotCheckDependents;
    std::optional<bool> versionOnly;
    std::optional<bool> remove;
};

// 对位基准 abstractExtensionManagementService.ts:36 InstallableExtension。
struct InstallableExtension
{
    QVariant manifest;  // IExtensionManifest（本仓未建模）
    QVariant extension; // IGalleryExtension | URI
    InstallOptions options;
};

// 对位基准 abstractExtensionManagementService.ts:38 InstallExtensionTaskOptions。
struct InstallExtensionTaskOptions : InstallOptions
{
    foundation::URI profileLocation;
    QVariant productVersion; // IProductVersion（本仓未建模）
};

// 对位基准 abstractExtensionManagementService.ts:39 IInstallExtensionTask。
struct IInstallExtensionTask
{
    virtual ~IInstallExtensionTask() = default;
    QVariant manifest;  // IExtensionManifest
    QString identifier; // IExtensionIdentifier.id
    QVariant source;    // IGalleryExtension | URI
    InstallOperation operation = InstallOperation::Install;
    InstallExtensionTaskOptions options;
    std::optional<int> verificationStatus; // ExtensionSignatureVerificationCode
    virtual void run(std::function<void(ILocalExtension)> done, std::function<void(QString)> fail = {}) = 0;
    virtual void waitUntilTaskIsFinished(std::function<void(ILocalExtension)> done) = 0;
    virtual void cancel() = 0;
};

// 对位基准 abstractExtensionManagementService.ts:51 UninstallExtensionTaskOptions。
struct UninstallExtensionTaskOptions : UninstallOptions
{
    foundation::URI profileLocation;
};

// 对位基准 abstractExtensionManagementService.ts:52 IUninstallExtensionTask。
struct IUninstallExtensionTask
{
    virtual ~IUninstallExtensionTask() = default;
    UninstallExtensionTaskOptions options;
    ILocalExtension extension;
    virtual void run(std::function<void()> done, std::function<void(QString)> fail = {}) = 0;
    virtual void waitUntilTaskIsFinished(std::function<void()> done) = 0;
    virtual void cancel() = 0;
};

// 对位基准 abstractExtensionManagementService.ts:60 CommontExtensionManagementService
// （基准拼写即 Commont）extends Disposable implements IExtensionManagementService。
// 本仓以纯虚接口 struct 承载其可覆写面；构造依赖 productService/allowedExtensionsService 用
// QVariant 承载，preferPreReleases 对位基准只读属性。
struct CommontExtensionManagementService
{
    virtual ~CommontExtensionManagementService() = default;
    bool preferPreReleases = false;
    virtual void run() = 0;
};

// 对位基准 abstractExtensionManagementService.ts:1121 AbstractExtensionTask<T>（模板任务骨架）。
// barrier/cancellablePromise 用 std::function + bool 承载；doRun 纯虚对位基准 protected abstract doRun。
template <typename T> class AbstractExtensionTask
{
public:
    virtual ~AbstractExtensionTask() = default;

    void waitUntilTaskIsFinished(std::function<void(T)> done)
    {
        if (m_finished && m_result)
            done(*m_result);
        else
            m_waiters.push_back(std::move(done));
    }

    void run()
    {
        if (!m_started)
        {
            m_started = true;
            doRun([this](T value) {
                m_result = std::move(value);
                m_finished = true;
                for (auto &w : m_waiters)
                    w(*m_result);
                m_waiters.clear();
            });
        }
    }

    void cancel()
    {
        if (!m_started)
        {
            m_started = true;
            m_finished = true;
        }
        m_cancelled = true;
    }

protected:
    virtual void doRun(std::function<void(T)> done) = 0;

private:
    bool m_started = false;
    bool m_finished = false;
    bool m_cancelled = false;
    std::optional<T> m_result;
    std::vector<std::function<void(T)>> m_waiters;
};

// AbstractExtensionTask<void> 特化（对位基准 UninstallExtensionInProfileTask 用 T=void）：
// std::optional<void> 非法，void 特化用 bool 承载完成态，无结果值。
template <> class AbstractExtensionTask<void>
{
public:
    virtual ~AbstractExtensionTask() = default;

    void waitUntilTaskIsFinished(std::function<void()> done)
    {
        if (m_finished)
            done();
        else
            m_waiters.push_back(std::move(done));
    }

    void run()
    {
        if (!m_started)
        {
            m_started = true;
            doRun([this] {
                m_finished = true;
                for (auto &w : m_waiters)
                    w();
                m_waiters.clear();
            });
        }
    }

    void cancel()
    {
        if (!m_started)
        {
            m_started = true;
            m_finished = true;
        }
        m_cancelled = true;
    }

protected:
    virtual void doRun(std::function<void()> done) = 0;

private:
    bool m_started = false;
    bool m_finished = false;
    bool m_cancelled = false;
    std::vector<std::function<void()>> m_waiters;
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
