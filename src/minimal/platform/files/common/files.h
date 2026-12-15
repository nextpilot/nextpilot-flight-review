#pragma once

// 对位 VSCode platform/files/common/files.ts：IFileService / IFileSystemProvider 契约。
// C++ 承载：基准 Promise<T> → 同步返回值/指针；Uint8Array → QByteArray；
// IDisposable/Event/CancellationToken 复用 base/common 契约。方法名逐字对齐基准。
// 用途：dataset 的 FFI 资源访问抽象（dataset:/ scheme 的 provider 由 contrib/dataload 实现），
// 让 ITextModelService 的 content provider 能从统一资源面取数。minimal 侧只认字节资源语义。
//
// 本文件只放 files.ts 的契约内容。基准同层另有两个文件，本仓已按同名拆开：
//   - FileService 实现 → platform/files/common/fileService.h（对位 fileService.ts）
//   - DiskFileSystemProvider → platform/files/common/diskFileSystemProvider.h
//     （对位 diskFileSystemProvider.ts）

#include "base/common/cancellation.h"
#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "base/common/uri.h"
#include "platform/instantiation/common/instantiation.h"

#include <QByteArray>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector>

#include <algorithm>
#include <initializer_list>
#include <memory>

namespace nextpilot::plotscope::files {

// 对位基准 FileType（files.ts enum）。
enum class FileType
{
    Unknown = 0,
    File = 1,
    Directory = 2,
    SymbolicLink = 64
};

// 对位基准 FileSystemProviderCapabilities（files.ts:599）。只列本仓用到的位，
// 位值与基准逐字一致（PathCaseSensitive = 1<<10）。
enum class FileSystemProviderCapabilities
{
    None = 0,
    PathCaseSensitive = 1 << 10
};

// 对位基准 IStat（files.ts）：资源 stat 结果。
struct IStat
{
    FileType type = FileType::Unknown;
    quint64 size = 0;
    quint64 mtime = 0;
};

// 对位基准 IFileContent：readFile 结果。
struct IFileContent
{
    IStat stat;
    QByteArray value;
};

// 对位基准 FileChangeType（files.ts:1007）：文件变更类型。逐字对齐基准枚举名与数值
// （基准 const enum 无显式赋值 → UPDATED=0/ADDED=1/DELETED=2）。此前写 Changed=1/Added=2/
// Deleted=3 混用了扩展 API vscode.FileChangeType 的取值，与所声称对位的内部 files.ts 不符，已修正。
enum class FileChangeType
{
    Updated = 0, // 基准 UPDATED
    Added = 1,   // 基准 ADDED
    Deleted = 2  // 基准 DELETED
};

// 对位基准 IFileChange（files.ts:1016）：单条变更。resource 以 URI 承载（本仓 QString path 同源）。
struct IFileChange
{
    foundation::URI resource;
    FileChangeType type = FileChangeType::Updated;
    // 对位基准 IFileChange.cId?: number（files.ts:1016）：关联 id，0 = 全局事件。
    // 此前用 QString correlationId 且名/类型均不符，已改为 cId + 数值承载。
    int cId = 0;
};

// 对位基准 IWatchOptions（files.ts:527）：recursive/excludes。
struct IWatchOptions
{
    bool recursive = false;
    QStringList excludes; // 对位基准 excludes（glob 串，本仓简化为后缀/目录片段）
};

// 对位基准 FileChangesEvent（files.ts:1037）：一批变更，按类型可查。
// C++ 承载：直接持有 QVector<IFileChange>，提供 contains(uri, type) 便捷查询。
class FileChangesEvent
{
public:
    explicit FileChangesEvent(QVector<IFileChange> changes = {}) : m_changes(std::move(changes)) {}

    const QVector<IFileChange> &changes() const { return m_changes; }
    bool isEmpty() const { return m_changes.isEmpty(); }

    // 对位基准 FileChangesEvent.contains(resource, ...types)（files.ts:1039）：精确匹配资源，
    // types 为空表示任意类型（基准 doContains 不传 types 时不按类型过滤）。
    bool contains(const foundation::URI &resource, std::initializer_list<FileChangeType> types = {}) const
    {
        return doContains(resource, types, false);
    }

    // 对位基准 FileChangesEvent.affects(resource, ...types)（files.ts:1047）：资源本身或其子路径。
    bool affects(const foundation::URI &resource, std::initializer_list<FileChangeType> types = {}) const
    {
        return doContains(resource, types, true);
    }

private:
    bool doContains(const foundation::URI &resource, std::initializer_list<FileChangeType> types,
                    bool includeChildren) const
    {
        if (resource.path().isEmpty())
            return false;
        const QString target = resource.toString();
        for (const IFileChange &c : m_changes)
        {
            if (!types.size() || std::find(types.begin(), types.end(), c.type) != types.end())
            {
                const QString candidate = c.resource.toString();
                if (candidate == target)
                    return true;
                if (includeChildren && candidate.startsWith(target + QLatin1Char('/')))
                    return true;
            }
        }
        return false;
    }

