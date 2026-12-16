#pragma once

// 对位 VSCode `base/parts/storage/common/storage.ts`：一个文件里两组类型。
//   - `IStorageDatabase`（:45）：持久层接口，`Storage` 只通过它读写磁盘
//   - `IStorage`（:77）：对上层（`AbstractStorageService`）暴露的键值面
//   - `Storage`（:115）：内存缓存层，实现 `IStorage`，把变更攒成 `IUpdateRequest` 交给 database
//
// 基准 AbstractStorageService 的所有 get/store/remove 都不自己操作存储，而是转发给
// `getStorage(scope)` 返回的 IStorage；本仓照此分层，不把缓存与 SQL 合成一个类。
// 具体持久层实现见 `sqliteStorageDatabase.h`（对位 `node/storage.ts` 的 `SQLiteStorageDatabase`）。
//
// 基准的异步语义（Promise 返回）在 C++ 同步承载下改为直接返回；
// `onDidChangeStorage` / `onDidChangeItemsExternal` 用 Qt signal 承载。

#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QObject>
#include <QSet>
#include <QString>

namespace nextpilot::plotscope::storage {

// 对位基准 IStorageChangeEvent（storage.ts 的 IStorageChangeEvent）。
struct IStorageChangeEvent
{
    QString key;
    bool external = false;
};

// 对位基准 IStorageItemsChangeEvent（base/parts/storage/common/storage.ts:57）：database 侧外部变更。
struct IStorageItemsChangeEvent
{
    QMap<QString, QString> changed;
    QSet<QString> deleted;
};

// 对位基准 IUpdateRequest（base/parts/storage/common/storage.ts:40）：一次 flush 的增量。
struct IUpdateRequest
{
    QMap<QString, QString> insert;
    QSet<QString> deleteKeys;
};

// 对位基准 isStorageItemsChangeEvent(thing)（base/parts/storage/common/storage.ts:39）：
// 判定对象是否带 changed(Map) 或 deleted(Set)。C++ 无 unknown 运行时探测，按本类型构造即成立。
inline bool isStorageItemsChangeEvent(const IStorageItemsChangeEvent &) { return true; }

// 对位基准 StorageValue（base/parts/storage/common/storage.ts:75）：string | boolean | number | undefined | null | object。
// 承载：QJsonValue 覆盖同样的值域（Undefined / Null / Bool / Double / String / Object / Array）。
using StorageValue = QJsonValue;

// 对位基准 StorageHint（base/parts/storage/common/storage.ts:12）。
//   - None：正常打开，init 时要整库读一次
//   - StorageDoesNotExist：库文件本次新建，init 跳过读（基准的启动优化）
//   - StorageInMemory：内存库
enum class StorageHint
{
    None,
    StorageDoesNotExist,
    StorageInMemory
};

// 对位基准 IStorageOptions（base/parts/storage/common/storage.ts:26）。
struct IStorageOptions
{
    StorageHint hint = StorageHint::None;
};

// 对位基准 IStorageDatabase（base/parts/storage/common/storage.ts:45）。
class IStorageDatabase : public QObject
{
    Q_OBJECT
public:
    explicit IStorageDatabase(QObject *parent = nullptr) : QObject(parent) {}
    ~IStorageDatabase() override = default;

    // 对位基准 onDidChangeItemsExternal。
    Q_SIGNAL void didChangeItemsExternal(const IStorageItemsChangeEvent &event);

    // 对位基准 getItems()：整库读出（key → 已编码文本）。
    virtual QMap<QString, QString> getItems() = 0;
    // 对位基准 updateItems(request)。
    virtual void updateItems(const IUpdateRequest &request) = 0;
    // 对位基准 optimize()。
    virtual void optimize() = 0;
    // 对位基准 close(recovery?)。
    virtual void close() = 0;
};

// 对位基准 IStorage（base/parts/storage/common/storage.ts:77）。
// items/size 以 QJsonObject 承载（基准 Map<string,string> 的已解码视图）。
class IStorage : public QObject
{
    Q_OBJECT
public:
    explicit IStorage(QObject *parent = nullptr) : QObject(parent) {}
    ~IStorage() override = default;

    // 对位基准 onDidChangeStorage。
    Q_SIGNAL void didChangeStorage(const IStorageChangeEvent &event);

    // 对位基准 items / size。
    virtual QJsonObject items() const = 0;
    // 对位基准 `IStorage.items`（storage.ts:105）：返回**编码态** Map，不是解码后的值。
    // 基准 `switchData(oldItems, ...)` 用的就是这个编码态快照。
    virtual QMap<QString, QString> encodedItems() const = 0;
    virtual int size() const = 0;

    // 对位基准 init()：从 database 载入缓存。
    virtual void init() = 0;

    virtual QString get(const QString &key, const QString &fallback = QString()) const = 0;
    virtual bool getBoolean(const QString &key, bool fallback) const = 0;
    virtual double getNumber(const QString &key, double fallback) const = 0;
    virtual QJsonObject getObject(const QString &key, const QJsonObject &fallback = QJsonObject{}) const = 0;

    virtual void set(const QString &key, const QJsonValue &value, bool external = false) = 0;
    virtual void remove(const QString &key, bool external = false) = 0;

