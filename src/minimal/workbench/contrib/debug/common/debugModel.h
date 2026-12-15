#pragma once

// 对位 VSCode src/vs/workbench/contrib/debug/common/debugModel.ts 的 Breakpoint / DebugModel，
// 以及 debug.ts:762-785 的 IDebugModel（getBreakpoints / onDidChangeBreakpoints）。
//
// 实现范围声明（同 debugService.h 骨架范式）：契约名/方法名逐字对齐基准；本仓无
// URI / DAP / IBreakpointData 全套，以字符串 uri + 1 基行号承载；只实现调试接入需要的
// 源码断点（source breakpoint）子集，函数/数据/异常/指令断点不注册空实现。
//   Breakpoint.getId()      → debugModel.ts Breakpoint.getId()
//   Breakpoint.lineNumber   → debugModel.ts Breakpoint.uri/lineNumber（成员而非 getter）
//   IDebugModel.getBreakpoints(filter) → debug.ts:765
//   IDebugModel.onDidChangeBreakpoints  → debug.ts:785（本仓 Qt 信号）
//   IDebugService.addBreakpoints(uri, raw) / removeBreakpoints(id) → debug.ts:1212/1235

#include "platform/instantiation/common/instantiation.h"

#include <QHash>
#include <QObject>
#include <QString>
#include <QVector>

namespace nextpilot::plotscope::workbench {

// 对位 BREAKPOINT_EDITOR_CONTRIBUTION_ID（debug.ts:126，逐字）：断点编辑器贡献 id，
// 注册点对位 debug.contribution.ts:111。
inline constexpr const char *BREAKPOINT_EDITOR_CONTRIBUTION_ID = "editor.contrib.breakpoint";

// 对位 debugModel.ts Breakpoint（源码断点）：id + uri + 1 基行号。
struct Breakpoint
{
    QString id;         // 对位 getId()
    QString uri;        // 对位 Breakpoint.uri
    int lineNumber = 0; // 对位 Breakpoint.lineNumber（1 基）
};

// 断点 filter（对位 IDebugModel.getBreakpoints 的 filter 参数子集）。
struct BreakpointsFilter
{
    QString uri;        // 空表示不过滤 uri
    int lineNumber = 0; // 0 表示不过滤行号
};

// 对位 IDebugModel：断点集合的唯一状态源。BreakpointEditorContribution 监听
// onDidChangeBreakpoints 画 decoration；命令层 addBreakpoints/removeBreakpoints 改集合。
class DebugModel : public QObject
{
    Q_OBJECT
public:
    explicit DebugModel(QObject *parent = nullptr);

    // 对位 IDebugModel.getBreakpoints(filter?)：按 uri/行号过滤（升序）。
    QVector<Breakpoint> getBreakpoints(const BreakpointsFilter &filter = {}) const;

    // 对位 IDebugService.addBreakpoints(uri, rawBreakpoints)：raw 为 1 基行号；
    // 已存在同 uri+行号则幂等返回既有 id。返回新增/既有的断点。
    QVector<Breakpoint> addBreakpoints(const QString &uri, const QVector<int> &lineNumbers);
    // 对位 IDebugService.removeBreakpoints(id)：按 id 删除，不存在幂等。
    void removeBreakpoints(const QString &id);
    // 对位 IDebugService.canSetBreakpointsIn：本仓源码编辑器恒可设；非源码（预览）不可设。
    bool canSetBreakpointsIn(bool hasModel) const { return hasModel; }

    // === 当前调试行（对位 VSCode 调试会话 current stack frame 的 source location）===
    // 暂停行状态归 DebugModel（与断点同一状态源），编辑器监听 didChangeDebugLine 画
    // current-line decoration（对位 DebugEditorContribution），编辑器接口不暴露 setDebugLine。
    int debugLine(const QString &uri) const;
    void setDebugLine(const QString &uri, int line); // 0 = 清除

Q_SIGNALS:
    // 对位 IDebugModel.onDidChangeBreakpoints: Event<IBreakpointsChangeEvent>。
    void didChangeBreakpoints();
    // 对位调试会话 onDidChangeState / current frame 变更 → current-line decoration 刷新。
    void didChangeDebugLine();

private:
    QVector<Breakpoint> m_breakpoints;
    QHash<QString, int> m_debugLines;
    int m_nextId = 1;
};

// 对位 debug.ts:217 State（四值，顺序一致）/ 224 getStateLabel / IDebugSession。
// 基准它们本就在 debug.ts（common），C++ 一并下沉到本 common 头供接口引用。
enum class State
{
    Inactive = 0,
    Initializing = 1,
    Stopped = 2,
    Running = 3
};

inline QString getStateLabel(State state)
{
    switch (state)
    {
        case State::Initializing: return QStringLiteral("initializing");
        case State::Stopped: return QStringLiteral("stopped");
        case State::Running: return QStringLiteral("running");
        default: return QStringLiteral("inactive");
    }
}

// 对位基准 IDebugSession（不透明会话句柄，C++ 侧只承载 id + 名称）。
struct IDebugSession
{
    QString id;
    QString name;
};

// 对位 debug.ts:1154 IDebugService（本仓只暴露 state + 断点入口子集）。
// 纯接口：内置编辑器 ps_editor_scintilla 与 contrib（scripting）只依赖本接口，不链外壳实现 DebugService。
class IDebugService
{
public:
    virtual ~IDebugService() = default;

    virtual State state() const = 0;
    virtual DebugModel &getModel() = 0;
    virtual const DebugModel &getModel() const = 0;
    virtual QVector<Breakpoint> addBreakpoints(const QString &uri, const QVector<int> &lineNumbers) = 0;
    virtual void removeBreakpoints(const QString &id) = 0;
    virtual bool canSetBreakpointsIn(bool hasModel) const = 0;

    // 对位 debug.ts:1337 IDebugService.startDebugging / :194 stopSession。
    // C++ 无 launch/config/DAP，name 承载 configOrName；返回是否成功启动。
    // 命令层（workbench.action.debug.start）经此进入真实调试会话，state 机反映其生命周期。
    virtual bool startDebugging(const QString &name) = 0;
    virtual void stopSession() = 0;
    // 对位基准会话暂停/恢复（debug.ts:217 State.Stopped/Running 迁移）：命中断点/单步暂停
    // 时 Running→Stopped，继续/结束 Stopped→Running。让 State::Stopped 有真实迁移路径，
    // 而非只在 getStateLabel 的 switch 里出现的死枚举。
    virtual void setPaused(bool paused) = 0;
};

} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::workbench {
namespace Extensions {
// 对位 VSCode debug.ts 中 IDebugService 的服务标识。
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<IDebugService> DebugService{"debugService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
