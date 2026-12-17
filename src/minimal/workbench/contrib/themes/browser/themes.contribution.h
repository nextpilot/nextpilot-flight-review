#pragma once

// themes.contribution.h —— 对位 VSCode
// workbench/contrib/themes/browser/themes.contribution.ts。
//
// 本文件承载主题命令的声明面（命令 id / 标题 / 类别 / 命令面板贡献），把注册点归位到
// 基准 home：
//   workbench.action.selectTheme           对位 themes.contribution.ts:405
//   workbench.action.toggleLightDarkThemes 对位 themes.contribution.ts:786
// 主题本体（落盘 / QSS / ribbon 重着色）仍由 services/themes 的 WorkbenchThemeService 承担，
// handler 只经 accessor 取服务，不直接摸 UI。

#include "platform/actions/common/actions.h"

namespace nextpilot::plotscope::workbench::themes {

// 命令 id 常量名逐字沿用基准（themes.contribution.ts:405 / :786）。
constexpr const char *SelectColorThemeCommandId = "workbench.action.selectTheme";
constexpr const char *toggleLightDarkThemesCommandId = "workbench.action.toggleLightDarkThemes";

// 注册主题命令（对位基准同文件末尾的 registerAction2 调用点）。
// 基准两条动作都是匿名 Action2（无类名），本仓用命令注册面等值承载——元数据 + 命令面板
// 贡献（f1: true）+ ICommandHandler，不新造基准里不存在的类名。
void registerThemesContribution(commands::CommandsRegistry &commands, MenuRegistry &menus,
                                commands::KeybindingsRegistry &keybindings);

} // namespace nextpilot::plotscope::workbench::themes
