#pragma once

// 对位 VSCode platform/files/common/files.ts：IFileService / IFileSystemProvider 契约。
// C++ 承载：基准 Promise<T> → 同步返回值/指针；Uint8Array → QByteArray；
// IDisposable/Event/CancellationToken/IMarkdownString 复用 base/common 契约（逐字对齐基准具名类型）。
// 方法名逐字对齐基准；继承关系 extends → public 继承；枚举名与数值逐字对齐。
// 用途：dataset 的 FFI 资源访问抽象（dataset:/ scheme 的 provider 由 contrib/dataload 实现），
// 让 ITextModelService 的 content provider 能从统一资源面取数。minimal 侧只认字节资源语义。
//
// 本文件只放 files.ts 的契约内容。基准同层另有两个文件，本仓已按同名拆开：
//   - FileService 实现 → platform/files/common/fileService.h（对位 fileService.ts）
//   - DiskFileSystemProvider → platform/files/common/diskFileSystemProvider.h
//     （对位 diskFileSystemProvider.ts）

#include "base/common/cancellation.h"
#include "base/common/event.h"
#include "base/common/htmlContent.h"
#include "base/common/lifecycle.h"
#include "base/common/uri.h"
#include "platform/instantiation/common/instantiation.h"

#include <QByteArray>
#include <QHash>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <memory>
#include <optional>
#include <stdexcept>
#include <variant>

