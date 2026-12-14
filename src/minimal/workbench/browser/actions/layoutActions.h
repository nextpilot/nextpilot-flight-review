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

// 注册本文件所有 Action2（对位 layoutActions.ts 末尾的 registerAction2 调用）。
void registerLayoutActions(commands::CommandsRegistry &commands, MenuRegistry &menus,
                           commands::KeybindingsRegistry &keybindings);

} // namespace nextpilot::plotscope::workbench
