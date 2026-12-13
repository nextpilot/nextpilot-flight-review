#pragma once

// 对位 VSCode 1.148.0 preferences.contribution.ts:260-406 的设置命令族。
// 纯逻辑层（header-only）：命令 id 常量 + 目标层解析，可 headless 单测。
//
// 本仓映射（IL2GJ3 §③）：
//   openSettings2 / openGlobalSettings / openWorkspaceSettings → UI（jsonEditor:false）
//   openSettingsJson / openApplicationSettingsJson / openWorkspaceSettingsFile → JSON 真文件
//   openRawDefaultSettings → 只读默认值快照
// 豁免（本产品无对应概念，按 §③ 不做）：openRemoteSettings* / openFolderSettings* /
//   openAccessibilitySettings / 自然语言搜索 / settings sync。

#include "platform/configuration/common/configuration.h"

#include <QString>

namespace nextpilot::plotscope::workbench::settings {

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