namespace nextpilot::plotscope::files {

// ============================================================================
// 一、枚举（逐字对齐基准 files.ts 的名字与数值）
// ============================================================================

// 对位基准 FileType（files.ts:450）。
enum class FileType
{
    Unknown = 0,
    File = 1,
    Directory = 2,
    SymbolicLink = 64
};

// 对位基准 FilePermission（files.ts:477）。
enum class FilePermission
{
    Readonly = 1,
    Locked = 2,
    Executable = 4
};

// 对位基准 FileSystemProviderCapabilities（files.ts:599）：16 个能力位逐字对齐。
enum class FileSystemProviderCapabilities
{
    None = 0,
    FileReadWrite = 1 << 1,
    FileOpenReadWriteClose = 1 << 2,
    FileReadStream = 1 << 4,
    FileFolderCopy = 1 << 3,
    PathCaseSensitive = 1 << 10,
    Readonly = 1 << 11,
    Trash = 1 << 12,
    FileWriteUnlock = 1 << 13,
    FileAtomicRead = 1 << 14,
    FileAtomicWrite = 1 << 15,
    FileAtomicDelete = 1 << 16,
    FileClone = 1 << 17,
    FileRealpath = 1 << 18,
    FileAppend = 1 << 19,
    FileAtomicRename = 1 << 20
};

// 对位基准 FileChangeType（files.ts:1007）：UPDATED=0/ADDED=1/DELETED=2。
enum class FileChangeType
{
    Updated = 0, // 基准 UPDATED
    Added = 1,   // 基准 ADDED
    Deleted = 2  // 基准 DELETED
};

// 对位基准 FileChangeFilter（files.ts:573，const enum）。
enum class FileChangeFilter
{
    UPDATED = 1 << 1,
    ADDED = 1 << 2,
    DELETED = 1 << 3
};

// 对位基准 FileOperation（files.ts:970，const enum）。
enum class FileOperation
{
    CREATE,
    DELETE,
    MOVE,
    COPY,
    WRITE
};

// 对位基准 FileSystemProviderErrorCode（files.ts:843）：基准为 string enum，
// 枚举名逐字对齐；C++ enum class 承载，字符串值见注释。
enum class FileSystemProviderErrorCode
{
    FileExists,              // 'EntryExists'
    FileNotFound,            // 'EntryNotFound'
    FileNotADirectory,       // 'EntryNotADirectory'
    FileIsADirectory,        // 'EntryIsADirectory'
    FileExceedsStorageQuota, // 'EntryExceedsStorageQuota'
    FileTooLarge,            // 'EntryTooLarge'
    FileWriteLocked,         // 'EntryWriteLocked'
    NoPermissions,           // 'NoPermissions'
    Unavailable,             // 'Unavailable'
    Unknown                  // 'Unknown'
};

// 对位基准 FileOperationResult（files.ts:1515，const enum）：11 个值逐字对齐。
enum class FileOperationResult
{
    FILE_IS_DIRECTORY,
    FILE_NOT_FOUND,
    FILE_NOT_MODIFIED_SINCE,
    FILE_MODIFIED_SINCE,
    FILE_MOVE_CONFLICT,
    FILE_WRITE_LOCKED,
    FILE_PERMISSION_DENIED,
    FILE_TOO_LARGE,
    FILE_INVALID_PATH,
    FILE_NOT_DIRECTORY,
    FILE_OTHER_ERROR
};

// 对位基准 FileKind（files.ts:1587）。
enum class FileKind
{
    FILE,
    FOLDER,
    ROOT_FOLDER
};

// ============================================================================
// 二、文件选项契约（files.ts:273-448 / 527-581 / 749-756）
// ============================================================================

// 对位基准 IFileOverwriteOptions（files.ts:273）。
struct IFileOverwriteOptions
{
    bool overwrite = false;
};

// 对位基准 IFileUnlockOptions（files.ts:282）。
struct IFileUnlockOptions
{
    bool unlock = false;
};

// 对位基准 IFileAtomicReadOptions（files.ts:292）。
struct IFileAtomicReadOptions
{
    bool atomic = false;
};

// 对位基准 IFileAtomicOptions（files.ts:312）。
struct IFileAtomicOptions
{
    QString postfix;
};

// 对位基准 IFileAtomicWriteOptions（files.ts:327）：atomic: IFileAtomicOptions | false → optional。
struct IFileAtomicWriteOptions
{
    std::optional<IFileAtomicOptions> atomic;
};

// 对位基准 IFileAtomicDeleteOptions（files.ts:338）。
struct IFileAtomicDeleteOptions
{
    std::optional<IFileAtomicOptions> atomic;
};

// 对位基准 IFileReadLimits（files.ts:349）。
struct IFileReadLimits
{
    std::optional<quint64> size;
};

// 对位基准 IFileReadStreamOptions（files.ts:358）。
struct IFileReadStreamOptions
{
    std::optional<quint64> position;
    std::optional<quint64> length;
    std::optional<IFileReadLimits> limits;
};

// 对位基准 IFileWriteOptions（files.ts:379）extends overwrite/unlock/atomicWrite。
struct IFileWriteOptions : IFileOverwriteOptions, IFileUnlockOptions, IFileAtomicWriteOptions
{
    bool create = false;
    std::optional<bool> append;
};

// 对位基准 IFileOpenForReadOptions（files.ts:400）：create: false。
struct IFileOpenForReadOptions
{
    bool create = false;
};

// 对位基准 IFileOpenForWriteOptions（files.ts:408）extends IFileUnlockOptions：create: true。
struct IFileOpenForWriteOptions : IFileUnlockOptions
{
    bool create = true;
    std::optional<bool> append;
};

// 对位基准 IFileOpenOptions（files.ts:394）= Read | Write（判别联合承载）。
struct IFileOpenOptions
{
    std::variant<IFileOpenForReadOptions, IFileOpenForWriteOptions> value;
};

// 对位基准 IFileDeleteOptions（files.ts:422）。
struct IFileDeleteOptions
{
    bool recursive = false;
    bool useTrash = false;
    std::optional<IFileAtomicOptions> atomic;
};

// 对位基准 IFileRealpathOptions（files.ts:749）。
struct IFileRealpathOptions
{
    std::optional<bool> strict;
};

// 对位基准 IWatchOptionsWithoutCorrelation（files.ts:527）：includes 为 Array<string|IRelativePattern>，
// 本仓以 glob 串承载；filter 为 FileChangeFilter。
struct IWatchOptionsWithoutCorrelation
{
    bool recursive = false;
    QStringList excludes;
    QStringList includes;
    std::optional<FileChangeFilter> filter;
};

// 对位基准 IWatchOptions（files.ts:563）extends IWatchOptionsWithoutCorrelation。
struct IWatchOptions : IWatchOptionsWithoutCorrelation
{
    std::optional<int> correlationId;
};

// 对位基准 IWatchOptionsWithCorrelation（files.ts:579）extends IWatchOptions：correlationId 必填。
struct IWatchOptionsWithCorrelation : IWatchOptions
{
    int watchCorrelationId = 0;
};

// ============================================================================
// 三、stat / 变更事件（消费端在用的实现层承载，签名对齐基准）
// ============================================================================

// 对位基准 IStat（files.ts:499）：type/mtime/ctime/size/permissions。
struct IStat
{
    FileType type = FileType::Unknown;
    quint64 mtime = 0;
    quint64 ctime = 0;
    quint64 size = 0;
    std::optional<FilePermission> permissions;
};

// 对位基准 IFileChange（files.ts:1016）：type/resource/cId。
// C++ 承载字段顺序为 resource/type/cId（消费端以该顺序聚合初始化），字段名逐字对齐基准。
struct IFileChange
{
    foundation::URI resource;
    FileChangeType type = FileChangeType::Updated;
    int cId = 0; // 基准 cId?: number，0 = 全局事件
};

// 对位基准 FileChangesEvent（files.ts:1037）：一批变更，按类型可查。
class FileChangesEvent
{
public:
    explicit FileChangesEvent(QVector<IFileChange> changes = {}) : m_changes(std::move(changes)) {}

