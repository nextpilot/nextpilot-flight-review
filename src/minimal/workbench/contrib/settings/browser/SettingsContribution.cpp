#include "SettingsContribution.h"

#include "MinimalConfigurationService.h"
#include "SettingsEditorProvider.h"
#include "SettingsEditorWidget.h"
#include "Result.h"
#include "workbench/common/include/WorkbenchServiceIds.h"
#include "workbench/common/views/ViewRegistry.h"
#include "commands/ICommandService.h"

#include <QDebug>

namespace nextpilot::plotscope::workbench::settings {

using nextpilot::plotscope::commands::ICommandService;
using nextpilot::plotscope::foundation::Result;
using nextpilot::plotscope::instantiation::InstantiationService;

SettingsContribution::SettingsContribution() = default;

SettingsContribution::~SettingsContribution() { dispose(); }

void SettingsContribution::initialize(InstantiationService &services)
{
    auto *configuration = services.accessor().get(kConfigurationServiceId);
    auto *commands = services.accessor().get(kCommandServiceId);
    auto *editors = services.accessor().get(kEditorServiceId);
    auto *views = services.accessor().get(kViewRegistryServiceId);
    if (!configuration || !commands || !editors || !views)
    {
        qWarning() << "[SettingsContribution] 壳服务缺失，设置入口不可用";
        return;
    }

    // 先声明 customEditor，再注册 provider：ViewRegistry 要求 owner 等于声明者。
    ContributesDoc doc;
    doc.owner = QStringLiteral("core.settings");
    ContributedCustomEditor settingsDecl;
    settingsDecl.viewType = SettingsEditorProvider::viewType();
    settingsDecl.displayName = QStringLiteral("设置");
    settingsDecl.priority = -10;
    ContributedEditorSelector jsonSel;
    jsonSel.mime = QStringLiteral("application/json");
    settingsDecl.selector.append(jsonSel);
    doc.customEditors.append(settingsDecl);
    views->declare(doc);

    m_configuration = std::make_shared<MinimalConfigurationService>(*configuration);
    m_provider = std::make_unique<SettingsEditorProvider>(m_configuration);
    m_providerRegistration = views->registerEditorProvider(SettingsEditorProvider::viewType(), m_provider.get(),
                                                           QStringLiteral("core.settings"));
    if (!m_providerRegistration)
        qWarning() << "[SettingsContribution] 设置 provider 注册失败";

    commands::CommandMetadata metadata;
    metadata.id = QStringLiteral("workbench.action.openSettings");
    metadata.title = QStringLiteral("打开设置");
    metadata.category = QStringLiteral("首选项");
    metadata.provider = QStringLiteral("core.settings");
    if (!commands->addCommandMetadata(metadata))
        qWarning() << "[SettingsContribution] 命令元数据注册失败:" << metadata.id;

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
