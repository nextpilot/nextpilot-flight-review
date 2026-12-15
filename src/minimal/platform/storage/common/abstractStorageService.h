#pragma once

// 对位 VSCode `platform/storage/common/storage.ts:330 AbstractStorageService`。
// 基准把这个类作为 IStorageService 的通用实现骨架：get/getBoolean/getNumber/getObject/
// store/remove/keys/storeAll/flush/initialize 的具体逻辑都在这里，全部经 getStorage(scope)
// 转发给后端 IStorage；子类只实现少数钩子（doInitialize/getStorage/getLogDetails/switch*）。
//
// 本仓 1:1 承载结构与契约；C++ 适配点：
//   - 基准 Promise 异步 → 同步返回（headless 单线程）
//   - 基准 Emitter/事件 → Qt signal（onDidChangeValue/onDidChangeTarget/onWillSaveState）
//   - 基准 Disposable → QObject 父子生命周期
//
// 当前实现范围（用户裁定：骨架先立，功能不全用注释标明，以后接后端不改结构）：
//   - 已实现：get 系列 / store / remove / keys / storeAll / flush / initialize 骨架，
//     经 getStorage(scope) 转发；事件信号已声明。
//   - 未实现（骨架保留，无消费者）：key-target 映射（StorageTarget）、空闲调度 flushWhenIdle、
//     switchToProfile/switchToWorkspace、onDidChangeTarget 的触发。PROFILE/ApplicationShared
//     scope 的后端由子类决定，当前 FileStorage 子类只提供 Application/Workspace。

#include "platform/storage/common/storage.h"
#include "platform/userDataProfile/common/userDataProfile.h"
#include "platform/workspace/common/workspace.h"
#include "base/parts/storage/common/storage.h"

#include <QHash>
#include <QJsonObject>
#include <QVector>

#include <optional>
#include <QJsonValue>
#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>

namespace nextpilot::plotscope::storage {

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
    // C++ 无联合参数，用两个重载承载同一语义（§3.1 承载差异）。
    virtual bool hasScope(const IAnyWorkspaceIdentifier &workspace) const = 0;
    virtual bool hasScope(const IUserDataProfile &profile) const = 0;

    // 对位基准 initialize()：模板方法，调 doInitialize() 由子类初始化后端。
    void initialize();

    // 对位基准 `switch(to, preserveData)`（storage.ts:693-706）：先发 willSaveState 让客户端落数，
    // 再按目标是 profile 还是 workspace 分派。C++ 同样两入口（重载而非联合参数，见 §3.1）。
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

} // namespace nextpilot::plotscope::storage