    const QVector<IFileChange> &changes() const { return m_changes; }
    bool isEmpty() const { return m_changes.isEmpty(); }

    // 对位基准 contains(resource, ...types)：types 为空表示任意类型。
    bool contains(const foundation::URI &resource, std::initializer_list<FileChangeType> types = {}) const
    {
        return doContains(resource, types, false);
    }

    // 对位基准 affects(resource, ...types)：资源本身或其子路径。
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

// 对位基准 IFileSystemWatcher（files.ts:583）extends IDisposable：onDidChange: Event<FileChangesEvent>。
struct IFileSystemWatcher : base::IDisposable
{
    virtual foundation::Event<FileChangesEvent> onDidChange() const = 0;
};

// ============================================================================
// 四、IFileSystemProvider 与 capability 扩展接口（files.ts:684-841）
// 方法名逐字对齐基准；Promise<T> → bool + out 参数；均 extends IFileSystemProvider。
// ============================================================================

class IFileSystemProvider
{
public:
    virtual ~IFileSystemProvider() = default;

    // 对位基准 onDidChangeCapabilities: Event<void>（files.ts:687）。
    virtual foundation::Event<void> onDidChangeCapabilities() const { return foundation::eventNoneVoid(); }

    // 对位基准 onDidChangeFile: Event<readonly IFileChange[]>（files.ts:689）。
    virtual foundation::Event<QVector<IFileChange>> onDidChangeFile() const
    {
        return foundation::eventNone<QVector<IFileChange>>();
    }

    // 对位基准 onDidWatchError?: Event<string>（files.ts:690）。
    virtual foundation::Event<QString> onDidWatchError() const { return foundation::eventNone<QString>(); }

    // 对位基准 watch(resource, opts): IDisposable（files.ts:691）。
    virtual std::unique_ptr<base::IDisposable> watch(const foundation::URI &, const IWatchOptions &)
    {
        return base::toDisposable([] {});
    }

    // 对位基准 capabilities（files.ts:686）。默认 None。
    virtual FileSystemProviderCapabilities capabilities() const { return FileSystemProviderCapabilities::None; }

    // 对位基准 stat(resource): Promise<IStat>（files.ts:693）。失败返回 false。
    virtual bool stat(const foundation::URI &resource, IStat &out) const = 0;

    // 对位基准 mkdir(resource): Promise<void>（files.ts:694）。
    virtual bool mkdir(const foundation::URI &) const { return false; }

