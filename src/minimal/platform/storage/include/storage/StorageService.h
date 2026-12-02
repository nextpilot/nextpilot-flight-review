#pragma once

#include "storage/IStorageService.h"

#include <QJsonObject>
#include <QJsonValue>
#include <QString>

namespace nextpilot::plotscope::storage {

// 本机 JSON 文件实现：<userDataDir>/state/application.json 与 workspace.json。
// 构造时整份读入内存，flush 时 QSaveFile 原子替换（崩溃不落半截文件）。
// 与官方 NativeStorageService（SQLite）同语义、不同介质；scope 只保留 Application/Workspace，
// 少 PROFILE/APPLICATION_SHARED，差异见 IStorageService.h 头注释。
class StorageService final : public IStorageService
{
public:
    // 目录由组合根从 environment 服务取后注入（与官方构造注入 environmentService 同义，
    // 但本仓不在服务内部反向依赖 platform 服务）。
    explicit StorageService(const QString &userDataDir);

    QString get(const QString &key, StorageScope scope, const QString &fallback = QString()) const override;
    bool getBoolean(const QString &key, StorageScope scope, bool fallback) const override;
    double getNumber(const QString &key, StorageScope scope, double fallback) const override;
    QJsonObject getObject(const QString &key, StorageScope scope,
                          const QJsonObject &fallback = QJsonObject{}) const override;

    void store(const QString &key, const QJsonValue &value, StorageScope scope) override;
    void remove(const QString &key, StorageScope scope) override;
    void flush() override;
    bool isNew(StorageScope scope) const override;

private:
    QString filePath(StorageScope scope) const;
    QJsonObject load(StorageScope scope, bool *missing) const;

    QString m_stateDir;
    QJsonObject m_data[2]; // 下标与枚举值无关，由 indexOf(scope) 显式映射：0 = Application、1 = Workspace
    bool m_isNew[2] = {true, true};
};

} // namespace nextpilot::plotscope::storage
