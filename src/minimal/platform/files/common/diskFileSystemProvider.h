#pragma once

// 对位 VSCode platform/files/common/diskFileSystemProvider.ts：
// file: scheme 的本地磁盘提供者，QFileInfo/QDir/QFile 承载 stat/readdir/readFile。
// watch 由 QFileSystemWatcher 承载（基准 watcher client 同口径：directoryChanged 覆盖
// ADDED/DELETED，fileChanged 覆盖 UPDATED）。

#include "platform/files/common/files.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QHash>
#include <QSet>
#include <QString>
#include <QVector>

namespace nextpilot::plotscope::files {

// 对位基准 diskFileSystemProvider.ts:18 IDiskFileSystemProviderOptions：
// watcher?: { recursive?: IRecursiveWatcherOptions; forceUniversal?: boolean }。
// 本仓无独立 IRecursiveWatcherOptions（watcher 统一由 QFileSystemWatcher 承载），
// 保留 forceUniversal 与 recursion 承载位，字段名逐字对齐基准。
struct IDiskFileSystemProviderOptions
{
    struct WatcherOptions
    {
        bool recursive = false;      // 对位 watcher.recursive
        bool forceUniversal = false; // 对位 watcher.forceUniversal
    };
    std::optional<WatcherOptions> watcher;
};

// 对位基准 diskFileSystemProvider.ts:40 AbstractDiskFileSystemProvider extends Disposable
// implements Pick<IFileSystemProvider,'watch'|'onDidChangeFile'|'onDidWatchError'>。
// 基类持有 onDidChangeFile/onDidWatchError 两个事件面与 options；watch 由派生类实现
// （基准为 watchUniversal/watchNonRecursive 两路，本仓具体类用 QFileSystemWatcher 承载）。
class AbstractDiskFileSystemProvider : public IFileSystemProvider, public base::Disposable
{
public:
    explicit AbstractDiskFileSystemProvider(std::optional<IDiskFileSystemProviderOptions> options = {})
        : m_options(std::move(options))
    {
    }

    // 对位基准 onDidChangeFile（基类 Emitter）
    foundation::Event<QVector<IFileChange>> onDidChangeFile() const override { return m_onDidChangeFile.event(); }

    // 对位基准 onDidWatchError（基类 Emitter）
    foundation::Event<QString> onDidWatchError() const override { return m_onDidWatchError.event(); }

protected:
    // 对位基准 _onDidChangeFile / _onDidWatchError（受保护的 Emitter）
    mutable foundation::Emitter<QVector<IFileChange>> m_onDidChangeFile;
    mutable foundation::Emitter<QString> m_onDidWatchError;
    std::optional<IDiskFileSystemProviderOptions> m_options;
};

// 对位基准 NodeDiskFileSystemProvider（node/diskFileSystemProvider.ts）：
// file: scheme 的本地磁盘提供者，QFileInfo/QDir/QFile 承载 stat/readdir/readFile。
// 让 IFileSystemProvider 契约有真实实现与消费端，而非只有接口空壳。
class DiskFileSystemProvider final : public AbstractDiskFileSystemProvider
{
public:
    DiskFileSystemProvider()
    {
        // 对位基准 DiskFileSystemProvider 的 watcher client：QFileSystemWatcher 承载底层变更。
        // directoryChanged 覆盖 ADDED/DELETED，fileChanged 覆盖 UPDATED（对位基准 IFileChange.type）。
        // 三参数 connect（无 context 对象）：DiskFileSystemProvider 非 QObject，lambda 直连。
        QObject::connect(&m_watcher, &QFileSystemWatcher::fileChanged,
                         [this](const QString &path) { emitChange(path, FileChangeType::Updated); });
        QObject::connect(&m_watcher, &QFileSystemWatcher::directoryChanged,
                         [this](const QString &path) { onDirectoryChanged(path); });
    }

    // 对位基准 watch(resource, options)：QFileSystemWatcher.addPath 按路径去重，
    // 返回的 disposable 只 removePath 本次路径（对位基准 IDisposable 撤销）。
    std::unique_ptr<base::IDisposable> watch(const foundation::URI &resource, const IWatchOptions &options) override
    {
        const QString path = resource.path();
        if (path.isEmpty())
            return base::toDisposable([] {});
        if (QFileInfo(path).isDir())
        {
            m_watcher.addPath(path);
            // recursive：显式枚举子目录逐个 addPath（对位基准 recursive watcher）。
            if (options.recursive)
            {
                QDirIterator it(path, QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
                while (it.hasNext())
                    m_watcher.addPath(it.next());
            }
        }
        else
        {
            m_watcher.addPath(path);
        }
        return base::toDisposable([this, path] {
            if (m_watcher.files().contains(path) || m_watcher.directories().contains(path))
                m_watcher.removePath(path);
        });
    }

    FileSystemProviderCapabilities capabilities() const override
    {
        // 本地 POSIX 文件系统大小写敏感（对位基准 Unix DiskFileSystemProvider）。
        return FileSystemProviderCapabilities::PathCaseSensitive;
    }

    bool stat(const foundation::URI &resource, IStat &out) const override
    {
        const QFileInfo info(resource.path());
        if (!info.exists())
            return false;
        out.type = info.isDir() ? FileType::Directory : (info.isSymLink() ? FileType::SymbolicLink : FileType::File);
        out.size = static_cast<quint64>(info.size());
        out.mtime = static_cast<quint64>(info.lastModified().toMSecsSinceEpoch());
        return true;
    }

    bool readFile(const foundation::URI &resource, foundation::CancellationToken &token, QByteArray &out,
                  const IFileAtomicReadOptions &) const override
    {
        (void)token; // 本地同步读一次完成，无中途取消点（对位基准 token 可选）
        QFile file(resource.path());
        if (!file.open(QIODevice::ReadOnly))
            return false;
        out = file.readAll();
        return true;
    }

    bool readdir(const foundation::URI &resource, QVector<QPair<QString, FileType>> &out) const override
    {
        const QDir dir(resource.path());
        if (!dir.exists())
            return false;
        for (const QFileInfo &info : dir.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries))
        {
            const FileType type =
                info.isDir() ? FileType::Directory : (info.isSymLink() ? FileType::SymbolicLink : FileType::File);
            out.append(qMakePair(info.fileName(), type));
        }
        return true;
    }

private:
    void emitChange(const QString &path, FileChangeType type)
    {
        IFileChange change;
        change.resource = foundation::URI::file(path);
        change.type = type;
        m_onDidChangeFile.fire(QVector<IFileChange>{change});
    }

    // 目录变更：对位基准 watcher 的 ADDED/DELETED——用当前文件集合与上次快照比对。
    void onDirectoryChanged(const QString &dirPath)
    {
        QSet<QString> current;
        const QDir dir(dirPath);
        for (const QFileInfo &info : dir.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries))
            current.insert(info.absoluteFilePath());
        const QSet<QString> previous = m_dirSnapshot.value(dirPath);
        QVector<IFileChange> changes;
        for (const QString &path : current)
            if (!previous.isEmpty() && !previous.contains(path))
                changes.append({foundation::URI::file(path), FileChangeType::Added, {}});
        for (const QString &path : previous)
            if (!current.contains(path))
                changes.append({foundation::URI::file(path), FileChangeType::Deleted, {}});
        m_dirSnapshot.insert(dirPath, current);
        if (!changes.isEmpty())
            m_onDidChangeFile.fire(changes);
    }

    QFileSystemWatcher m_watcher;
    QHash<QString, QSet<QString>> m_dirSnapshot;
};
} // namespace nextpilot::plotscope::files
