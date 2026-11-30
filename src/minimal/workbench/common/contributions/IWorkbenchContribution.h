#pragma once

// VSCode `IWorkbenchContribution` 的最小对位：同进程的工作台贡献。
//
// 贡献由 `WorkbenchContributionsRegistry` 按 LifecyclePhase 实例化；实例只拿
// 服务容器，不接触窗口/QWidget。需要自绘 UI 的贡献在 initialize 里从容器取
// 工作台服务，再按服务契约注册。
//
// 扩展宿主里的扩展不走本接口：它们实现 IExtensionService 的扩展入口。两者
// 区分开，避免把“进程内核心 contrib”和“extension host 扩展”混成一层。

#include "InstantiationService.h"

namespace nextpilot::plotscope::workbench {

class IWorkbenchContribution
{
public:
    virtual ~IWorkbenchContribution() = default;

    // 注册命令、订阅服务、声明能力。不得创建窗口级 UI。
    virtual void initialize(nextpilot::plotscope::instantiation::InstantiationService &services) = 0;

    // 反激活/卸下时的清理；默认无动作。
    virtual void dispose() {}
};

} // namespace nextpilot::plotscope::workbench
