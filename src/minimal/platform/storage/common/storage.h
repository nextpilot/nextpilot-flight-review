#pragma once

// VSCode `IStorageService`（platform/storage/common/storage.ts）的最小对位。
//
// 职责：给"运行态/窗口状态"一个键值落点，与用户设置（configuration）分开——
// 官方的 settings.json 只放用户可编辑配置，UI 运行态一律走 storage。
//
// 与官方的差异（本仓约束）：
//   - scope 四个枚举值全部沿用官方；本仓单 profile，PROFILE / APPLICATION_SHARED 与
//     APPLICATION 落同一全局库（getStorage 分支已接通，接多 profile 时再拆库）。
//   - store 不带官方第 4 个参数 `StorageTarget`：本仓没有 settings sync / 用户级跨机存储，
//     target 无消费方；等出现消费者再加。
//   - 变更事件由 AbstractStorageService 的 `didChangeValue` / `didChangeTarget` / `willSaveState`
//     信号承载（Qt signal 对位基准 Emitter）；`store` 仍不带 StorageTarget，target 映射只建骨架。
//   - flush 不带 `reason`：本仓只在关闭路径统一 flush，没有"因何保存"的分支。
//   - get 系列以空串/空对象兜底，不返回"未设置"：C++ 侧不为每个键引入 optional 返回。
// 抽象骨架 AbstractStorageService（基准 storage.ts:330）与三个事件结构在本文件后半段声明、实现见 storage.cpp；
// 实现 StorageService 在 storageService.h/.cpp（基准 platform/storage/common/storageService.ts）；
// 后端 SQLiteStorage 在 sqliteStorage.h/.cpp，落 state.vscdb + ItemTable，与基准 node 侧同介质。

#include <QHash>
#include <optional>
#include "platform/instantiation/common/instantiation.h"

#include "base/parts/storage/common/storage.h"
#include "platform/userDataProfile/common/userDataProfile.h"
#include "platform/workspace/common/workspace.h"

#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QVector>

#include <functional>
#include <optional>

namespace nextpilot::plotscope::storage {

// 对位基准 `IS_NEW_KEY`（platform/storage/common/storage.ts:16）：`isNew(scope)` 的判据键，
// 由 storage main 层在开库时写入（本仓 StorageService 对应 storageMain.ts:183-187）。
inline constexpr const char *IS_NEW_KEY = "__$__isNewStorageMarker";

// 对位基准 `StorageScope`（storage.ts:232，值沿用官方，避免语义错位）。
// 本仓单 profile：Profile / ApplicationShared 与 Application 落同一全局库（branch 骨架已接通），
// Workspace 落当前工作区库；接多 profile / 多工作区时再拆库（见 storageService.h）。
enum StorageScope
{
    ApplicationShared = -2, // 跨 profile、跨应用共享（本仓与 Application 同库）
    Application = -1,       // 跨工作区共享，落 User/globalStorage/state.vscdb
    Profile = 0,            // 用户 profile（本仓与 Application 同库）
    Workspace = 1,          // 当前工作区，落 User/workspaceStorage/<id>/state.vscdb
};

// 对位基准 `StorageTarget`（storage.ts:256）。当前无 settings sync / 跨机存储消费者，
// 保留枚举骨架不实现（AbstractStorageService 的 key-target 映射同样只建骨架）。
enum StorageTarget
{
    USER = 0,
    MACHINE = 1,
};

// 对位基准 `WillSaveStateReason`（storage.ts:20）。当前只在关闭路径统一 flush，
// 保留枚举骨架供以后区分保存原因。
enum WillSaveStateReason
{
    None = 0,
    Shutdown = 1,
};

// === 以下逐项对位 storage.ts 具名契约（带 I 前缀的基准具名，与本仓承载并存）===

// storage.ts:26 IWillSaveStateEvent。
struct IWillSaveStateEvent
{
    WillSaveStateReason reason = WillSaveStateReason::None;
};

// storage.ts:38 IStorageEntry。
struct IStorageEntry
{
    QString key;
    QJsonValue value;
    StorageScope scope = StorageScope::Workspace;
    StorageTarget target = StorageTarget::USER;
};

// storage.ts:269 IStorageValueChangeEvent。
struct IStorageValueChangeEvent
{
    StorageScope scope = StorageScope::Workspace;
    QString key;
    std::optional<StorageTarget> target;
    std::optional<bool> external;
};

// storage.ts:45 IWorkspaceStorageValueChangeEvent。
struct IWorkspaceStorageValueChangeEvent : IStorageValueChangeEvent
{
    StorageScope scope = StorageScope::Workspace;
};

// storage.ts:49 IProfileStorageValueChangeEvent。
struct IProfileStorageValueChangeEvent : IStorageValueChangeEvent
{
    StorageScope scope = StorageScope::Profile;
};

// storage.ts:53 IApplicationStorageValueChangeEvent。
struct IApplicationStorageValueChangeEvent : IStorageValueChangeEvent
{
    StorageScope scope = StorageScope::Application;
};

// storage.ts:57 IApplicationSharedStorageValueChangeEvent。
struct IApplicationSharedStorageValueChangeEvent : IStorageValueChangeEvent
{
    StorageScope scope = StorageScope::ApplicationShared;
};

// storage.ts:299 IStorageTargetChangeEvent。
struct IStorageTargetChangeEvent
{
    StorageScope scope = StorageScope::Workspace;
};

// storage.ts:309 IKeyTargets（[key:string]: StorageTarget）。
struct IKeyTargets
{
    QHash<QString, StorageTarget> targets;
};

// storage.ts:313 IStorageServiceOptions。
struct IStorageServiceOptions
{
    int flushInterval = 0;
};

// 对位基准 `IStorageEntry`（storage.ts:38），供 AbstractStorageService::storeAll 使用。
struct StorageEntry
{
    QString key;
    QJsonValue value;
    StorageScope scope = StorageScope::Workspace;
    StorageTarget target = StorageTarget::USER;
};

class IStorageService
{
public:
    virtual ~IStorageService() = default;

