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
// 合法例外登记见 （本地 VSIX 承载 + 无 gallery）。

#include "platform/extensionManagement/common/abstractExtensionManagementService.h"
#include "platform/extensionManagement/common/extensionsScannerService.h"

#include <QVariant>
#include <functional>
#include <optional>

namespace nextpilot::plotscope::workbench {

// === 以下逐项对位 node/extensionManagementService.ts 具名契约 ===
// 依赖的 gallery/profile/product 类型本仓尚未建模，用 QVariant 承载；Promise<T> 用回调承载。

// 对位基准 :61 INativeServerExtensionManagementService extends IExtensionManagementService。
struct INativeServerExtensionManagementService
{
    virtual ~INativeServerExtensionManagementService() = default;
    using LocalListDone = std::function<void(QList<ILocalExtension>)>;
    using LocalDone = std::function<void(std::optional<ILocalExtension>)>;
    virtual void scanAllUserInstalledExtensions(LocalListDone) = 0;
    virtual void scanInstalledExtensionAtLocation(const foundation::URI &, LocalDone) = 0;
    virtual void deleteExtensions(const QList<QVariant> &, std::function<void()>) = 0;
};

// 对位基准 :68 ExtractExtensionResult。
struct ExtractExtensionResult
{
    ILocalExtension local;
    std::optional<int> verificationStatus; // ExtensionSignatureVerificationCode
};

// 对位基准 :521 UpdateMetadataErrorClassification（遥测分类 metadata 承载）。
struct UpdateMetadataErrorClassification
{
    QString owner = QStringLiteral("sandy081");
    QString comment = QStringLiteral("Update metadata error");
    QString extensionId;
    std::optional<QString> code;
    std::optional<bool> isProfile;
};

// 对位基准 :528 UpdateMetadataErrorEvent。
struct UpdateMetadataErrorEvent
{
    QString extensionId;
    std::optional<QString> code;
    std::optional<bool> isProfile;
};

// 对位基准 :534 ExtensionsScanner extends Disposable（node 侧 export 类）。
// 与 common 侧 scanner_detail::ExtensionsScanner 隔离（两个 .ts 各有一个同名类）。
class ExtensionsScanner
{
public:
    virtual ~ExtensionsScanner() = default;
};

// 对位基准 :1037 InstallExtensionInProfileTask extends AbstractExtensionTask<ILocalExtension>
// implements IInstallExtensionTask。构造依赖用 QVariant 承载，doRun 对位基准 protected abstract。
class InstallExtensionInProfileTask : public AbstractExtensionTask<ILocalExtension>, public IInstallExtensionTask
{
public:
    InstallExtensionInProfileTask(
        QVariant extensionKey, QVariant manifest, QVariant source, InstallExtensionTaskOptions taskOptions,
        std::function<void(InstallOperation, std::function<void(ExtractExtensionResult)>)> extractExtensionFn)
        : m_manifest(std::move(manifest)), m_source(std::move(source)),
          m_extractExtensionFn(std::move(extractExtensionFn))
    {
        options = std::move(taskOptions);
    }

    // IInstallExtensionTask 面
    void run(std::function<void(ILocalExtension)> done, std::function<void(QString)> fail = {}) override
    {
        AbstractExtensionTask<ILocalExtension>::waitUntilTaskIsFinished(std::move(done));
        AbstractExtensionTask<ILocalExtension>::run();
    }
    void waitUntilTaskIsFinished(std::function<void(ILocalExtension)> done) override
    {
        AbstractExtensionTask<ILocalExtension>::waitUntilTaskIsFinished(std::move(done));
    }
    void cancel() override { AbstractExtensionTask<ILocalExtension>::cancel(); }

protected:
    void doRun(std::function<void(ILocalExtension)> done) override
    {
        m_extractExtensionFn(operation, [done](ExtractExtensionResult result) { done(std::move(result.local)); });
    }

private:
    QVariant m_manifest;
    QVariant m_source;
    std::function<void(InstallOperation, std::function<void(ExtractExtensionResult)>)> m_extractExtensionFn;
};

// 对位基准 :1217 UninstallExtensionInProfileTask extends AbstractExtensionTask<void>
// implements IUninstallExtensionTask。
class UninstallExtensionInProfileTask : public AbstractExtensionTask<void>, public IUninstallExtensionTask
{
public:
    UninstallExtensionInProfileTask(ILocalExtension ext, UninstallExtensionTaskOptions taskOptions)
        : m_removeFn([](std::function<void()> done) { done(); })
    {
        extension = std::move(ext);
        options = std::move(taskOptions);
    }

    void run(std::function<void()> done, std::function<void(QString)> fail = {}) override
    {
        AbstractExtensionTask<void>::waitUntilTaskIsFinished(std::move(done));
        AbstractExtensionTask<void>::run();
    }
    void waitUntilTaskIsFinished(std::function<void()> done) override
    {
        AbstractExtensionTask<void>::waitUntilTaskIsFinished(std::move(done));
    }
    void cancel() override { AbstractExtensionTask<void>::cancel(); }

protected:
    void doRun(std::function<void()> done) override { m_removeFn(std::move(done)); }

private:
    std::function<void(std::function<void()>)> m_removeFn;
};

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
