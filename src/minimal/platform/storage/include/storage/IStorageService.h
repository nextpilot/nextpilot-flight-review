#pragma once

// VSCode `IStorageService`（platform/storage/common/storage.ts）的最小对位。
//
// 职责：给"运行态/窗口状态"一个键值落点，与用户设置（configuration）分开——
// 官方的 settings.json 只放用户可编辑配置，UI 运行态一律走 storage。
//
// 与官方的差异（本仓约束）：
//   - scope 沿用官方值 APPLICATION = -1 / WORKSPACE = 1；本仓无多 profile 与跨应用共享存储，
//     故不提供 PROFILE(0) 与 APPLICATION_SHARED(-2)，也不预留空枚举。
//   - store 不带官方第 4 个参数 `StorageTarget`：本仓没有 settings sync / 用户级跨机存储，
//     target 无消费方；等出现消费者再加。
//   - 未提供 onDidChangeValue 事件：当前无消费者，等出现消费者再加（不给空壳 API）。
//   - flush 不带 `reason`：本仓只在关闭路径统一 flush，没有"因何保存"的分支。
//   - get 系列以空串/空对象兜底，不返回"未设置"：C++ 侧不为每个键引入 optional 返回。
//   - 官方 node 侧落 SQLite；本仓用 JSON 文件，属存储介质差异，不改变键值语义。

#include "ServiceIdentifier.h"

#include <QJsonObject>
#include <QJsonValue>
#include <QString>

namespace nextpilot::plotscope::storage {

// 对位官方 `StorageScope`（值沿用官方，避免以后接 profile/shared 时语义错位）：
// APPLICATION 跨工作区共享，WORKSPACE 只属于当前工作区（当前实现是单工作区落点，
// Workspace 数据落一个 workspace.json；多工作区时再按工作区拆文件）。
enum StorageScope
{
    Application = -1,
    Workspace = 1,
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

} // namespace nextpilot::plotscope::storage

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<storage::IStorageService>
{
    static QString value() { return QStringLiteral("vscode.storage"); }
};
} // namespace nextpilot::plotscope::instantiation
