#include "base/parts/storage/node/storage.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>

#include <atomic>
#include <cstdio>

namespace nextpilot::plotscope::storage {

namespace {
// 对位基准建表语句（base/parts/storage/node/storage.ts）：key 唯一，冲突即替换。
const QString kCreateItemTable =
    QStringLiteral("CREATE TABLE IF NOT EXISTS ItemTable (key TEXT UNIQUE ON CONFLICT REPLACE, value BLOB)");

std::atomic<int> s_connectionSeq{0};
} // namespace

SQLiteStorageDatabase::SQLiteStorageDatabase(const QString &databasePath, QObject *parent)
    : IStorageDatabase(parent), m_databasePath(databasePath),
      m_connectionName(QStringLiteral("ps.storage.%1").arg(s_connectionSeq.fetch_add(1)))
{
    if (m_databasePath.isEmpty())
    {
        qWarning().noquote() << "[storage] userDataDir 为空，运行态存储不落盘（装配参数需排查）";
        return;
    }
    QString error;
    if (!openDatabase(&error))
    {
        // 不阻断启动：退化为纯内存态（运行态不落盘），与基准 useInMemoryStorage 的降级同义。
        qWarning().noquote() << "[storage] 打开数据库失败，退化为内存态:" << error;
        return;
    }
    m_open = true;
}

SQLiteStorageDatabase::~SQLiteStorageDatabase() { close(); }

bool SQLiteStorageDatabase::openDatabase(QString *error)
{
    QDir().mkpath(QFileInfo(m_databasePath).absolutePath());

    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE")))
    {
        *error = QStringLiteral("缺少 QSQLITE 驱动（Qt sqldrivers 未随包部署）");
        return false;
    }

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_db.setDatabaseName(m_databasePath);
    if (!m_db.open())
    {
        *error = m_db.lastError().text();
        m_db = QSqlDatabase{};
        QSqlDatabase::removeDatabase(m_connectionName);
        return false;
    }

    QSqlQuery query(m_db);
    if (!query.exec(kCreateItemTable))
    {
        *error = query.lastError().text();
        m_db.close();
        m_db = QSqlDatabase{};
        QSqlDatabase::removeDatabase(m_connectionName);
        return false;
    }
    return true;
}

QMap<QString, QString> SQLiteStorageDatabase::getItems()
{
    // 对位基准 getItems：`SELECT * FROM ItemTable`。
    QMap<QString, QString> items;
    if (!m_open)
        return items;
    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("SELECT key, value FROM ItemTable")))
    {
        std::fprintf(stderr, "[storage] 读取 ItemTable 失败: %s\n", qPrintable(query.lastError().text()));
        return items;
    }
    while (query.next())
    {
        const QString key = query.value(0).toString();
        if (key.isEmpty())
            continue;
        items.insert(key, query.value(1).toString());
    }
    return items;
}

void SQLiteStorageDatabase::updateItems(const IUpdateRequest &request)
{
    // 对位基准 updateItems：一次事务内做增量 insert / delete。
    if (!m_open)
        return;

    if (!m_db.transaction())
        qWarning().noquote() << "[storage] 开启事务失败:" << m_db.lastError().text();

    if (!request.insert.isEmpty())
    {
        QSqlQuery insert(m_db);
        // 与基准同形：仅当值真的变化才写（`WHERE value != excluded.value`）。
        insert.prepare(QStringLiteral("INSERT INTO ItemTable (key, value) VALUES (?, ?) "
                                      "ON CONFLICT (key) DO UPDATE SET value = excluded.value "
                                      "WHERE value != excluded.value"));
        for (auto it = request.insert.constBegin(); it != request.insert.constEnd(); ++it)
        {
            insert.bindValue(0, it.key());
            insert.bindValue(1, it.value());
            if (!insert.exec())
                qWarning().noquote() << "[storage] 写入键失败:" << it.key() << insert.lastError().text();
        }
    }

    if (!request.deleteKeys.isEmpty())
    {
        QSqlQuery remove(m_db);
        remove.prepare(QStringLiteral("DELETE FROM ItemTable WHERE key = ?"));
        for (const QString &key : request.deleteKeys)
        {
            remove.bindValue(0, key);
            if (!remove.exec())
                qWarning().noquote() << "[storage] 删除键失败:" << key << remove.lastError().text();
        }
    }

    if (!m_db.commit())
        qWarning().noquote() << "[storage] 提交失败:" << m_db.lastError().text();
}

void SQLiteStorageDatabase::optimize()
{
    // 对位基准 optimize：`PRAGMA optimize`。
    if (!m_open)
        return;
    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("PRAGMA optimize")))
        qWarning().noquote() << "[storage] PRAGMA optimize 失败:" << query.lastError().text();
}

void SQLiteStorageDatabase::close()
{
    // 对位基准 close：关连接（flush 由上层 Storage.close 先做）。
    if (!m_open)
        return;
    const QString connectionName = m_connectionName;
    m_db.close();
    m_db = QSqlDatabase{};
    QSqlDatabase::removeDatabase(connectionName);
    m_open = false;
}

} // namespace nextpilot::plotscope::storage
