#include "SettingsContribution.h"

#include "MinimalConfigurationService.h"
#include "SettingsEditorProvider.h"
#include "SettingsEditorWidget.h"
#include "Result.h"
#include "workbench/common/include/WorkbenchServiceIds.h"
#include "IExtensionService.h"
#include "workbench/common/views/ViewRegistry.h"
#include "commands/ICommandService.h"

#include <QDebug>

namespace nextpilot::plotscope::workbench::settings {

using nextpilot::plotscope::commands::ICommandService;
using nextpilot::plotscope::foundation::Result;
using nextpilot::plotscope::instantiation::InstantiationService;

SettingsContribution::SettingsContribution(std::shared_ptr<MinimalConfigurationService> configuration)
    : m_configuration(std::move(configuration))
{
}

SettingsContribution::~SettingsContribution() { dispose(); }

void SettingsContribution::initialize(InstantiationService &services)
{
    auto *commands = services.accessor().get(kCommandServiceId);
    auto *editors = services.accessor().get(kEditorServiceId);
    auto *views = services.accessor().get(kViewRegistryServiceId);
    if (!commands || !editors || !views)
    {
        qWarning() << "[SettingsContribution] 壳服务缺失，设置入口不可用";
        return;
    }

    if (!m_configuration)
    {
        qWarning() << "[SettingsContribution] 配置声明服务缺失，设置页不可用";
        return;
    }
    m_provider = std::make_unique<SettingsEditorProvider>(m_configuration);
    m_providerRegistration = views->registerEditorProvider(SettingsEditorProvider::viewType(), m_provider.get(),
                                                           QStringLiteral("core.settings"));
    if (!m_providerRegistration)
        qWarning() << "[SettingsContribution] 设置 provider 注册失败";

    if (!commands->registerCommand(QStringLiteral("workbench.action.openSettings"), [editors](const QVariantMap &args) {
            ResourceRef ref{QStringLiteral("settings:"), QStringLiteral("application/json"), QStringLiteral("设置")};
            QWidget *page = editors->openEditor(SettingsEditorProvider::viewType(), ref);
            if (!page)
                return nextpilot::plotscope::foundation::Result<QVariant>(nextpilot::plotscope::foundation::Error{
                    QStringLiteral("NoView"), QStringLiteral("设置编辑器未能打开")});

            const QString section = args.value(QStringLiteral("section")).toString();
            if (!section.isEmpty())
            {
                auto *settings = qobject_cast<SettingsEditorWidget *>(page);
                if (!settings || !settings->focusSection(section))
                    return Result<QVariant>(nextpilot::plotscope::foundation::Error{
                        QStringLiteral("FocusFailed"), QStringLiteral("设置分组聚焦失败")});
            }
            return Result<QVariant>(QVariant(true));
        }))
        qWarning() << "[SettingsContribution] 命令注册失败: workbench.action.openSettings";
}

void SettingsContribution::dispose()
{
    m_providerRegistration.reset(); // 先从 registry 移除借用引用
    m_provider.reset();             // 再销毁 provider，避免裸指针悬空
    m_configuration.reset();
}

} // namespace nextpilot::plotscope::workbench::settings
