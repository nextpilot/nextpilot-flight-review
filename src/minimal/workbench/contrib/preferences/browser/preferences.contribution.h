#pragma once

#include "workbench/common/contributions.h"
#include "workbench/services/extensions/common/extensionDescriptionRegistry.h"
#include "base/common/lifecycle.h"
#include "platform/configuration/common/configuration.h"
#include "platform/instantiation/common/instantiation.h"

#include <QString>

#include <memory>
#include <vector>

namespace nextpilot::plotscope::base {
class IDisposable;
}
namespace nextpilot::plotscope::commands {
class ICommandService;
}
namespace nextpilot::plotscope::workbench {
class CustomTextEditorProvider;
class IWorkbenchContributionsRegistry;
class ViewsRegistry;
class EditorResolverService;
}
namespace nextpilot::plotscope::workbench::settings {
class ConfigurationService;
}

namespace nextpilot::plotscope::workbench::settings {

// 设置贡献的视图声明面：customEditor。命令元数据在 initialize 里与 handler 一起登记。
// 对位 VSCode `settings.contribution.ts` 的 `registerWorkbenchContribution2` 自包含声明。
IExtensionContributions settingsContributes();

// 把 Settings 作为 workbench contribution 登记到 Starting 阶段；重复 id 返回 false。

// 工作台内置 Settings 贡献：声明、provider 与 openSettings 命令都在构造期装配。
// 对应 VSCode `workbench/contrib/settings/browser/settings.contribution.ts`。
class PreferencesActionsContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                                             public nextpilot::plotscope::base::IDisposable
{
public:
    // 对位基准：ctor 由 InstantiationService 用 ServicesAccessor 解析并装配（原 initialize 并入）。
    explicit PreferencesActionsContribution(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    ~PreferencesActionsContribution() override = default;

    // IDisposable：反激活时撤销命令/provider/声明。
    void dispose() override;

private:
    ConfigurationService *m_configuration = nullptr;
    nextpilot::plotscope::workbench::ViewsRegistry *m_declarations = nullptr;
    nextpilot::plotscope::workbench::EditorResolverService *m_editorResolver = nullptr;
    std::unique_ptr<nextpilot::plotscope::workbench::CustomTextEditorProvider> m_provider;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_providerRegistration;
    // 对位基准设置命令族（openSettings / openSettingsJson / openGlobalSettings / ...）：
    // 每个 registerCommand 返回独立 disposable，统一持有以便 dispose 全撤销。
    std::vector<std::unique_ptr<nextpilot::plotscope::base::IDisposable>> m_commandRegistrations;
};

// ==================== 设置命令族（对位基准同文件 preferences.contribution.ts:260-406） ====================

namespace SettingsCommands {
inline QString openSettings() { return QStringLiteral("workbench.action.openSettings"); }
inline QString openSettings2() { return QStringLiteral("workbench.action.openSettings2"); }
inline QString openSettingsJson() { return QStringLiteral("workbench.action.openSettingsJson"); }
inline QString openApplicationSettingsJson() { return QStringLiteral("workbench.action.openApplicationSettingsJson"); }
inline QString openGlobalSettings() { return QStringLiteral("workbench.action.openGlobalSettings"); }
inline QString openRawDefaultSettings() { return QStringLiteral("workbench.action.openRawDefaultSettings"); }
inline QString openWorkspaceSettings() { return QStringLiteral("workbench.action.openWorkspaceSettings"); }
inline QString openWorkspaceSettingsFile() { return QStringLiteral("workbench.action.openWorkspaceSettingsFile"); }
} // namespace SettingsCommands

// 命令 → 目标写入层（对位 openUserSettings/openWorkspaceSettings 的 target）。
inline ConfigurationTarget settingsCommandTarget(const QString &commandId)
{
    if (commandId == SettingsCommands::openGlobalSettings() || commandId == SettingsCommands::openSettings2() ||
        commandId == SettingsCommands::openSettingsJson() || commandId == SettingsCommands::openSettings() ||
        commandId == SettingsCommands::openApplicationSettingsJson())
        return ConfigurationTarget::User;
    if (commandId == SettingsCommands::openWorkspaceSettings() ||
        commandId == SettingsCommands::openWorkspaceSettingsFile())
        return ConfigurationTarget::Workspace;
    return ConfigurationTarget::User; // 默认 User（openRawDefault 为只读，不写；调用方另判）
}

// 命令 → 是否打开 JSON 编辑器（jsonEditor:true）。对位基准各 command 的 jsonEditor 参数。
inline bool settingsCommandOpensJson(const QString &commandId)
{
    return commandId == SettingsCommands::openSettingsJson() ||
           commandId == SettingsCommands::openApplicationSettingsJson() ||
           commandId == SettingsCommands::openWorkspaceSettingsFile();
}

// 是否只读默认值快照（openRawDefaultSettings）。
inline bool settingsCommandIsRawDefault(const QString &commandId)
{
    return commandId == SettingsCommands::openRawDefaultSettings();
}

} // namespace nextpilot::plotscope::workbench::settings