    virtual QString get(const QString &key, StorageScope scope, const QString &fallback = QString()) const = 0;
    virtual bool getBoolean(const QString &key, StorageScope scope, bool fallback) const = 0;
    virtual double getNumber(const QString &key, StorageScope scope, double fallback) const = 0;
    virtual QJsonObject getObject(const QString &key, StorageScope scope,
                                  const QJsonObject &fallback = QJsonObject{}) const = 0;

    // 只改内存；落盘由 flush（退出前的统一动作）负责，与官方语义一致。
    virtual void store(const QString &key, const QJsonValue &value, StorageScope scope) = 0;
    virtual void remove(const QString &key, StorageScope scope) = 0;
    virtual void flush() = 0;

    // 该 scope 本次启动前是否没有存储文件（官方 isNew，供"首次运行"分支）。
    virtual bool isNew(StorageScope scope) const = 0;
};

// 对位基准 IStorageValueChangeEvent（storage.ts:269）。
struct StorageValueChangeEvent
{
    StorageScope scope = StorageScope::Workspace;
    QString key;
    StorageTarget target = StorageTarget::USER;
    bool external = false;
};

// 对位基准 IStorageTargetChangeEvent（storage.ts:299）。
struct StorageTargetChangeEvent
{
    StorageScope scope = StorageScope::Workspace;
};

// 对位基准 IWillSaveStateEvent（storage.ts:26）。
struct WillSaveStateEvent
{
    WillSaveStateReason reason = WillSaveStateReason::None;
};

// 对位基准 AbstractStorageService extends Disposable implements IStorageService。
class AbstractStorageService : public QObject, public IStorageService
{
    Q_OBJECT
public:
    explicit AbstractStorageService(QObject *parent = nullptr);
    ~AbstractStorageService() override = default;

    // ---- 基准事件（Qt signal 承载）----
    Q_SIGNAL void didChangeValue(const StorageValueChangeEvent &event);
    Q_SIGNAL void didChangeTarget(const StorageTargetChangeEvent &event);
    Q_SIGNAL void willSaveState(const WillSaveStateEvent &event);

    // ---- IStorageService 通用实现（对位基准 AbstractStorageService 的具体方法）----
    QString get(const QString &key, StorageScope scope, const QString &fallback = QString()) const override;
    bool getBoolean(const QString &key, StorageScope scope, bool fallback) const override;
    double getNumber(const QString &key, StorageScope scope, double fallback) const override;
    QJsonObject getObject(const QString &key, StorageScope scope,
                          const QJsonObject &fallback = QJsonObject{}) const override;
    void store(const QString &key, const QJsonValue &value, StorageScope scope) override;
    void remove(const QString &key, StorageScope scope) override;
    void flush() override;
    bool isNew(StorageScope scope) const override;

    // 对位基准 storeAll(entries, external)：批量存，先暂停事件再统一发射。
    void storeAll(const QList<StorageEntry> &entries, bool external = false);

