#pragma once

// minimal 壳内的 IConfigurationService 最小实现：声明面只来自内置 core.settings 组，
// 持久化直接走 ConfigurationService 的完整键；不引入 ExtensionRegistry / SettingsStore。
// 对位 VSCode workbench/contrib/settings 的轻量配置宿主，够 minimal 自用即可。

#include "platform/configuration/common/configuration.h"
#include "platform/instantiation/common/instantiation.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>

// VSCode `platform/configuration/common/configurationService.ts` 的 ConfigurationService 实现：
// app 唯一持久化出口。接口与数据结构留在 configuration.h，实现落这里（第四节 #4）。
namespace nextpilot::plotscope::configuration {

// 分层键空间：完整键 = "<scope前缀>/<相对路径>"（app/theme、ws/window/geometry）。
// QVariant 承载，只落 JSON 可序列化类型；写入发 changed(scope,key)；QSaveFile 原子落盘。
// 不存 QWidget、不知道"恢复"——只存取，恢复是上层编排。
class ConfigurationService : public QObject
{
    Q_OBJECT
public:
    // filePath 为空时使用内存存储（测试与 headless 用）。
    explicit ConfigurationService(const QString &filePath = QString(), QObject *parent = nullptr);

    // --- 原始读写 ---
    QVariant value(const QString &key, const QVariant &defaultValue = {}) const;
    void setValue(const QString &key, const QVariant &value);
    void remove(const QString &key);
    bool contains(const QString &key) const;
    QStringList keys() const;
    QStringList keysIn(ConfigurationScope scope) const;

    // --- 作用域便捷读写（自动拼前缀）---
    QString scopedKey(ConfigurationScope scope, const QString &relative) const;
    QVariant scopedValue(ConfigurationScope scope, const QString &relative, const QVariant &defaultValue = {}) const;
    void setScopedValue(ConfigurationScope scope, const QString &relative, const QVariant &value);
    void removeScoped(ConfigurationScope scope, const QString &relative);

    // --- JSON 块（复杂结构走这里：布局、曲线属性）---
    bool setJson(ConfigurationScope scope, const QString &relative, const QJsonObject &object);
    QJsonObject json(ConfigurationScope scope, const QString &relative) const;

    // --- 落盘 ---
    bool flush(QString *err = nullptr); // 原子写盘
    void load();                        // 从磁盘读入
    QString filePath() const { return m_filePath; }
    bool isPersistent() const { return !m_filePath.isEmpty(); }

Q_SIGNALS:
    // 任一键变化（scope 为该键所属作用域；跨作用域时取首个匹配）。
    void changed(int scope, const QString &key);
    void flushed();
    // 对位基准 onDidChangeConfiguration 的全量重载路径：外部改 settings.json 后
    // reloadConfiguration 从磁盘重读并广播，令设置页等订阅者刷新生效值。
    void reloaded();

private:
    void loadFromDisk();
    bool saveToDisk(QString *err) const;

    QString m_filePath;
    QHash<QString, QVariant> m_values;
};

// 对位基准 configurationService.ts:190 ConfigurationEditing（私有写队列类）。
// 基准经 Queue<void> 串行化对 settings.json 的 JSONPath 写入（write/doWriteConfiguration/
// getEdits/formattingOptions）。本仓以 QSaveFile 原子整文件写盘，无 IFileService/JSONPath/
// 文本 Edit 对位物；保留具名类与 write 入口，内部机制按下列承载差异裁剪：
//   - Queue<void>（串行写队列）→ 本仓直写（QObject 单线程调用点串行）；
//   - JSONPath → QStringList（点号路径段）；
//   - fileService.readFile/writeFile + applyEdits → QSaveFile 整文件覆写；
//   - formattingOptions（eol/insertSpaces/tabSize）→ 由落盘层按平台决定。
class ConfigurationEditing
{
public:
    explicit ConfigurationEditing(const QString &settingsPath) : m_settingsPath(settingsPath) {}

    // 对位基准 write(path: JSONPath, value: unknown): Promise<void>；同步返回 bool 承载。
    bool write(const QStringList &path, const QVariant &value);

private:
    QString m_settingsPath;
};

} // namespace nextpilot::plotscope::configuration

namespace nextpilot::plotscope::workbench::settings {

class ConfigurationService final : public nextpilot::plotscope::workbench::IConfigurationService
{
public:
    explicit ConfigurationService(nextpilot::plotscope::configuration::ConfigurationService &settings);

    // 扩展 manifest 的 contributes.configuration 声明面。owner 用于卸载时整批撤。
    void declare(const QString &owner, const QList<nextpilot::plotscope::workbench::IConfigurationNode> &specs);
    void undeclare(const QString &owner);

    // === 对位基准 IConfigurationService 契约（C++ 承载形式）===
    std::unique_ptr<base::IDisposable>
    onDidChangeConfiguration(std::function<void(const IConfigurationChangeEvent &)> listener) override;
    QJsonValue getValue(const QString &section) const override;
    void updateValue(const QString &key, const QJsonValue &value) override;
    void updateValue(const QString &key, const QJsonValue &value, ConfigurationTarget target) override;
    IConfigurationValue<QJsonValue> inspect(const QString &key) const override;
    void reloadConfiguration(ConfigurationTarget target = ConfigurationTarget::User) override;
    QStringList keys() const override;
    QJsonObject getConfigurationData() const override;

    // === 已登记功能裁剪/声明面附加（基准无同名成员）===
    QList<nextpilot::plotscope::workbench::IConfigurationNode> configurations() const override;
    QList<nextpilot::plotscope::workbench::IConfigurationService::Diagnostic> diagnostics() const override;

private:
    // 单键复位：清三层覆盖（基准用 updateValue(key, Undefined) 承载本仓 reset 语义）。
    void reset(const QString &key);

    nextpilot::plotscope::configuration::ConfigurationService &m_settings;
    QList<nextpilot::plotscope::workbench::IConfigurationNode> m_specs;
    QHash<QString, QList<nextpilot::plotscope::workbench::IConfigurationNode>> m_extensionSpecs;
};

} // namespace nextpilot::plotscope::workbench::settings

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<
    ::nextpilot::plotscope::workbench::settings::ConfigurationService>
    ConfigSpecs{"settings.config.specs"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
