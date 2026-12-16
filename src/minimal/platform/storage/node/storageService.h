#pragma once

// 对位 VSCode `platform/storage/common/storageService.ts` 的具体 StorageService 子类：
// 继承 AbstractStorageService（storage.ts:330），只实现基准的 abstract 钩子；
// 通用 get/store/remove/keys/flush 全在基类。本类持有 Application/Workspace 两个 `Storage`
// 内存层（对位基准子类持有的多个 IStorage），每个 `Storage` 背后是 `SQLiteStorageDatabase`。
//
// 载层归 node：本类直接构造 `SQLiteStorageDatabase`（base/parts/storage/node），骨架
// AbstractStorageService 与 IStorage 都在通用侧，只有这一层落盘，故不与通用逻辑同目录。
//
// 库落点对位基准 `platform/storage/electron-main/storageMain.ts`：
//   - application / application_shared / profile：<userDataDir>/User/globalStorage/state.vscdb
//   - workspace：<userDataDir>/User/workspaceStorage/<workspaceId>/state.vscdb
// 本仓单 profile、空窗口工作区：profile 与 application_shared 落同一全局库；
// 空窗口的 workspace.id 对位 workspace.ts:156 的 'empty-window'（不是自造目录名）。
//
// `isNew(scope)` 对位 `AbstractStorageService.isNew`：读 `IS_NEW_KEY` 标记，不看文件是否存在。

#include "platform/storage/common/storage.h"
#include "base/parts/storage/node/storage.h"
#include "base/parts/storage/common/storage.h"

namespace nextpilot::plotscope::storage {

class StorageService final : public AbstractStorageService
{
    Q_OBJECT
public:
    // `userDataDir` 用于 workspaceStorageHome（<userDataDir>/User/workspaceStorage），
    // `profile` 提供 globalStorageHome，`workspace` 提供 workspace.id（storageMain.ts:294/429）。
    StorageService(const QString &userDataDir, const IUserDataProfile &profile,
                   const IAnyWorkspaceIdentifier &workspace, QObject *parent = nullptr);
    ~StorageService() override = default;

    bool isNew(StorageScope scope) const override;

    // 对位基准 hasScope（storage.ts:202，public）。
    bool hasScope(const IAnyWorkspaceIdentifier &workspace) const override;
    bool hasScope(const IUserDataProfile &profile) const override;

protected:
    // 对位基准 abstract 钩子。
    void doInitialize() override;
    IStorage *getStorage(StorageScope scope) const override;
    QString getLogDetails(StorageScope scope) const override;
    void switchToProfile(const IUserDataProfile &toProfile, bool preserveData) override;
    void switchToWorkspace(const IAnyWorkspaceIdentifier &toWorkspace, bool preserveData) override;

private:
    // 对位 storageService.ts:171 `updateIsNew(storage)`：首开写 true，之后翻 false。
    static void updateIsNew(IStorage *storage);
    // 对位 storageService.ts:124 `createProfileStorage(profile)`：默认 profile 复用 application storage。
    void createProfileStorage(const IUserDataProfile &profile);
    // 对位 storageService.ts:159 `createWorkspaceStorage()`：按 workspace.id 建库。
    void createWorkspaceStorage();
    // 对位 storageMainService.ts:200-209 `createApplicationSharedStorage()`：
    // 独立目录 `sharedStorage/state.vscdb`，用 MigratingStorage 以 application 库做回退。
    void createApplicationSharedStorage();

    QString m_userDataDir;
    IUserDataProfile m_profile;
    IAnyWorkspaceIdentifier m_workspace;

    SQLiteStorageDatabase *m_applicationDatabase = nullptr;
    SQLiteStorageDatabase *m_applicationSharedDatabase = nullptr;
    SQLiteStorageDatabase *m_profileDatabase = nullptr;
    SQLiteStorageDatabase *m_workspaceDatabase = nullptr;
    IStorage *m_applicationStorage = nullptr;
    IStorage *m_applicationSharedStorage = nullptr;
    // 默认 profile 下与 m_applicationStorage 是同一对象（基准 storageService.ts:133-147）。
    IStorage *m_profileStorage = nullptr;
    IStorage *m_workspaceStorage = nullptr;
};

} // namespace nextpilot::plotscope::storage
