#pragma once

namespace nextpilot::plotscope::workbench {

// 对位 VSCode `LifecyclePhase`：贡献按阶段初始化，数值即顺序。
enum class LifecyclePhase
{
    Starting = 1,  // 服务已就绪，工作台部件未建
    Ready = 2,     // 部件已建，可挂 UI
    Restored = 3,  // 工作区/窗口状态已恢复
    Eventually = 4 // 启动收尾，可做低优先级工作
};

} // namespace nextpilot::plotscope::workbench