    virtual void flush(int delay = 0) = 0;
    virtual void optimize() = 0;
    virtual void close() = 0;
};

// 对位基准 StorageState（base/parts/storage/common/storage.ts:109）：Storage 的生命周期态。
enum class StorageState
{
    None,
    Initialized,
    Closed
};

// 对位基准 Storage（base/parts/storage/common/storage.ts:115）：内存 cache + 待写增量。
// 值编码对位基准 `Storage.set`：字符串原样、布尔 "true"/"false"、数值十进制文本、复合值 JSON 文本。
// 读取对位基准 `Storage.get`：原样返回文本；`getBoolean` 只认 'true'；`getNumber` 走 parseInt；
// `getObject` 才做 JSON 解析（解析失败回落 fallback，承载差异已登记）。
class Storage : public IStorage
{
    Q_OBJECT
public:
    explicit Storage(IStorageDatabase *database, const IStorageOptions &options = IStorageOptions{},
                     QObject *parent = nullptr);
    ~Storage() override;

    QJsonObject items() const override;
    QMap<QString, QString> encodedItems() const override { return m_cache; }
    int size() const override;
    void init() override;

    QString get(const QString &key, const QString &fallback = QString()) const override;
    bool getBoolean(const QString &key, bool fallback) const override;
    double getNumber(const QString &key, double fallback) const override;
    QJsonObject getObject(const QString &key, const QJsonObject &fallback = QJsonObject{}) const override;

    void set(const QString &key, const QJsonValue &value, bool external = false) override;
    void remove(const QString &key, bool external = false) override;

    void flush(int delay = 0) override;
    void optimize() override;
    void close() override;

private:
    // 对位基准 `Storage.encodeValue`（对象/数组取 JSON，标量取文本）。
    static QString encodeValue(const QJsonValue &value);
    // 对位基准 `Storage.decodeValue`（先 JSON 解析，失败回落字符串）。
    static QJsonValue decodeValue(const QString &raw);

    IStorageDatabase *m_database = nullptr;
    IStorageOptions m_options;
    QMap<QString, QString> m_cache;          // 已编码文本缓存（基准 `cache: Map<string, string>`）
    QMap<QString, QString> m_pendingInserts; // 基准 `pendingInserts`
    QSet<QString> m_pendingDeletes;          // 基准 `pendingDeletes`
};

// 对位基准 InMemoryStorageDatabase（base/parts/storage/common/storage.ts:418）：
// 进程内 database，onDidChangeItemsExternal 为 Event.None（永不触发外部变更）。
class InMemoryStorageDatabase final : public IStorageDatabase
{
public:
    explicit InMemoryStorageDatabase(QObject *parent = nullptr) : IStorageDatabase(parent) {}

    QMap<QString, QString> getItems() override { return m_items; }

    void updateItems(const IUpdateRequest &request) override
    {
        for (auto it = request.insert.begin(); it != request.insert.end(); ++it)
        {
            m_items[it.key()] = it.value();
        }
        for (const auto &key : request.deleteKeys)
        {
            m_items.remove(key);
        }
    }

    void optimize() override {}
    void close() override {}

private:
    QMap<QString, QString> m_items; // 基准 `items: Map<string, string>`
};

// 对位基准 `MIGRATED_KEY`（base/parts/storage/common/storage.ts:439）。
inline constexpr const char *MIGRATED_KEY = "__$__migratedStorageMarker";

// 对位基准 `MigratingStorage`（base/parts/storage/common/storage.ts:441-498）：
// APPLICATION_SHARED 的后端。读不到的键自动从 fallback（APPLICATION 库）搬过来，
// 搬过的键写进 `MIGRATED_KEY`，避免"迁移后又故意删掉"的值被 fallback 复活。
class MigratingStorage final : public Storage
{
    Q_OBJECT
public:
    explicit MigratingStorage(IStorageDatabase *database, const IStorageOptions &options = IStorageOptions{},
                              QObject *parent = nullptr);
    ~MigratingStorage() override = default;

    // 对位基准 setFallbackStorage(storage, isReadonly)。
    void setFallbackStorage(IStorage *storage, bool isReadonly);

    // 对位基准 MigratingStorage.init：先 super.init，再加载已迁移键集合。
    void init() override;

    // 对位基准 MigratingStorage.get：非内部键、未迁移过、本库没有 → 查 fallback 并自动搬。
    QString get(const QString &key, const QString &fallback = QString()) const override;

private:
    static constexpr const char *INTERNAL_KEY_PREFIX = "__$__";

    QSet<QString> loadMigratedKeys() const;
    void persistMigratedKeys();

    // 对位基准 MigratingStorage.get（storage.ts:463-481）：TS 无 const 成员概念，读路径上的
    // 惰性迁移直接 `this.migratedKeys.add(key)` / `this.set(...)` / `this.persistMigratedKeys()`。
    // C++ 承载为 `IStorage::get() const override`，故在构造期缓存一个非 const 写视图，
    // 避免在 const 方法里 const_cast 自身（cppcoreguidelines-pro-type-const-cast）。
    // 纯地址缓存、无所有权语义，迁移行为与基准逐句对位。
    MigratingStorage *m_writeView = this;

    QSet<QString> m_migratedKeys;
    IStorage *m_fallbackStorage = nullptr;
    bool m_fallbackStorageReadonly = false;
};

} // namespace nextpilot::plotscope::storage
