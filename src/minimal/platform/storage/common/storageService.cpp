#include "platform/storage/common/storageService.h"

#include <QDir>
#include <QFileInfo>

namespace nextpilot::plotscope::storage {

namespace {

const QString kStateDatabaseName = QStringLiteral("state.vscdb");

// 对位 storageMain.ts:298：`join(profile.globalStorageHome, 'state.vscdb')`
// （ProfileStorageMain 与 ApplicationStorageMain 同基类同 path）。
QString profileStorageDatabasePath(const IUserDataProfile &profile)
{
    if (profile.globalStorageHome.isEmpty())
        return QString();
    return QDir(profile.globalStorageHome).filePath(kStateDatabaseName);
}

// 对位 storageMain.ts:429：<workspaceStorageHome>/<workspace.id>/state.vscdb，
// 其中 workspaceStorageHome = <userDataDir>/User/workspaceStorage。
QString workspaceStorageFolderPath(const QString &userDataDir, const IAnyWorkspaceIdentifier &workspace)
{
    if (userDataDir.isEmpty() || workspace.id.isEmpty())
        return QString();
    return QDir(userDataDir).filePath(QStringLiteral("User/workspaceStorage/") + workspace.id);
}

QString workspaceStorageDatabasePath(const QString &userDataDir, const IAnyWorkspaceIdentifier &workspace)
{
    const QString folder = workspaceStorageFolderPath(userDataDir, workspace);
    if (folder.isEmpty())
        return QString();
    return QDir(folder).filePath(kStateDatabaseName);
}

// 对位 storageMain.ts:459-473 `prepareWorkspaceStorageFolder`：判**目录**是否存在，
// 不存在才建目录并返回 wasCreated=true（基准同时写 workspace.json 元数据；
// 空窗口没有 folder/workspace 字段，基准 `ensureWorkspaceStorageFolderMeta` 也不会写文件）。
bool prepareWorkspaceStorageFolder(const QString &userDataDir, const IAnyWorkspaceIdentifier &workspace)
{
    const QString folder = workspaceStorageFolderPath(userDataDir, workspace);
    if (folder.isEmpty())
        return false;
    if (QFileInfo::exists(folder))
        return false;
    QDir().mkpath(folder);
    return true;
}

// 对位 storageMainService.ts:203：`join(appSharedDataHome, 'sharedStorage')`；
// 本仓无独立 shared-data-dir，appSharedDataHome 即 userDataDir。
QString applicationSharedStorageFolderPath(const QString &userDataDir)
{
    if (userDataDir.isEmpty())
        return QString();
    return QDir(userDataDir).filePath(QStringLiteral("sharedStorage"));
}

// 对位 storageMain.ts:404-420 `prepareStorageFolder`：判**目录**是否存在。
bool prepareApplicationSharedStorageFolder(const QString &userDataDir)
{
    const QString folder = applicationSharedStorageFolderPath(userDataDir);
    if (folder.isEmpty())
        return false;
    if (QFileInfo::exists(folder))
        return false;
    QDir().mkpath(folder);
    return true;
}

} // namespace

StorageService::StorageService(const QString &userDataDir, const IUserDataProfile &profile,
                               const IAnyWorkspaceIdentifier &workspace, QObject *parent)
    : AbstractStorageService(parent), m_userDataDir(userDataDir), m_workspace(workspace)
{
    // 对位 storageService.ts:88-95 的装配顺序：application 先建，随后 createProfileStorage /
    // createWorkspaceStorage；每个 Storage 的 onDidChangeStorage 挂到对应 scope。
    m_applicationDatabase = new SQLiteStorageDatabase(profileStorageDatabasePath(profile), this);
    m_applicationStorage = new Storage(m_applicationDatabase, IStorageOptions{}, this);
    connect(m_applicationStorage, &IStorage::didChangeStorage, this,
            [this](const IStorageChangeEvent &e) { emitDidChangeValue(StorageScope::Application, e); });
    m_applicationStorage->init();
    updateIsNew(m_applicationStorage);

    createApplicationSharedStorage();
    createProfileStorage(profile);
    createWorkspaceStorage();
}

void StorageService::updateIsNew(IStorage *storage)
{
    // 对位 storageService.ts:171-182 `updateIsNew`：
    //   getBoolean(IS_NEW_KEY) === undefined → set(IS_NEW_KEY, true)
    //   getBoolean(IS_NEW_KEY) === true      → set(IS_NEW_KEY, false)
    //   其余                                 → 不动
    // 基准 base Storage.getBoolean 只把 'true' 判真，其余判假；只有"键不存在"才回 undefined。
    if (!storage)
        return;
    const QString markerKey = QString::fromLatin1(IS_NEW_KEY);
    const bool exists = storage->encodedItems().contains(markerKey);
    const QString raw = storage->get(markerKey);

    if (!exists)
        storage->set(markerKey, true);
    else if (raw == QStringLiteral("true"))
        storage->set(markerKey, false);
}

void StorageService::createApplicationSharedStorage()
{
    // 对位 storageMain.ts:360-410 `ApplicationSharedStorageMain.doCreate`。
    const bool wasCreated = prepareApplicationSharedStorageFolder(m_userDataDir);
    const QString folder = applicationSharedStorageFolderPath(m_userDataDir);
    const QString path = folder.isEmpty() ? QString() : QDir(folder).filePath(kStateDatabaseName);

    m_applicationSharedDatabase = new SQLiteStorageDatabase(path, this);
    auto *storage =
        new MigratingStorage(m_applicationSharedDatabase,
                             wasCreated ? IStorageOptions{StorageHint::StorageDoesNotExist} : IStorageOptions{}, this);
    // 基准 `setFallbackStorage(applicationStorage.storage, false)`：可写回退，命中后从 application 删键。
    storage->setFallbackStorage(m_applicationStorage, false);
    storage->init();
    updateIsNew(storage);

    m_applicationSharedStorage = storage;
    connect(m_applicationSharedStorage, &IStorage::didChangeStorage, this,
            [this](const IStorageChangeEvent &e) { emitDidChangeValue(StorageScope::ApplicationShared, e); });
}

void StorageService::createProfileStorage(const IUserDataProfile &profile)
{
    // 对位 storageService.ts:124-157 `createProfileStorage`。
    m_profile = profile;

    if (profile.isUsingDefaultStorage())
    {
        // 默认 profile 的 profile storage 就是 application storage，不重复建库（基准同样复用）。
        m_profileStorage = m_applicationStorage;
        connect(m_profileStorage, &IStorage::didChangeStorage, this,
                [this](const IStorageChangeEvent &e) { emitDidChangeValue(StorageScope::Profile, e); });
        return;
    }

    m_profileDatabase = new SQLiteStorageDatabase(profileStorageDatabasePath(m_profile), this);
    m_profileStorage = new Storage(m_profileDatabase, IStorageOptions{}, this);
    connect(m_profileStorage, &IStorage::didChangeStorage, this,
            [this](const IStorageChangeEvent &e) { emitDidChangeValue(StorageScope::Profile, e); });
    m_profileStorage->init();
    updateIsNew(m_profileStorage);
}

void StorageService::createWorkspaceStorage()
{
    // 对位 storageService.ts:159-169 `createWorkspaceStorage`。
    const bool wasCreated = prepareWorkspaceStorageFolder(m_userDataDir, m_workspace);

    m_workspaceDatabase = new SQLiteStorageDatabase(workspaceStorageDatabasePath(m_userDataDir, m_workspace), this);
    // 新建库传 STORAGE_DOES_NOT_EXIST，跳过整库读（storage.ts:199-216）。
    m_workspaceStorage = new Storage(
        m_workspaceDatabase, wasCreated ? IStorageOptions{StorageHint::StorageDoesNotExist} : IStorageOptions{}, this);
    connect(m_workspaceStorage, &IStorage::didChangeStorage, this,
            [this](const IStorageChangeEvent &e) { emitDidChangeValue(StorageScope::Workspace, e); });
    m_workspaceStorage->init();
    updateIsNew(m_workspaceStorage);
}

void StorageService::doInitialize()
{
    // 对位基准 doInitialize：Storage 在构造期已 init，此处幂等。
}

IStorage *StorageService::getStorage(StorageScope scope) const
{
    // 对位 storageService.ts:186-201 `getStorage`：四个 scope 各回各的后端。
    // APPLICATION_SHARED 与 APPLICATION 同后端：本仓未做基准的 MigratingStorage 共享库，已知差异。
    switch (scope)
    {
        case StorageScope::ApplicationShared: return m_applicationSharedStorage;
        case StorageScope::Application: return m_applicationStorage;
        case StorageScope::Profile: return m_profileStorage;
        case StorageScope::Workspace: return m_workspaceStorage;
        default: return nullptr;
    }
}

QString StorageService::getLogDetails(StorageScope scope) const
{
    switch (scope)
    {
        case StorageScope::ApplicationShared: return QStringLiteral("sqlite (applicationShared)");
        case StorageScope::Application: return QStringLiteral("sqlite (application)");
        case StorageScope::Profile: return QStringLiteral("sqlite (profile)");
        case StorageScope::Workspace: return QStringLiteral("sqlite (workspace)");
        default: return QString();
    }
}

bool StorageService::hasScope(const IAnyWorkspaceIdentifier &workspace) const
{
    // 对位基准 hasScope（storage.ts:202）：`this.workspace.id === scope.id`。
    return m_workspace.id == workspace.id;
}

bool StorageService::hasScope(const IUserDataProfile &profile) const
{
    // 对位基准 hasScope：`this.profileStorageProfile.id === scope.id`。
    return m_profile.id == profile.id;
}

void StorageService::switchToProfile(const IUserDataProfile &toProfile, bool preserveData)
{
    // 对位 storageService.ts:207-226 switchToProfile。
    if (!canSwitchProfile(m_profile, toProfile))
        return;

    const QMap<QString, QString> oldItems = m_profileStorage->encodedItems();

    // 旧 profile storage 与 application storage 是同一个时不关库（基准同样特判）。
    if (m_profileStorage != m_applicationStorage)
    {
        m_profileStorage->close();
        delete m_profileStorage;
        m_profileStorage = nullptr;
        delete m_profileDatabase;
        m_profileDatabase = nullptr;
    }

    createProfileStorage(toProfile);

    // preserveData 在基准 1.148.0 里是未使用参数，这里同样不读，保留形参对齐签名。
    Q_UNUSED(preserveData);
    switchData(oldItems, m_profileStorage, StorageScope::Profile);
}

void StorageService::switchToWorkspace(const IAnyWorkspaceIdentifier &toWorkspace, bool preserveData)
{
    // 对位 storageService.ts:228-241 switchToWorkspace。
    const QMap<QString, QString> oldItems = m_workspaceStorage->encodedItems();

    m_workspaceStorage->close();
    delete m_workspaceStorage;
    m_workspaceStorage = nullptr;
    delete m_workspaceDatabase;
    m_workspaceDatabase = nullptr;

    m_workspace = toWorkspace;
    createWorkspaceStorage();

    Q_UNUSED(preserveData);
    switchData(oldItems, m_workspaceStorage, StorageScope::Workspace);
}

bool StorageService::isNew(StorageScope scope) const
{
    // 对位基准 AbstractStorageService.isNew（storage.ts:629）：`getBoolean(IS_NEW_KEY, scope) === true`。
    return getBoolean(QString::fromLatin1(IS_NEW_KEY), scope, false);
}

} // namespace nextpilot::plotscope::storage
