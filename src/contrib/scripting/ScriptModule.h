#pragma once

#include "IEditorService.h"
#include "IStatusbarService.h"
#include "IViewsService.h"
#include "IWorkbenchContribution.h"
#include "LuaScriptLibrary.h"
#include "FilterCatalogue.h"
#include "ScriptFacade.h"
#include "LuaEngine.h"

#include <memory>

#include <QStringList>

namespace nextpilot::plotscope::script {
class BatchHandler;
class PythonHandler;
} // namespace nextpilot::plotscope::script

namespace nextpilot::plotscope::uischema {
class IScriptCapabilities;
} // namespace nextpilot::plotscope::uischema

namespace nextpilot::plotscope::workbench {
class IWorkspace;
class ICommands;
} // namespace nextpilot::plotscope::workbench

// 脚本模块：注册 "script.run" 意图处理器。
// 它不认识任何业务格式或绘图细节——只把门面 ps 注入 Lua，脚本的 ps.* 调用
// 由门面翻译成普通意图，走与 GUI/CLI 完全相同的执行器。
class ScriptModule final : public nextpilot::plotscope::workbench::IWorkbenchContribution
{
    Q_OBJECT
public:
    // 静态描述：供编译期自注册（PS_REGISTER_EXTENSION）使用，无需实例化。
    static nextpilot::plotscope::workbench::ExtensionDescription extensionDescription();
    static nextpilot::plotscope::workbench::IWorkbenchContribution *create();

    nextpilot::plotscope::workbench::ExtensionDescription description() const override;
    void initialize(nextpilot::plotscope::instantiation::InstantiationService &services) override;
    void onAttach(nextpilot::plotscope::workbench::IViewsService *views,
                  nextpilot::plotscope::workbench::IEditorService *editor,
                  nextpilot::plotscope::workbench::IStatusbarService *statusbar) override;
    // 卸载：注销统一变换求值器。
    void onDetach() override;
    nextpilot::plotscope::workbench::ContributesDoc contributes() const override;
    ~ScriptModule() override;

private:
    class Handler;
    Handler *m_handler = nullptr;                                  // parent=this，随模块析构自动回收
    nextpilot::plotscope::script::BatchHandler *m_batch = nullptr; // data.batch.run（parent=this）
    nextpilot::plotscope::script::PythonHandler *m_py = nullptr;   // script.py.*（parent=this）
    // 脚本库有状态，模块实例持有；TransformRegistry 由 AppContext 注入（libs 不藏静态状态）。
    std::unique_ptr<nextpilot::plotscope::script::LuaScriptLibrary> m_scriptLib;
    std::shared_ptr<nextpilot::plotscope::script::FilterCatalogue>
        m_filterCatalogue; // 内置过滤器目录（注入 FilterOps）

    // 工作台执行通道（viewAction，GUI 面板经 dispatchViewAction 调用，
    // 引擎归模块持有——GUI 层不直接依赖 script 模块内部类，分层守卫才过得去）：
    //   script.workbench.run  {source, name}   运行编辑器当前文档（引擎每次新建，与 script.run 同路径）
    //   script.workbench.repl {code}           控制台 REPL 求值（持久 VM，进程期共享全局状态）
    void registerWorkbenchActions(nextpilot::plotscope::uischema::IScriptCapabilities &caps,
                                  nextpilot::plotscope::workbench::IWorkspace &ws,
                                  nextpilot::plotscope::workbench::ICommands &cmds,
                                  nextpilot::plotscope::context::ScriptFacade::ViewActionDispatcher dispatcher);
    std::unique_ptr<nextpilot::plotscope::context::ScriptFacade> m_replFacade;
    std::unique_ptr<nextpilot::plotscope::script::LuaEngine> m_replEngine;
    // 调试会话引擎（script.workbench.debug 执行期持有；暂停期控制指令经它恢复/中断）。
    // 同一时刻至多一个调试会话（编辑器调试运行是模态的：执行返回前嵌套等恢复）。
    std::unique_ptr<nextpilot::plotscope::script::LuaEngine> m_dbgEngine;
    // 工作台服务（onAttach 时注入；headless 恒空）。编辑器面板**按需创建**：
    // 中央区永远锚定画布（模块激活顺序不定，不能让编辑器抢先占位）。
    // 工作台服务（onAttach 时注入；headless 恒空）。
    nextpilot::plotscope::workbench::IViewsService *m_views = nullptr;
    nextpilot::plotscope::workbench::IEditorService *m_editor = nullptr;
    // initialize 留存：onDetach 用它注销变换求值器（生命周期同宿主）。
    nextpilot::plotscope::uischema::IScriptCapabilities *m_caps = nullptr;
    // 卸载时按 id 注销本模块注册的命令（onDetach 用）。
    nextpilot::plotscope::workbench::ICommands *m_cmds = nullptr;
    QStringList m_commandIds;
};

Q_DECLARE_INTERFACE(ScriptModule, "nextpilot.ps.ScriptModule/1.0")
