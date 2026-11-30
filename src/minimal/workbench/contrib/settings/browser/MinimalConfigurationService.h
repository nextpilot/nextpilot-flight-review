#pragma once

// minimal 壳内的 IConfigurationService 最小实现：声明面只来自内置 core.settings 组，
// 持久化直接走 ConfigurationService 的完整键；不引入 ExtensionRegistry / SettingsStore。
// 对位 VSCode workbench/contrib/settings 的轻量配置宿主，够 minimal 自用即可。

#include "IConfigurationService.h"

#include <QList>
#include "configuration/ConfigurationService.h"

namespace nextpilot::plotscope::workbench::settings {

class MinimalConfigurationService final : public nextpilot::plotscope::workbench::IConfigurationService
{
public:
    explicit MinimalConfigurationService(nextpilot::plotscope::configuration::ConfigurationService &settings);

    QList<nextpilot::plotscope::workbench::ConfigurationSpec> configurations() const override;
    void setUserValue(const QString &key, const QJsonValue &value) override;
    void setWorkspaceValue(const QString &key, const QJsonValue &value) override;
    void setDocumentValue(const QString &key, const QJsonValue &value) override;
    QJsonValue effectiveValue(const QString &key) const override;
    nextpilot::plotscope::workbench::ConfigurationInspect inspect(const QString &key) const override;
    void reset(const QString &key) override;
    QList<nextpilot::plotscope::workbench::IConfigurationService::Diagnostic> diagnostics() const override;

private:
    nextpilot::plotscope::configuration::ConfigurationService &m_settings;
    QList<nextpilot::plotscope::workbench::ConfigurationSpec> m_specs;
};

} // namespace nextpilot::plotscope::workbench::settings
