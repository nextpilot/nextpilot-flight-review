#pragma once

// 对位 VSCode src/vs/workbench/browser/actions/layoutActions.ts。
// 本仓 shell 布局动作按基准文件归位，用 Action2 descriptor 一处声明命令/元数据/菜单，
// run(accessor) 经 IWorkbenchLayoutService 访问各 Part 显隐（不直接持有 QWidget）。
//
// 第2轮先迁移 ToggleSidebarVisibilityAction（对位 layoutActions.ts:343）。其余布局动作
// （Panel/AuxiliaryBar/Statusbar）在后续轮次按同模式迁移。

#include "platform/actions/common/actions.h"

namespace nextpilot::plotscope::workbench {

// 对位 layoutActions.ts:343 ToggleSidebarVisibilityAction。
class ToggleSidebarVisibilityAction final : public Action2
{
public:
    const IAction2Options &descriptor() const override;
    QVariant run(const instantiation::ServicesAccessor &accessor, const QVariantMap &args) override;

private:
    mutable IAction2Options m_desc; // 首次 descriptor() 惰性填充（含菜单位置）
};

// 对位 layoutActions.ts:456 ToggleStatusbarVisibilityAction（id: workbench.action.toggleStatusbarVisibility）。
class ToggleStatusbarVisibilityAction final : public Action2
{
public:
    const IAction2Options &descriptor() const override;
    QVariant run(const instantiation::ServicesAccessor &accessor, const QVariantMap &args) override;

private:
    mutable IAction2Options m_desc;
};

// 对位基准 ToggleActivityBarVisibilityActionId = 'workbench.action.toggleActivityBarVisibility'
// （layoutActions.ts:64，动作本体在同文件 ToggleActivityBarVisibilityAction）。
class ToggleActivityBarVisibilityAction final : public Action2
{
public:
    const IAction2Options &descriptor() const override;
    QVariant run(const instantiation::ServicesAccessor &accessor, const QVariantMap &args) override;

private:
    mutable IAction2Options m_desc;
};

// 对位 layoutActions.ts:1339 AlignQuickInputTopAction
// （id: workbench.action.alignQuickInputTop，f1: false——只经 CustomizeLayout 选项触发）。
// 基准是匿名 Action2（无类名），本仓用命令注册面等值承载（元数据 + ICommandHandler），
// 不新造基准里不存在的类名；注册点在同一文件的 registerLayoutActions 内。
//
// 对位 layoutActions.ts:1355 AlignQuickInputCenterAction
// （id: workbench.action.alignQuickInputCenter，f1: false）。

// 对位 layoutActions.ts:1343/1359 的 alignQuickInputTop / alignQuickInputCenter 命令 id。
// 基准在 registerAction2 / CreateOptionLayoutItem / executeCommand 三处内联同一字面量；
// 本仓字面量只留在 layoutActions.cpp，消费点（CustomizeLayout 选项表）引用常量。
constexpr const char *AlignQuickInputTopCommandId = "workbench.action.alignQuickInputTop";
constexpr const char *AlignQuickInputCenterCommandId = "workbench.action.alignQuickInputCenter";

// 注册本文件所有布局命令（对位 layoutActions.ts 末尾的 registerAction2 调用）。
void registerLayoutActions(commands::CommandsRegistry &commands, MenuRegistry &menus,
                           commands::KeybindingsRegistry &keybindings);

} // namespace nextpilot::plotscope::workbench
