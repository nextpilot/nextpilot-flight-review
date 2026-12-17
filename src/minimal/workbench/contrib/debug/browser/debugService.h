#pragma once

// 契约对位 VSCode workbench/contrib/debug/common/debug.ts（State / getStateLabel /
// IDebugService / IDebugSession）；文件名与落位对位 browser/debugService.ts。
// C++ 合并单文件承载契约+实现（基准拆在两个 .ts）。
//
// 实现范围（2026-12 已接入 Lua 调试器，不再是无会话骨架）：
//   - 契约名、枚举值、核心方法名 1:1 对齐基准；
//   - Lua 脚本调试经 ScriptDebugContribution 驱动真实会话：startDebugging/stopSession 维护
//     Inactive→Initializing→Running→Stopped 状态机（由断点暂停/单步真实迁移，State 四值均可达），
//     addBreakpoints/removeBreakpoints/getModel 由 DebugModel 提供源码断点集合；
//   - 本仓无 DAP/launch 配置，IDebugSession 以不透明句柄承载；基准 DAP 全套方法
//     （focusStackFrame/watch 等）无本地场景，不注册空实现（避免死代码）；
//   - 基准 Promise → 同步承载，Event → Qt 信号（语言差异）。

#include "workbench/contrib/debug/common/debug.h" // State / IDebugSession / IDebugService 归位 debug.ts
#include "workbench/contrib/debug/common/debugModel.h"

#include <QObject>
#include <QString>
#include <QVector>

namespace nextpilot::plotscope::workbench {

// State / getStateLabel / IDebugSession / IDebugService 接口归位 common/debug.h
// （基准它们本就在 debug.ts common）；本头只承载 DebugService 实现（对位 browser/debugService.ts）。

// 对位基准 IDebugService（debug.ts:1154）。C++ 承载：进程级单例 instance()
// （同 markerService 惯例），Event → Qt 信号，Promise → 同步返回。
class DebugService : public QObject, public IDebugService
{
    Q_OBJECT
public:
    static DebugService &instance();

    // 对位基准 IDebugService.state：当前会话状态（由 Lua 调试会话真实驱动）。
    State state() const override { return m_state; }

    // 对位基准 IDebugService.startDebugging（debug.ts:1337）：命令层
    // workbench.action.debug.start → ScriptDebugContribution::runCurrent(true) 在真实 Lua
    // 调试启动时调用，状态机 Initializing→Running 反映真实会话；结束调 stopSession（debug.ts:194）。
    bool startDebugging(const QString &name) override;
    void stopSession() override;
    void setPaused(bool paused) override;

    // lua 调试器接入，补 IDebugService 源码断点子集（接口声明见 common/debugModel.h）。
    DebugModel &getModel() override { return m_model; }
    const DebugModel &getModel() const override { return m_model; }
    QVector<Breakpoint> addBreakpoints(const QString &uri, const QVector<int> &lineNumbers) override
    {
        return m_model.addBreakpoints(uri, lineNumbers);
    }
    void removeBreakpoints(const QString &id) override { m_model.removeBreakpoints(id); }
    bool canSetBreakpointsIn(bool hasModel) const override { return m_model.canSetBreakpointsIn(hasModel); }

Q_SIGNALS:
    // 对位基准 onDidChangeState: Event<State>。
    void didChangeState(State state);
    // 对位基准 onWillNewSession / onDidNewSession: Event<IDebugSession>。
    void willNewSession(const IDebugSession &session);
    void didNewSession(const IDebugSession &session);
    // 对位基准 onDidEndSession: Event<{session, restart}>。
    void didEndSession(const IDebugSession &session, bool restart);

private:
    DebugService() = default;
    void setState(State state);

    State m_state = State::Inactive;
    IDebugSession m_current;
    DebugModel m_model; // 对位 IDebugService.model：断点集合唯一源
};

} // namespace nextpilot::plotscope::workbench
