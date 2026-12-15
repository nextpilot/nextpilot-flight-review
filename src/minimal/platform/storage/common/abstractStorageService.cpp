#include "platform/storage/common/abstractStorageService.h"

#include <QJsonDocument>

namespace nextpilot::plotscope::storage {

namespace {
// 对位基准 TARGET_KEY（storage.ts:11）。
const QString TARGET_KEY = QStringLiteral("__$__targetStorageMarker");
} // namespace

AbstractStorageService::AbstractStorageService(QObject *parent) : QObject(parent) {}

QString AbstractStorageService::get(const QString &key, StorageScope scope, const QString &fallback) const
{
    // 对位基准 get()：转发 getStorage(scope)?.get(key, fallbackValue)。
    IStorage *storage = getStorage(scope);
    return storage ? storage->get(key, fallback) : fallback;
}

bool AbstractStorageService::getBoolean(const QString &key, StorageScope scope, bool fallback) const
{
    IStorage *storage = getStorage(scope);
    return storage ? storage->getBoolean(key, fallback) : fallback;
}

double AbstractStorageService::getNumber(const QString &key, StorageScope scope, double fallback) const
{
    IStorage *storage = getStorage(scope);
    return storage ? storage->getNumber(key, fallback) : fallback;
}

QJsonObject AbstractStorageService::getObject(const QString &key, StorageScope scope, const QJsonObject &fallback) const
{
    IStorage *storage = getStorage(scope);
    return storage ? storage->getObject(key, fallback) : fallback;
}

void AbstractStorageService::store(const QString &key, const QJsonValue &value, StorageScope scope)
{
    // 对位基准 store()：null/undefined 走 remove；暂停事件后更新 target 映射与后端值。
    if (value.isNull() || value.isUndefined())
    {
        remove(key, scope);
        return;
    }
    withPausedEmitters([&]() {
        updateKeyTarget(key, scope, StorageTarget::USER, false);
        if (IStorage *storage = getStorage(scope))
            storage->set(key, value, false);
    });
}

void AbstractStorageService::remove(const QString &key, StorageScope scope)
{
    withPausedEmitters([&]() {
        updateKeyTarget(key, scope, std::nullopt, false); // 基准 remove 传 undefined：从映射里删掉
        if (IStorage *storage = getStorage(scope))
            storage->remove(key, false);
    });
}

void AbstractStorageService::storeAll(const QList<StorageEntry> &entries, bool external)
{
    // 对位基准 storeAll()：暂停事件，逐条 store。
    withPausedEmitters([&]() {
        for (const StorageEntry &entry : entries)
        {
            if (IStorage *storage = getStorage(entry.scope))
            {
                updateKeyTarget(entry.key, entry.scope, entry.target, external);
                storage->set(entry.key, entry.value, external);
            }
        }
    });
}

QStringList AbstractStorageService::keys(StorageScope scope) const
{
    // 对位基准 keys(scope)（storage.ts:536-539）：无 target 过滤时返回后端 items 的键表。
    IStorage *storage = getStorage(scope);
    if (!storage)
        return {};
    return storage->items().keys();
}

QStringList AbstractStorageService::keys(StorageScope scope, StorageTarget target) const
{
    // 对位基准 keys(scope, target)（storage.ts:541-551）：按 TARGET_KEY 映射过滤。
    QStringList keys;
    const QJsonObject keyTargets = getKeyTargets(scope);
    for (auto it = keyTargets.constBegin(); it != keyTargets.constEnd(); ++it)
    {
        if (static_cast<StorageTarget>(it.value().toInt()) == target)
            keys.append(it.key());
    }
    return keys;
}

void AbstractStorageService::flush()
{
    // 对位基准 flush()：发射 willSaveState，逐 scope 刷新。当前仅 Application/Workspace 有后端。
    emitWillSaveState(WillSaveStateReason::None);
    for (const StorageScope scope :
         {StorageScope::ApplicationShared, StorageScope::Application, StorageScope::Profile, StorageScope::Workspace})
        if (IStorage *storage = getStorage(scope))
            storage->flush();
}

bool AbstractStorageService::isNew(StorageScope scope) const
{
    // 对位基准 isNew（storage.ts:629）：`return this.getBoolean(IS_NEW_KEY, scope) === true;`
    return getBoolean(QString::fromLatin1(IS_NEW_KEY), scope, false);
}

void AbstractStorageService::initialize()
{
    // 对位基准 initialize()：模板方法，幂等，调 doInitialize() 由子类初始化后端。
    if (m_initialized)
        return;
    m_initialized = true;
    doInitialize();
}

void AbstractStorageService::emitDidChangeValue(StorageScope scope, const IStorageChangeEvent &event)
{
    // 对位基准 emitDidChangeValue（storage.ts:421-450）。
    if (event.key == TARGET_KEY)
    {
        // TARGET_KEY 变了：对应 scope 的映射缓存失效，改发 didChangeTarget。
        m_keyTargetsCache.remove(static_cast<int>(scope));
        fireTargetEvent(StorageTargetChangeEvent{scope});
        return;
    }

    // 其余键：带上该键在 TARGET_KEY 映射里的 target。
    const QJsonObject keyTargets = getKeyTargets(scope);
    const StorageTarget target =
        static_cast<StorageTarget>(keyTargets.value(event.key).toInt(static_cast<int>(StorageTarget::USER)));
    fireValueEvent(StorageValueChangeEvent{scope, event.key, target, event.external});
}

void AbstractStorageService::fireValueEvent(const StorageValueChangeEvent &event)
{
    // 对位基准 PauseableEmitter.fire：暂停时入队，否则直接发。
    if (m_emitPauseCount > 0)
    {
        m_valueEventQueue.append(event);
        return;
    }
    emit didChangeValue(event);
}

void AbstractStorageService::fireTargetEvent(const StorageTargetChangeEvent &event)
{
    if (m_emitPauseCount > 0)
    {
        m_targetEventQueue.append(event);
        return;
    }
    emit didChangeTarget(event);
}

void AbstractStorageService::emitWillSaveState(WillSaveStateReason reason)
{
    emit willSaveState(WillSaveStateEvent{reason});
}

void AbstractStorageService::updateKeyTarget(const QString &key, StorageScope scope,
                                             std::optional<StorageTarget> target, bool external)
{
    // 对位基准 updateKeyTarget（storage.ts:553-570）：有值的 target 写入映射，空值从映射删除；
    // 只有映射真的变了才回写 TARGET_KEY。
    QJsonObject keyTargets = getKeyTargets(scope);

    if (target.has_value())
    {
        const int value = static_cast<int>(target.value());
        if (keyTargets.value(key).toInt(-1) != value)
        {
            keyTargets.insert(key, value);
            if (IStorage *storage = getStorage(scope))
                storage->set(TARGET_KEY, QString::fromUtf8(QJsonDocument(keyTargets).toJson(QJsonDocument::Compact)),
                             external);
            m_keyTargetsCache.insert(static_cast<int>(scope), keyTargets);
        }
        return;
    }

    if (keyTargets.contains(key))
    {
        keyTargets.remove(key);
        if (IStorage *storage = getStorage(scope))
            storage->set(TARGET_KEY, QString::fromUtf8(QJsonDocument(keyTargets).toJson(QJsonDocument::Compact)),
                         external);
        m_keyTargetsCache.insert(static_cast<int>(scope), keyTargets);
    }
}

QJsonObject AbstractStorageService::getKeyTargets(StorageScope scope) const
{
    // 对位基准 getKeyTargets + loadKeyTargets（storage.ts:318-330、609-620）：
    // 按 scope 缓存；TARGET_KEY 变更时由 emitDidChangeValue 清缓存。
    const int cacheKey = static_cast<int>(scope);
    const auto cached = m_keyTargetsCache.constFind(cacheKey);
    if (cached != m_keyTargetsCache.constEnd())
        return cached.value();

    QJsonObject keyTargets;
    if (IStorage *storage = getStorage(scope))
    {
        const QString raw = storage->get(TARGET_KEY);
        if (!raw.isEmpty())
        {
            QJsonParseError error{};
            const QJsonDocument doc = QJsonDocument::fromJson(raw.toUtf8(), &error);
            if (error.error == QJsonParseError::NoError && doc.isObject())
                keyTargets = doc.object();
        }
    }
    m_keyTargetsCache.insert(cacheKey, keyTargets);
    return keyTargets;
}

void AbstractStorageService::stopFlushWhenIdle()
{
    // 对位基准 stopFlushWhenIdle：本仓无空闲调度器（骨架保留）。
}

void AbstractStorageService::withPausedEmitters(const std::function<void()> &fn)
{
    // 对位基准 withPausedEmitters（storage.ts:520-535）：pause 计数 +1，resume 到 0 时
    // 按 PauseableEmitter 语义把队列里的事件逐个发出去（发的过程若又被暂停，剩余留在队列）。
    ++m_emitPauseCount;
    try
    {
        fn();
    }
    catch (...)
    {
        --m_emitPauseCount;
        throw;
    }
    --m_emitPauseCount;
    if (m_emitPauseCount != 0)
        return;

    while (m_emitPauseCount == 0 && !m_valueEventQueue.isEmpty())
        emit didChangeValue(m_valueEventQueue.takeFirst());
    while (m_emitPauseCount == 0 && !m_targetEventQueue.isEmpty())
        emit didChangeTarget(m_targetEventQueue.takeFirst());
}

void AbstractStorageService::switchTo(const IUserDataProfile &to, bool preserveData)
{
    // 对位基准 switch（storage.ts:693-706）：先发 willSaveState，给客户端机会把数据写进来。
    emitWillSaveState(WillSaveStateReason::None);
    switchToProfile(to, preserveData);
}

void AbstractStorageService::switchTo(const IAnyWorkspaceIdentifier &to, bool preserveData)
{
    emitWillSaveState(WillSaveStateReason::None);
    switchToWorkspace(to, preserveData);
}

bool AbstractStorageService::canSwitchProfile(const IUserDataProfile &from, const IUserDataProfile &to)
{
    // 对位基准 canSwitchProfile（storage.ts:707-719）。
    if (from.id == to.id)
        return false; // 同一个 profile

    // 基准第二个判据是 `isProfileUsingDefaultStorage`（读 useDefaultFlags.globalState）。
    if (from.isUsingDefaultStorage() && to.isUsingDefaultStorage())
        return false;

    return true;
}

void AbstractStorageService::switchData(const QMap<QString, QString> &oldItems, IStorage *newStorage,
                                        StorageScope scope)
{
    // 对位基准 switchData（storage.ts:721-740）：**只重发事件，不搬数据**。
    // 基准同样不搬：值迁移由 Storage 的 pending 队列与新库自身内容决定，
    // 这里只负责让消费方知道哪些键变了（external=true）。
    if (!newStorage)
        return;

    withPausedEmitters([&]() {
        QSet<QString> handledKeys;
        for (auto it = oldItems.constBegin(); it != oldItems.constEnd(); ++it)
        {
            handledKeys.insert(it.key());
            if (newStorage->get(it.key()) != it.value())
                emitDidChangeValue(scope, IStorageChangeEvent{it.key(), true});
        }
        const QJsonObject newItems = newStorage->items();
        for (auto it = newItems.constBegin(); it != newItems.constEnd(); ++it)
        {
            if (!handledKeys.contains(it.key()))
                emitDidChangeValue(scope, IStorageChangeEvent{it.key(), true});
        }
    });
}

} // namespace nextpilot::plotscope::storage
