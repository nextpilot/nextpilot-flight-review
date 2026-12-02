#include "storage/StorageService.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>

#include <cstdio>

namespace nextpilot::plotscope::storage {

namespace {
int indexOf(StorageScope scope)
{
    // 枚举值沿用官方（-1/1），不能当下标用；这里显式映射到两个存储位。
    return scope == StorageScope::Workspace ? 1 : 0;
}

const char *fileNameOf(StorageScope scope)
{
    return scope == StorageScope::Workspace ? "workspace.json" : "application.json";
}
} // namespace

StorageService::StorageService(const QString &userDataDir)
{
    if (userDataDir.isEmpty())
    {
        // 没有可用数据目录：内存态照常可用，但不落盘（避免在 cwd 下生成相对 state/）。
        qWarning().noquote() << "[storage] userDataDir 为空，运行态存储不落盘（装配参数需排查）";
        return;
    }
    m_stateDir = QDir(userDataDir).filePath(QStringLiteral("state"));
    // 首次启动目录不存在也无妨：读失败即空存储，isNew 为真。
    QDir().mkpath(m_stateDir);
    for (const auto scope : {StorageScope::Application, StorageScope::Workspace})
    {
        const int index = indexOf(scope);
        bool missing = false;
        m_data[index] = load(scope, &missing);
        m_isNew[index] = missing;
    }
}

QString StorageService::filePath(StorageScope scope) const
{
    return QDir(m_stateDir).filePath(QString::fromLatin1(fileNameOf(scope)));
}

QJsonObject StorageService::load(StorageScope scope, bool *missing) const
{
    QFile file(filePath(scope));
    if (!file.exists())
    {
        *missing = true;
        return QJsonObject{};
    }
    *missing = false;
    if (!file.open(QIODevice::ReadOnly))
        return QJsonObject{};
    QJsonParseError error{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
    file.close();
    if (error.error != QJsonParseError::NoError || !doc.isObject())
    {
        // 损坏照常启动：读不出可用状态，等价于"本次没有历史存储"，isNew 也为真。
        std::fprintf(stderr, "[storage] %s 解析失败，按空存储处理\n", fileNameOf(scope));
        *missing = true;
        return QJsonObject{};
    }
    return doc.object();
}

QString StorageService::get(const QString &key, StorageScope scope, const QString &fallback) const
{
    const QJsonValue value = m_data[indexOf(scope)].value(key);
    return value.isString() ? value.toString() : fallback;
}

bool StorageService::getBoolean(const QString &key, StorageScope scope, bool fallback) const
{
    const QJsonValue value = m_data[indexOf(scope)].value(key);
    return value.isBool() ? value.toBool() : fallback;
}

double StorageService::getNumber(const QString &key, StorageScope scope, double fallback) const
{
    const QJsonValue value = m_data[indexOf(scope)].value(key);
    return value.isDouble() ? value.toDouble() : fallback;
}

QJsonObject StorageService::getObject(const QString &key, StorageScope scope, const QJsonObject &fallback) const
{
    const QJsonValue value = m_data[indexOf(scope)].value(key);
    return value.isObject() ? value.toObject() : fallback;
}

void StorageService::store(const QString &key, const QJsonValue &value, StorageScope scope)
{
    m_data[indexOf(scope)].insert(key, value);
}

void StorageService::remove(const QString &key, StorageScope scope) { m_data[indexOf(scope)].remove(key); }

void StorageService::flush()
{
    if (m_stateDir.isEmpty())
        return; // 没有数据目录：只保留内存态（构造时已告警）。
    for (const auto scope : {StorageScope::Application, StorageScope::Workspace})
    {
        QSaveFile file(filePath(scope));
        if (!file.open(QIODevice::WriteOnly))
        {
            // 走 Qt 日志（GUI 子系统没有控制台，stderr 用户看不到）。
            qWarning().noquote() << "[storage]" << fileNameOf(scope) << "写入失败:" << file.errorString();
            continue;
        }
        file.write(QJsonDocument(m_data[indexOf(scope)]).toJson(QJsonDocument::Indented));
        if (!file.commit())
            qWarning().noquote() << "[storage]" << fileNameOf(scope) << "提交失败:" << file.errorString();
    }
}

bool StorageService::isNew(StorageScope scope) const { return m_isNew[indexOf(scope)]; }

} // namespace nextpilot::plotscope::storage