    // 对位基准 keys(scope, target?)：带 target 时按 TARGET_KEY 映射过滤（storage.ts:536-551）。
    QStringList keys(StorageScope scope) const;
    QStringList keys(StorageScope scope, StorageTarget target) const;

    // 对位基准 `hasScope(scope)`（storage.ts:202，public）：判断服务是否正持有该 profile/工作区。
    // C++ 无联合参数，用两个重载承载同一语义（承载差异）。
    virtual bool hasScope(const IAnyWorkspaceIdentifier &workspace) const = 0;
    virtual bool hasScope(const IUserDataProfile &profile) const = 0;

    // 对位基准 initialize()：模板方法，调 doInitialize() 由子类初始化后端。
    void initialize();

    // 对位基准 `switch(to, preserveData)`（storage.ts:693-706）：先发 willSaveState 让客户端落数，
    // 再按目标是 profile 还是 workspace 分派。C++ 同样两入口（重载而非联合参数）。
    void switchTo(const IUserDataProfile &to, bool preserveData);
    void switchTo(const IAnyWorkspaceIdentifier &to, bool preserveData);

protected:
    // ---- 基准 abstract 钩子（子类必须实现）----
    virtual void doInitialize() = 0;
    virtual IStorage *getStorage(StorageScope scope) const = 0;
    virtual QString getLogDetails(StorageScope scope) const = 0;
    virtual void switchToProfile(const IUserDataProfile &toProfile, bool preserveData) = 0;
    virtual void switchToWorkspace(const IAnyWorkspaceIdentifier &toWorkspace, bool preserveData) = 0;

    // ---- 基准 protected 骨架（当前实现范围见文件头注释）----
    virtual bool shouldFlushWhenIdle() const { return true; }
    void stopFlushWhenIdle();
    void emitDidChangeValue(StorageScope scope, const IStorageChangeEvent &event);
    void emitWillSaveState(WillSaveStateReason reason);
    // 对位基准 updateKeyTarget(key, scope, target | undefined, external)：target 为空表示从映射里删除。
    void updateKeyTarget(const QString &key, StorageScope scope, std::optional<StorageTarget> target,
                         bool external = false);
    // 对位基准 getKeyTargets(scope)：按 scope 缓存，TARGET_KEY 变更时失效（storage.ts:553-620）。
    QJsonObject getKeyTargets(StorageScope scope) const;

    // 对位基准 `canSwitchProfile(from, to)`（storage.ts:707-719）：同 id 或都用默认存储时不必切。
    static bool canSwitchProfile(const IUserDataProfile &from, const IUserDataProfile &to);
    // 对位基准 `switchData(oldItems, newStorage, scope)`（storage.ts:721+）：把旧值搬进新 storage，
    // 暂停 emitter 后逐键重发变更事件。
    void switchData(const QMap<QString, QString> &oldItems, IStorage *newStorage, StorageScope scope);

protected:
    // 对位基准 PauseableEmitter 的 pause/resume：批量变更期间暂停事件。
    void withPausedEmitters(const std::function<void()> &fn);

private:
    // 对位基准 PauseableEmitter（base/common/event.ts:1544-1593）：暂停计数 + 事件队列，
    // resume 到 0 时按入队顺序逐个 fire（基准默认不带 merge 函数，所以是延迟而不是合并）。
    int m_emitPauseCount = 0;
    QVector<StorageValueChangeEvent> m_valueEventQueue;
    QVector<StorageTargetChangeEvent> m_targetEventQueue;
    void fireValueEvent(const StorageValueChangeEvent &event);
    void fireTargetEvent(const StorageTargetChangeEvent &event);

    // 对位基准四个 scope 的 keyTargets 缓存（`_applicationKeyTargets` 等）。
    mutable QHash<int, QJsonObject> m_keyTargetsCache;
    bool m_initialized = false;
};

// storage.ts:757 InMemoryStorageService extends AbstractStorageService。
// 本仓 AbstractStorageService 已具备内存语义，此处以独立具名类承载基准的内存存储服务。
class InMemoryStorageService : public AbstractStorageService
{
public:
    explicit InMemoryStorageService(QObject *parent = nullptr) : AbstractStorageService(parent) {}
};

} // namespace nextpilot::plotscope::storage

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<storage::IStorageService>
{
    static QString value() { return QStringLiteral("storageService"); }
};
} // namespace nextpilot::plotscope::instantiation

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::storage::IStorageService>
    StorageService{"storageService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
