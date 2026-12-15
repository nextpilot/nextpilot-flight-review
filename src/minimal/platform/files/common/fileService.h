#pragma once

// 对位 VSCode platform/files/common/fileService.ts：FileService 实现（按 scheme 注册 provider）。
// 本仓默认带一个 file: 本地 provider（DiskFileSystemProvider），供 canHandleResource/stat 探测；
// 大文件绝不经 readFile 全量进 C++——数据集摄取仍走 Rust 流式路径。
// copy 的目录树递归语义（基准 FileService.copy 调 diskFileSystemProvider / fileService 内部复制）

#include "platform/files/common/diskFileSystemProvider.h"
#include "platform/files/common/files.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QString>
#include <QVector>

namespace nextpilot::plotscope::files {
// 对位基准 FileService.copy(source, target, overwrite)（fileService.ts）的递归语义：
// 目录树整棵复制（含隐藏文件与符号链接）。QDir 不提供目录树复制，故在平台层落地一次，
// workbench 侧的 fileActions 命令与 explorer 拖拽共用同一实现，避免双份漂移。
// 原独立文件 workbench/contrib/files/browser/fileOperations.h 已并回本文件（基准无该文件）。
inline bool copyRecursive(const QString &source, const QString &dest, bool overwrite = true)
{
    if (!QDir().mkpath(dest))
        return false;
    const QDir srcDir(source);
    for (const QFileInfo &e : srcDir.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries | QDir::Hidden))
    {
        const QString destPath = QDir(dest).filePath(e.fileName());
        if (!overwrite && QFileInfo::exists(destPath))
            return false;
        if (e.isSymLink())
        {
            if (!QFile::link(e.symLinkTarget(), destPath))
                return false;
        }
        else if (e.isDir())
        {
            if (!copyRecursive(e.absoluteFilePath(), destPath, overwrite))
                return false;
        }
        else if (!QFile::copy(e.absoluteFilePath(), destPath))
        {
            return false;
        }
    }
    return true;
}

// 对位基准 FileService（platform/files/common/fileService.ts）：按 scheme 注册 provider。
// 本仓默认带一个 file: 本地 provider（DiskFileSystemProvider），供 canHandleResource/stat 探测；
// 大文件绝不经 readFile 全量进 C++——数据集摄取仍走 Rust 流式路径。
class FileService final : public IFileService
{
public:
    FileService()
    {
        registerProvider(QStringLiteral("file"), &m_diskProvider);
        // 对位基准 fileService.ts:66-79：provider 级 onDidChangeFile → 包装 FileChangesEvent。
        m_diskSubscription = m_diskProvider.onDidChangeFile()(
            [this](const QVector<IFileChange> &changes) { m_changes.fire(FileChangesEvent(changes)); });
    }

    std::unique_ptr<base::IDisposable> registerProvider(const QString &scheme, IFileSystemProvider *provider) override
    {
        if (scheme.isEmpty() || !provider)
            return nullptr;
        m_providers.insert(scheme, provider);
        const QString captured = scheme;
        return base::toDisposable([this, captured, provider] {
            if (m_providers.value(captured) == provider)
                m_providers.remove(captured);
        });
    }

    IFileSystemProvider *getProvider(const QString &scheme) const override
    {
        return m_providers.value(scheme, nullptr);
    }

    bool hasProvider(const foundation::URI &resource) const override { return m_providers.contains(resource.scheme()); }

    bool hasCapability(const foundation::URI &resource, FileSystemProviderCapabilities capability) const override
    {
        if (auto *provider = getProvider(resource.scheme()))
            return (static_cast<int>(provider->capabilities()) & static_cast<int>(capability)) != 0;
        return false;
    }

    bool canHandleResource(const foundation::URI &resource) const override { return hasProvider(resource); }

    bool resolve(const foundation::URI &resource, IStat &out) const override
    {
        if (auto *provider = getProvider(resource.scheme()))
            return provider->stat(resource, out);
        return false;
    }

    bool readFile(const foundation::URI &resource, QByteArray &out) const override
    {
        if (auto *provider = getProvider(resource.scheme()))
        {
            foundation::CancellationTokenSource token;
            return provider->readFile(resource, token.token(), out);
        }
        return false;
    }

    foundation::Event<FileChangesEvent> onDidFilesChange() const override { return m_changes.event(); }

    // 对位基准 FileService.copy(source, target, overwrite)（fileService.ts）：递归复制，
    // 返回目标是否成功写出（本仓同步语义，失败 false 由调用方降级/提示）。
    bool copy(const foundation::URI &source, const foundation::URI &target, bool overwrite = false) const
    {
        return copyRecursive(source.path(), target.path(), overwrite);
    }

    // 对位基准 watch(resource, options)：按 scheme 转给 provider。
    std::unique_ptr<base::IDisposable> watch(const foundation::URI &resource, const IWatchOptions &options) override
    {
        if (auto *provider = getProvider(resource.scheme()))
            return provider->watch(resource, options);
        return base::toDisposable([] {});
    }

private:
    DiskFileSystemProvider m_diskProvider; // 默认 file: provider（对位基准 DiskFileSystemProvider）
    QHash<QString, IFileSystemProvider *> m_providers;
    mutable foundation::Emitter<FileChangesEvent> m_changes;
    // 对位基准 fileService.ts:66-79 的事件桥句柄。外部 provider（如 dataset:）暂无 watch
    // 消费者，只桥接内置 file: provider，登记为 C++ 承载差异。
    std::unique_ptr<base::IDisposable> m_diskSubscription;
};

// 对位基准 createDecorator<IFileService>('fileService')（files.ts）。
inline constexpr instantiation::ServiceIdentifier<IFileService> kFileService{"fileService"};
} // namespace nextpilot::plotscope::files