    // 对位基准 readdir(resource): Promise<[string, FileType][]>（files.ts:695）。
    virtual bool readdir(const foundation::URI &resource, QVector<QPair<QString, FileType>> &out) const
    {
        (void)resource;
        (void)out;
        return false;
    }

    // 对位基准 delete(resource, opts): Promise<void>（files.ts:696）；delete 为 C++ 关键字，名 deleteFile。
    virtual bool deleteFile(const foundation::URI &, const IFileDeleteOptions &) const { return false; }

    // 对位基准 rename(from, to, opts): Promise<void>（files.ts:698）。
    virtual bool rename(const foundation::URI &, const foundation::URI &, const IFileOverwriteOptions &) const
    {
        return false;
    }

    // 对位基准 renameFileAtomic?(from, to, opts): Promise<void>（files.ts:699）。
    virtual bool renameFileAtomic(const foundation::URI &, const foundation::URI &, const IFileOverwriteOptions &) const
    {
        return false;
    }

    // 对位基准 copy?(from, to, opts): Promise<void>（files.ts:700）。
    virtual bool copy(const foundation::URI &, const foundation::URI &, const IFileOverwriteOptions &) const
    {
        return false;
    }

    // 对位基准 readFile?(resource, opts?, token?): Promise<Uint8Array>（files.ts:702）。
    virtual bool readFile(const foundation::URI &resource, foundation::CancellationToken &token, QByteArray &out,
                          const IFileAtomicReadOptions & = {}) const
    {
        (void)token;
        (void)out;
        IStat ignored;
        return stat(resource, ignored) && false;
    }

    // 对位基准 writeFile?(resource, content, opts): Promise<void>（files.ts:703）。
    virtual bool writeFile(const foundation::URI &, const QByteArray &, const IFileWriteOptions &) const
    {
        return false;
    }

    // 对位基准 readFileStream?(resource, opts, token)（files.ts:705）。
    virtual bool readFileStream(const foundation::URI &, const IFileReadStreamOptions &,
                                foundation::CancellationToken &, QByteArray &) const
    {
        return false;
    }

    // 对位基准 open?(resource, opts): Promise<number>（files.ts:707）。
    virtual bool open(const foundation::URI &, const IFileOpenOptions &, int &) const { return false; }

    // 对位基准 close?(fd): Promise<void>（files.ts:708）。
    virtual bool close(int) const { return false; }

    // 对位基准 read?(fd, pos, data, offset, length): Promise<number>（files.ts:709）。
    virtual bool read(int, int, QByteArray &, int, int, int &) const { return false; }

    // 对位基准 write?(fd, pos, data, offset, length): Promise<number>（files.ts:710）。
    virtual bool write(int, int, const QByteArray &, int, int, int &) const { return false; }