    QVector<IFileChange> m_changes;
};

// 对位基准 IFileSystemProvider（files.ts:686）：scheme 提供者。
// 只取本仓需要的 stat/readFile/readdir 子集；其余（write/rename/watch）留纯虚默认实现，
// 派生类按需覆盖——对位基准这些方法是 optional（readFile?/writeFile?）。
class IFileSystemProvider
{
public:
    virtual ~IFileSystemProvider() = default;

    // 对位基准 IFileSystemProvider.onDidChangeFile: Event<readonly IFileChange[]>（files.ts:689）。
    // 此前为 Event<void> 空壳，改为携带真实变更集合；无 watch 能力的 provider 仍可返回空事件。
    virtual foundation::Event<QVector<IFileChange>> onDidChangeFile() const
    {
        return foundation::eventNone<QVector<IFileChange>>();
    }

    // 对位基准 IFileSystemProvider.watch(resource, options): IDisposable（files.ts:691）。
    // 默认无 watch 能力返回空句柄；DiskFileSystemProvider 覆盖为真实 QFileSystemWatcher。
    virtual std::unique_ptr<base::IDisposable> watch(const foundation::URI &, const IWatchOptions &)
    {
        return base::toDisposable([] {});
    }

    // 对位基准 capabilities（files.ts:637）：provider 能力位。默认 None。
    virtual FileSystemProviderCapabilities capabilities() const { return FileSystemProviderCapabilities::None; }

    // 对位基准 stat(resource): Promise<IStat>。失败返回 false。
    virtual bool stat(const foundation::URI &resource, IStat &out) const = 0;

    // 对位基准 readFile(resource, opts?, token?): Promise<Uint8Array>。失败返回 false。
    virtual bool readFile(const foundation::URI &resource, foundation::CancellationToken &token, QByteArray &out) const
    {
        (void)token;
        IStat ignored;
        return stat(resource, ignored) && false;
    }

    // 对位基准 readdir(resource): Promise<[string, FileType][]>（本仓用简化对）。
    virtual bool readdir(const foundation::URI &resource, QVector<QPair<QString, FileType>> &out) const
    {
        (void)resource;
        (void)out;
        return false;
    }
};

// 对位基准 IFileService（files.ts:27）：按 scheme 注册/解析 provider。
// 基准 Promise<T> → 同步；canHandleResource 同步返回 bool。
class IFileService
{
public:
    virtual ~IFileService() = default;

    // 对位基准 registerProvider(scheme, provider): IDisposable。
    virtual std::unique_ptr<base::IDisposable> registerProvider(const QString &scheme,
                                                                IFileSystemProvider *provider) = 0;

    // 对位基准 getProvider(scheme): IFileSystemProvider | undefined。
    virtual IFileSystemProvider *getProvider(const QString &scheme) const = 0;

    // 对位基准 hasProvider(resource): boolean（files.ts:79）。
    virtual bool hasProvider(const foundation::URI &resource) const = 0;

    // 对位基准 hasCapability(resource, capability): boolean（files.ts:84）。
    virtual bool hasCapability(const foundation::URI &resource, FileSystemProviderCapabilities capability) const = 0;

    // 对位基准 canHandleResource(resource): Promise<boolean> → bool。
    virtual bool canHandleResource(const foundation::URI &resource) const = 0;

    // 对位基准 resolve(resource): Promise<IFileStat>。本仓取 metadata 子集 IStat。
    virtual bool resolve(const foundation::URI &resource, IStat &out) const = 0;

    // 对位基准 readFile(resource): Promise<IFileContent> → bool + out。
    virtual bool readFile(const foundation::URI &resource, QByteArray &out) const = 0;

    // 对位基准 IFileService.onDidFilesChange: Event<FileChangesEvent>（files.ts:95）。
    // provider 级 onDidChangeFile 由 FileService 聚合包装为 FileChangesEvent 后在此发出。
    // 无 watch 能力的最小实现可返回空事件（对位基准可选能力，不强加给只读 provider）。
    virtual foundation::Event<FileChangesEvent> onDidFilesChange() const
    {
        return foundation::eventNone<FileChangesEvent>();
    }

    // 对位基准 IFileService.watch(resource, options?): IDisposable（files.ts:248）。
    // 按 scheme 转给对应 provider；无能力者返回空句柄。
    virtual std::unique_ptr<base::IDisposable> watch(const foundation::URI &, const IWatchOptions & = {})
    {
        return base::toDisposable([] {});
    }
};

} // namespace nextpilot::plotscope::files
