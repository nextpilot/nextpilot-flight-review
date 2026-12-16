#pragma once

// 对位 VSCode `base/parts/storage/node/storage.ts` 的 `SQLiteStorageDatabase`：
// 实现 `IStorageDatabase` 的 SQLite 持久层，schema 与基准逐字一致：
//
//   CREATE TABLE IF NOT EXISTS ItemTable (key TEXT UNIQUE ON CONFLICT REPLACE, value BLOB);
//
// 写路径对位基准 `updateItems`：
//   INSERT INTO ItemTable VALUES (...) ON CONFLICT (key) DO UPDATE SET value = excluded.value
//   WHERE value != excluded.value
// 删路径对位基准：`DELETE FROM ItemTable WHERE key IN (...)`。
// 只写本次增量（`IUpdateRequest`），不整库重写。

#include "base/parts/storage/common/storage.h"

#include <QJsonObject>
#include <QSqlDatabase>
#include <QString>

#include <functional>
#include <optional>

namespace nextpilot::plotscope::storage {

// 对位基准 ISQLiteStorageDatabaseLoggingOptions（node/storage.ts:35）：错误与跟踪日志回调。
struct ISQLiteStorageDatabaseLoggingOptions
{
    std::function<void(const QString &)> logError; // 基准 logError?: (error: string | Error) => void
    std::function<void(const QString &)> logTrace; // 基准 logTrace?: (msg: string) => void
};

// 对位基准 ISQLiteStorageDatabaseOptions（node/storage.ts:23）。
struct ISQLiteStorageDatabaseOptions
{
    std::optional<ISQLiteStorageDatabaseLoggingOptions> logging; // 基准 logging?
    bool useWAL = false;                                         // 基准 useWAL?
    std::optional<int> busyTimeout;                              // 基准 busyTimeout?（毫秒）
};

class SQLiteStorageDatabase final : public IStorageDatabase
{
    Q_OBJECT
public:
    // 对位基准 static readonly IN_MEMORY_PATH（node/storage.ts:42）。
    static const QString &IN_MEMORY_PATH()
    {
        static const QString path = QStringLiteral(":memory:");
        return path;
    }

    explicit SQLiteStorageDatabase(const QString &databasePath, QObject *parent = nullptr);
    ~SQLiteStorageDatabase() override;

    QMap<QString, QString> getItems() override;
    void updateItems(const IUpdateRequest &request) override;
    void optimize() override;
    void close() override;

    // 库是否真的打开（缺 QSQLITE 驱动 / 打开失败时为 false，服务退化为内存态）。
    bool isOpen() const { return m_open; }

private:
    bool openDatabase(QString *error);

    QString m_databasePath;
    QString m_connectionName;
    QSqlDatabase m_db;
    bool m_open = false;
};

} // namespace nextpilot::plotscope::storage
