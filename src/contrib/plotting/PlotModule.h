#pragma once

#include "IEditorService.h"
#include "IStatusbarService.h"
#include "IViewsService.h"
#include "IWorkbenchContribution.h"

#include <QStringList>

namespace nextpilot::plotscope::workbench {
class ICommands;
}

namespace nextpilot::plotscope::uischema {
class IScriptCapabilities;
}

// 绘图模块：把"数据集 + 通道"编译成 PlotSpec（纯数据），并提供分析算子入口。
// 它不认识任何具体格式，也不直接画图——渲染由 UI 模块消费同一份 spec。
class PlotModule final : public nextpilot::plotscope::workbench::IWorkbenchContribution
{
    Q_OBJECT
public:
    // 静态描述：供编译期自注册（PS_REGISTER_EXTENSION）使用，无需实例化。
    static nextpilot::plotscope::workbench::ExtensionDescription extensionDescription();
    static nextpilot::plotscope::workbench::IWorkbenchContribution *create();

    nextpilot::plotscope::workbench::ExtensionDescription description() const override;
    void initialize(nextpilot::plotscope::instantiation::InstantiationService &services) override;

    // GUI 环境下声明本模块的界面入口（headless 时宿主不调用）。
    void onAttach(nextpilot::plotscope::workbench::IViewsService *views,
                  nextpilot::plotscope::workbench::IEditorService *editor,
                  nextpilot::plotscope::workbench::IStatusbarService *statusbar) override;
    nextpilot::plotscope::workbench::ContributesDoc contributes() const override;

private:
    class Handler;
    Handler *m_handler = nullptr; // parent=this，随模块析构自动回收
    // 视图动作注册面（initialize 存；onAttach 经它登记 plot.instrument.open）。
    nextpilot::plotscope::uischema::IScriptCapabilities *m_caps = nullptr;
    // 编辑器服务（onAttach 存；headless 恒空）。plot.instrument.open 处理器经它
    // 走 IEditorService::openEditor——ref 由模块构造，工作台不解析 uri（A2c）。
    // 工作台服务（onAttach 时注入；headless 恒空）。
    nextpilot::plotscope::workbench::IEditorService *m_editor = nullptr;
    // 卸载时按 id 注销本模块注册的命令，避免命令表指向已销毁 handler。
    void onDetach() override;
    nextpilot::plotscope::workbench::ICommands *m_cmds = nullptr;
    QStringList m_commandIds;
};