    // 对位基准 cloneFile?(from, to): Promise<void>（files.ts:712）。
    virtual bool cloneFile(const foundation::URI &, const foundation::URI &) const { return false; }
};

// 对位基准 IFileSystemProviderWithFileReadWriteCapability（files.ts:715）extends IFileSystemProvider。
struct IFileSystemProviderWithFileReadWriteCapability : IFileSystemProvider
{
    virtual bool readFile(const foundation::URI &resource, QByteArray &out, const IFileAtomicReadOptions &opts = {},
                          foundation::CancellationToken *token = nullptr) const = 0;
    virtual bool writeFile(const foundation::URI &resource, const QByteArray &content,
                           const IFileWriteOptions &opts) const = 0;
};

// 对位基准 IFileSystemProviderWithFileFolderCopyCapability（files.ts:733）extends IFileSystemProvider。
struct IFileSystemProviderWithFileFolderCopyCapability : IFileSystemProvider
{
    virtual bool copy(const foundation::URI &from, const foundation::URI &to,
                      const IFileOverwriteOptions &opts) const = 0;
};

// 对位基准 IFileSystemProviderWithFileCloneCapability（files.ts:741）extends IFileSystemProvider。
struct IFileSystemProviderWithFileCloneCapability : IFileSystemProvider
{
    virtual bool cloneFile(const foundation::URI &from, const foundation::URI &to) const = 0;
};

// 对位基准 IFileSystemProviderWithFileRealpathCapability（files.ts:758）extends IFileSystemProvider。
struct IFileSystemProviderWithFileRealpathCapability : IFileSystemProvider
{
    virtual bool realpath(const foundation::URI &resource, QString &out,
                          const IFileRealpathOptions &options = {}) const = 0;
};

// 对位基准 IFileSystemProviderWithOpenReadWriteCloseCapability（files.ts:766）extends IFileSystemProvider。
struct IFileSystemProviderWithOpenReadWriteCloseCapability : IFileSystemProvider
{
    virtual bool open(const foundation::URI &resource, const IFileOpenOptions &opts, int &fd) const = 0;
    virtual bool close(int fd) const = 0;
    virtual bool read(int fd, int pos, QByteArray &data, int offset, int length, int &out) const = 0;
    virtual bool write(int fd, int pos, const QByteArray &data, int offset, int length, int &out) const = 0;
};

// 对位基准 IFileSystemProviderWithFileReadStreamCapability（files.ts:777）extends IFileSystemProvider。
struct IFileSystemProviderWithFileReadStreamCapability : IFileSystemProvider
{
    virtual bool readFileStream(const foundation::URI &resource, const IFileReadStreamOptions &opts,
                                foundation::CancellationToken &token, QByteArray &out) const = 0;
};

// 对位基准 IFileSystemProviderWithFileAtomicReadCapability（files.ts:785）extends IFileSystemProvider。
struct IFileSystemProviderWithFileAtomicReadCapability : IFileSystemProvider
{
    virtual bool readFile(const foundation::URI &resource, QByteArray &out, const IFileAtomicReadOptions &opts = {},
                          foundation::CancellationToken *token = nullptr) const = 0;
    virtual bool enforceAtomicReadFile(const foundation::URI &resource) const = 0;
};

// 对位基准 IFileSystemProviderWithFileAtomicWriteCapability（files.ts:798）extends IFileSystemProvider。
struct IFileSystemProviderWithFileAtomicWriteCapability : IFileSystemProvider
{
    virtual bool writeFile(const foundation::URI &resource, const QByteArray &contents,
                           const IFileAtomicWriteOptions &opts = {}) const = 0;
    virtual std::optional<IFileAtomicOptions> enforceAtomicWriteFile(const foundation::URI &resource) const = 0;
};

// 对位基准 IFileSystemProviderWithFileAtomicDeleteCapability（files.ts:811）extends IFileSystemProvider。
struct IFileSystemProviderWithFileAtomicDeleteCapability : IFileSystemProvider
{
    virtual bool deleteFile(const foundation::URI &resource, const IFileAtomicDeleteOptions &opts) const = 0;
    virtual std::optional<IFileAtomicOptions> enforceAtomicDelete(const foundation::URI &resource) const = 0;
};

// 对位基准 IFileSystemProviderWithFileAtomicRenameCapability（files.ts:820）extends IFileSystemProvider。
struct IFileSystemProviderWithFileAtomicRenameCapability : IFileSystemProvider
{
    virtual bool renameFileAtomic(const foundation::URI &from, const foundation::URI &to,
                                  const IFileOverwriteOptions &opts) const = 0;
};

// 对位基准 IFileSystemProviderWithReadonlyCapability（files.ts:829）extends IFileSystemProvider：
// capabilities 由基类承载（含 Readonly 位），readOnlyMessage 用 base::IMarkdownString。
struct IFileSystemProviderWithReadonlyCapability : IFileSystemProvider
{
    virtual std::optional<base::IMarkdownString> readOnlyMessage() const = 0;
};

// ============================================================================
// 五、FileStat 体系（files.ts:1250-1416）
// ============================================================================

// 对位基准 IBaseFileStat（files.ts:1250）。
struct IBaseFileStat
{
    foundation::URI resource;
    QString name;
    std::optional<quint64> size;
    std::optional<quint64> mtime;
    std::optional<quint64> ctime;
    std::optional<QString> etag;
    std::optional<bool> readonly;
    std::optional<bool> locked;
    std::optional<bool> executable;
};

// 对位基准 IBaseFileStatWithMetadata（files.ts:1316）= Required<IBaseFileStat>：字段必填。
struct IBaseFileStatWithMetadata
{
    foundation::URI resource;
    QString name;
    quint64 size = 0;
    quint64 mtime = 0;
    quint64 ctime = 0;
    QString etag;
    bool readonly = false;
    bool locked = false;
    bool executable = false;
};

// 对位基准 IFileStat（files.ts:1321）extends IBaseFileStat。
struct IFileStat : IBaseFileStat
{
    bool isFile = false;
    bool isDirectory = false;
    bool isSymbolicLink = false;
    std::optional<QVector<IFileStat>> children;
};

// 对位基准 IFileStatWithMetadata（files.ts:1347）extends IFileStat, IBaseFileStatWithMetadata：
// 元数据字段具化为必填（用基准字段名，遮蔽基类 optional 版本，不用自造 metaXxx）。
struct IFileStatWithMetadata : IFileStat
{
    quint64 size = 0;
    quint64 mtime = 0;
    quint64 ctime = 0;
    QString etag;
    bool readonly = false;
    bool locked = false;
    bool executable = false;
    std::optional<QVector<IFileStatWithMetadata>> children;
};

// 对位基准 IFileStatResult（files.ts:1358）。
struct IFileStatResult
{
    std::optional<IFileStat> stat;
    bool success = false;
};

// 对位基准 IFileStatResultWithMetadata（files.ts:1363）extends IFileStatResult：
// stat 具化为 IFileStatWithMetadata（遮蔽基类）。
struct IFileStatResultWithMetadata : IFileStatResult
{
    std::optional<IFileStatWithMetadata> stat;
};

// 对位基准 IFileStatWithPartialMetadata（files.ts:1367）= Omit<IFileStatWithMetadata,'children'>。
struct IFileStatWithPartialMetadata
{
    foundation::URI resource;
    QString name;
    quint64 size = 0;
    quint64 mtime = 0;
    quint64 ctime = 0;
    QString etag;
    bool readonly = false;
    bool locked = false;
    bool executable = false;
    bool isFile = false;
    bool isDirectory = false;
    bool isSymbolicLink = false;
};

// 对位基准 IFileContent（files.ts:1369）extends IBaseFileStatWithMetadata：value: VSBuffer。
struct IFileContent : IBaseFileStatWithMetadata
{
    QByteArray value;
};

// 对位基准 IFileStreamContent（files.ts:1377）extends IBaseFileStatWithMetadata：
// value: VSBufferReadableStream（本仓以字节缓冲承载）。
struct IFileStreamContent : IBaseFileStatWithMetadata
{
    QByteArray value;
};

// 对位基准 IBaseReadFileOptions（files.ts:1385）extends IFileReadStreamOptions：etag?。
struct IBaseReadFileOptions : IFileReadStreamOptions
{
    std::optional<QString> etag;
};

// 对位基准 IReadFileStreamOptions（files.ts:1396）extends IBaseReadFileOptions。
struct IReadFileStreamOptions : IBaseReadFileOptions
{
};

// 对位基准 IReadFileOptions（files.ts:1398）extends IBaseReadFileOptions：atomic?。
struct IReadFileOptions : IBaseReadFileOptions
{
    std::optional<bool> atomic;
};

// 对位基准 IWriteFileOptions（files.ts:1418）。
struct IWriteFileOptions
{
    std::optional<quint64> mtime;
    std::optional<QString> etag;
    std::optional<bool> unlock;
    std::optional<IFileAtomicOptions> atomic;
    std::optional<bool> append;
};

// 对位基准 IResolveFileOptions（files.ts:1450）。
struct IResolveFileOptions
{
    QVector<foundation::URI> resolveTo;
    std::optional<bool> resolveSingleChildDescendants;
    std::optional<bool> resolveMetadata;
};

// 对位基准 IResolveMetadataFileOptions（files.ts:1470）extends IResolveFileOptions：
// resolveMetadata: true（遮蔽基类为必填 true，不用自造 resolveMetadataFlag）。
struct IResolveMetadataFileOptions : IResolveFileOptions
{
    bool resolveMetadata = true;
};

// 对位基准 ICreateFileOptions（files.ts:1474）。
struct ICreateFileOptions
{
    std::optional<bool> overwrite;
};

// ============================================================================
// 六、错误体系（files.ts:843-877 / 954-1002 / 1483-1513）
// ============================================================================

// 对位基准 IFileSystemProviderError（files.ts:856）extends Error：name/code。
struct IFileSystemProviderError
{
    QString name;
    FileSystemProviderErrorCode code = FileSystemProviderErrorCode::Unknown;
};

// 对位基准 FileSystemProviderError（files.ts:861）extends Error implements IFileSystemProviderError。
class FileSystemProviderError : public std::runtime_error, public IFileSystemProviderError
{
public:
    // 对位基准 static create(error, code)。
    static FileSystemProviderError create(const QString &message, FileSystemProviderErrorCode code)
    {
        return FileSystemProviderError(message, code);
    }
    FileSystemProviderError(const QString &message, FileSystemProviderErrorCode code)
        : std::runtime_error(message.toStdString())
    {
        this->name = QStringLiteral("Error");
        this->code = code;
    }
};

// 对位基准 IFileSystemProviderRegistrationEvent（files.ts:954）：added/scheme/provider?。
struct IFileSystemProviderRegistrationEvent
{
    bool added = false;
    QString scheme;
    IFileSystemProvider *provider = nullptr;
};

// 对位基准 IFileSystemProviderCapabilitiesChangeEvent（files.ts:960）：provider/scheme。
struct IFileSystemProviderCapabilitiesChangeEvent
{
    IFileSystemProvider *provider = nullptr;
    QString scheme;
};

// 对位基准 IFileSystemProviderActivationEvent（files.ts:965）：scheme/join(promise)。
// join 用 std::function<void()> 承载（Promise<void> → 同步回调）。
struct IFileSystemProviderActivationEvent
{
    QString scheme;
    std::function<void()> join;
};

// 对位基准 IFileOperationEvent（files.ts:978）：resource/operation/isOperation。
struct IFileOperationEvent
{
    foundation::URI resource;
    FileOperation operation = FileOperation::CREATE;
    virtual ~IFileOperationEvent() = default;
    virtual bool isOperation(FileOperation op) const = 0;
};

// 对位基准 IFileOperationEventWithMetadata（files.ts:987）extends IFileOperationEvent：target。
struct IFileOperationEventWithMetadata : IFileOperationEvent
{
    IFileStatWithMetadata target;
    bool isOperation(FileOperation op) const override { return operation == op; }
};

// 对位基准 FileOperationEvent（files.ts:991）implements IFileOperationEvent：
// 两个构造重载；DELETE/WRITE 无 target，CREATE/MOVE/COPY 带 target。
class FileOperationEvent final : public IFileOperationEvent
{
public:
    FileOperationEvent(const foundation::URI &resource, FileOperation operation)
        : m_resource(resource), m_operation(operation)
    {
    }
    FileOperationEvent(const foundation::URI &resource, FileOperation operation, const IFileStatWithMetadata &target)
        : m_resource(resource), m_operation(operation), m_target(target)
    {
    }
    bool isOperation(FileOperation op) const override { return m_operation == op; }
    const foundation::URI &resource() const { return m_resource; }
    FileOperation operation() const { return m_operation; }
    const std::optional<IFileStatWithMetadata> &target() const { return m_target; }

private:
    foundation::URI m_resource;
    FileOperation m_operation;
    std::optional<IFileStatWithMetadata> m_target;
};

// 对位基准 FileOperationError（files.ts:1483）extends Error：fileOperationResult/options。
class FileOperationError : public std::runtime_error
{
public:
    FileOperationError(const QString &message, FileOperationResult result)
        : std::runtime_error(message.toStdString()), fileOperationResult(result)
    {
    }
    FileOperationResult fileOperationResult;
};

// 对位基准 TooLargeFileOperationError（files.ts:1493）extends FileOperationError：size。
class TooLargeFileOperationError final : public FileOperationError
{
public:
    TooLargeFileOperationError(const QString &message, quint64 size)
        : FileOperationError(message, FileOperationResult::FILE_TOO_LARGE), size(size)
    {
    }
    quint64 size;
};

// 对位基准 NotModifiedSinceFileOperationError（files.ts:1504）extends FileOperationError：stat。
class NotModifiedSinceFileOperationError final : public FileOperationError
{
public:
    NotModifiedSinceFileOperationError(const QString &message, const IFileStatWithMetadata &stat)
        : FileOperationError(message, FileOperationResult::FILE_NOT_MODIFIED_SINCE), stat(stat)
    {
    }
    IFileStatWithMetadata stat;
};

// ============================================================================
// 七、IFileService（files.ts:27，消费端在用的实现层承载）
// ============================================================================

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

