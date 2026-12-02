#pragma once

// minimal 壳内的 IConfigurationService 最小实现：声明面只来自内置 core.settings 组，
// 持久化直接走 ConfigurationService 的完整键；不引入 ExtensionRegistry / SettingsStore。
// 对位 VSCode workbench/contrib/settings 的轻量配置宿主，够 minimal 自用即可。

#include "IConfigurationService.h"

#include <QHash>
#include <QList>
#include "platform/configuration/common/ConfigurationService.h"

namespace nextpilot::plotscope::workbench::settings {

class ConfigurationService final : public nextpilot::plotscope::workbench::IConfigurationService
{
public:
    explicit ConfigurationService(nextpilot::plotscope::configuration::ConfigurationService &settings);

    // 扩展 manifest 的 contributes.configuration 声明面。owner 用于卸载时整批撤。
    void declare(const QString &owner, const QList<nextpilot::plotscope::workbench::ConfigurationNode> &specs);
    void undeclare(const QString &owner);

    QList<nextpilot::plotscope::workbench::ConfigurationNode> configurations() const override;
    void setUserValue(const QString &key, const QJsonValue &value) override;
    void setWorkspaceValue(const QString &key, const QJsonValue &value) override;
    void setDocumentValue(const QString &key, const QJsonValue &value) override;
    QJsonValue effectiveValue(const QString &key) const override;
    nextpilot::plotscope::workbench::ConfigurationInspect inspect(const QString &key) const override;
    void reset(const QString &key) override;
    QList<nextpilot::plotscope::workbench::IConfigurationService::Diagnostic> diagnostics() const override;

private:
    nextpilot::plotscope::configuration::ConfigurationService &m_settings;
    QList<nextpilot::plotscope::workbench::ConfigurationNode> m_specs;
    QHash<QString, QList<nextpilot::plotscope::workbench::ConfigurationNode>> m_extensionSpecs;
};

} // namespace nextpilot::plotscope::workbench::settings
