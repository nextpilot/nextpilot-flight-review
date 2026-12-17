#pragma once

// 脚本规则贡献：把 scripting 的 Luau 标记规则引擎与 Lua 变换求值挂进命令总线。
// 模块之间不互引实现头——消费方（dataload 的 data.marker / data.series）经 command
// 耦合，序列数据随命令参数过总线，命令未注册或求值失败时调用方优雅降级。
//
// 只在全量模式编（依赖 MarkerEngine / LuaScriptLibrary / Transform.h，工作台最小
// 闭包不含它们）；工作台模式下命令面不存在，调用方走降级路径，行为与接线前一致。
//
// 命令面契约：
//   plot.markers.set      args {code: Luau 规则源码, series: {名:{t:[],v:[]}}}
//                         → {ok, count, markers:[PlotMarker JSON]} / {ok:false, error}
//   script.transform.eval args {request: TransformRequest JSON, t:[], v:[], opsDir?}
//                         → {ok, count, v:[]} / {ok:false, error}
//                         仅 Lua 路径（luaSource / scriptId+snapshot）；Expression/
//                         Builtin 的 Rust 求值待接，返回明确错误。

#include "workbench/common/contributions.h"

#include <QList>
#include <memory>

namespace nextpilot::plotscope::contrib::scripting {

// 注册 plot.markers.set 与 script.transform.eval 两个命令（token 撤销）。
class ScriptRuleContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution
{
public:
    using ServicesAccessor = nextpilot::plotscope::instantiation::ServicesAccessor;
    explicit ScriptRuleContribution(const ServicesAccessor &accessor);
    ~ScriptRuleContribution() override;

    ScriptRuleContribution(const ScriptRuleContribution &) = delete;
    ScriptRuleContribution &operator=(const ScriptRuleContribution &) = delete;

    void dispose();

private:
    void unregister();

    QList<std::shared_ptr<nextpilot::plotscope::base::IDisposable>> m_disposables;
    bool m_registered = false;
};

} // namespace nextpilot::plotscope::contrib::scripting