    // 对位基准 resolve(resource): Promise<IFileStat>（本仓取 metadata 子集 IStat）。
    virtual bool resolve(const foundation::URI &resource, IStat &out) const = 0;

    // 对位基准 readFile(resource): Promise<IFileContent> → bool + out。
    virtual bool readFile(const foundation::URI &resource, QByteArray &out) const = 0;

    // 对位基准 onDidFilesChange: Event<FileChangesEvent>（files.ts:95）。
    virtual foundation::Event<FileChangesEvent> onDidFilesChange() const
    {
        return foundation::eventNone<FileChangesEvent>();
    }

    // 对位基准 watch(resource, options?): IDisposable（files.ts:248）。
    virtual std::unique_ptr<base::IDisposable> watch(const foundation::URI &, const IWatchOptions & = {})
    {
        return base::toDisposable([] {});
    }
};

// ============================================================================
// 八、配置与工具（files.ts:1552-1656）
// ============================================================================

// 对位基准 IGlobPatterns（files.ts:1552）：索引签名 → QHash。
struct IGlobPatterns
{
    QHash<QString, bool> patterns;
};

// 对位基准 IFilesConfigurationNode（files.ts:1560）：20 个字段逐字对齐基准。
struct IFilesConfigurationNode
{
    QHash<QString, QString> associations;
    QString exclude; // 基准 IExpression（本仓以表达式串承载）
    IGlobPatterns watcherExclude;
    QStringList watcherInclude;
    QString encoding;
    bool autoGuessEncoding = false;
    QStringList candidateGuessEncodings;
    QString defaultLanguage;
    bool trimTrailingWhitespace = false;
    QString autoSave;
    int autoSaveDelay = 0;
    bool autoSaveWorkspaceFilesOnly = false;
    bool autoSaveWhenNoErrors = false;
    QString eol;
    bool enableTrash = false;
    QString hotExit;
    QString saveConflictResolution; // 基准 'askUser' | 'overwriteFileOnDisk'
    IGlobPatterns readonlyInclude;
    IGlobPatterns readonlyExclude;
    bool readonlyFromPermissions = false;
};

// 对位基准 IFilesConfiguration（files.ts:1556）。
struct IFilesConfiguration
{
    std::optional<IFilesConfigurationNode> files;
};

// 对位基准 ByteSize（files.ts:1626）：KB/MB/GB/TB 与 formatSize。
struct ByteSize
{
    static constexpr quint64 KB = 1024;
    static constexpr quint64 MB = KB * KB;
    static constexpr quint64 GB = MB * KB;
    static constexpr quint64 TB = GB * KB;

    static QString formatSize(quint64 size);
};

} // namespace nextpilot::plotscope::files
