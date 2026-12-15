// W53 组2-I：设置命令族契约验收（对位 VSCode preferences.contribution.ts:260-406）。
// 纯逻辑 header-only，headless 可跑。
#include "workbench/contrib/preferences/browser/preferences.contribution.h"

#include "doctest_compat.h"

using namespace nextpilot::plotscope;
using namespace nextpilot::plotscope::workbench;
using namespace nextpilot::plotscope::workbench::settings;

TEST_CASE("settings.commands.ids")
{
    // 对位基准命令 id 逐字一致。
    CHECK(SettingsCommands::openSettings() == "workbench.action.openSettings");
    CHECK(SettingsCommands::openSettings2() == "workbench.action.openSettings2");
    CHECK(SettingsCommands::openSettingsJson() == "workbench.action.openSettingsJson");
    CHECK(SettingsCommands::openApplicationSettingsJson() == "workbench.action.openApplicationSettingsJson");
    CHECK(SettingsCommands::openGlobalSettings() == "workbench.action.openGlobalSettings");
    CHECK(SettingsCommands::openRawDefaultSettings() == "workbench.action.openRawDefaultSettings");
    CHECK(SettingsCommands::openWorkspaceSettings() == "workbench.action.openWorkspaceSettings");
    CHECK(SettingsCommands::openWorkspaceSettingsFile() == "workbench.action.openWorkspaceSettingsFile");
}

TEST_CASE("settings.commands.targetSelection")
{
    CHECK(settingsCommandTarget(SettingsCommands::openGlobalSettings()) == ConfigurationTarget::User);
    CHECK(settingsCommandTarget(SettingsCommands::openWorkspaceSettings()) == ConfigurationTarget::Workspace);
    CHECK(settingsCommandTarget(SettingsCommands::openWorkspaceSettingsFile()) == ConfigurationTarget::Workspace);
    CHECK(settingsCommandTarget(SettingsCommands::openSettings2()) == ConfigurationTarget::User);
}

TEST_CASE("settings.commands.jsonVsUi")
{
    CHECK(settingsCommandOpensJson(SettingsCommands::openSettingsJson()));
    CHECK(settingsCommandOpensJson(SettingsCommands::openApplicationSettingsJson()));
    CHECK(settingsCommandOpensJson(SettingsCommands::openWorkspaceSettingsFile()));
    CHECK_FALSE(settingsCommandOpensJson(SettingsCommands::openGlobalSettings()));
    CHECK_FALSE(settingsCommandOpensJson(SettingsCommands::openSettings2()));
}

TEST_CASE("settings.commands.rawDefault")
{
    CHECK(settingsCommandIsRawDefault(SettingsCommands::openRawDefaultSettings()));
    CHECK_FALSE(settingsCommandIsRawDefault(SettingsCommands::openSettingsJson()));
    CHECK_FALSE(settingsCommandIsRawDefault(SettingsCommands::openSettings()));
}
