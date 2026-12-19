#pragma once

// 对位 VSCode `src/vs/workbench/contrib/debug/common/debug.ts`（1.148.0）的 C++ 契约面：
// State（:217）/ getStateLabel（:224）/ IDebugSession / IDebugService（:1154）与
// 服务标识 Extensions.DebugService。
// 基准把这一族与 IDebugModel（debugModel.ts）分开声明，本文件照此归位：debug.ts 侧的
// 接口集中在此，debugModel.ts 侧的 Breakpoint / DebugModel 留在 debugModel.h。
//
// C++ 承载差异（合法例外）：URI → QString；Event<T> → Qt 信号（DebugModel 侧）；
//   DAP/config 全集不引入，接口只暴露本仓真实实现的子集（无空实现）。

#include "base/common/severity.h"
#include "workbench/contrib/debug/common/debugModel.h"

#include <QString>
#include <QVector>

#include <optional>

namespace nextpilot::plotscope::workbench {

// 对位 replModel.ts 元素类型（IReplElement 的多态承载）。
// 基准的 ReplOutputElement / ReplEvaluationInput / ReplEvaluationResult / ReplVariableElement
// 四个类在 C++ 合并为一个结构 + kind 判别（语言差异，见 IReplElement），故判别枚举随
// IReplElement 一起归位 debug.ts（其唯一消费者是 IReplElement）。
// 语言差异可豁免：基准四个多态类以判别枚举 + 结构承载，C++ 以 enum class + 结构承载；
// 四种元素语义逐一对位，只换实现形式，功能与结果一致。
enum class ReplElementKind
{
    Output,           // ReplOutputElement：appendToRepl 的输出文本
    EvaluationInput,  // ReplEvaluationInput：用户输入的表达式
    EvaluationResult, // ReplEvaluationResult：表达式结果（本仓记录占位）
    Variable,         // ReplVariableElement：无 output 字符串的变量
};

// 对位 debug.ts IReplElementSource（source 位置，C++ 承载为字符串 uri + 行）。
struct IReplElementSource
{
    QString uri;
    int lineNumber = 0;
    int column = 0;
};

// 对位 debug.ts IReplElement 的 C++ 结构承载（一结构 + kind 区分多态）。
struct IReplElement
{
    ReplElementKind kind = ReplElementKind::Output;
    QString id;    // 对位 getId()
    QString value; // 对位 toString() 的主文本
    foundation::Severity sev = foundation::Severity::Info;
    std::optional<IReplElementSource> source;
    std::optional<QString> expression;
    int count = 1; // 对位 ReplOutputElement.count（相同行折叠计数）
};

// 对位 debug.ts:217 State（四值，顺序一致）。
enum class State
{
    Inactive = 0,
    Initializing = 1,
    Stopped = 2,
    Running = 3
};

// 对位 debug.ts:224 getStateLabel。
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

// 对位基准 IReplElementSource / IReplElement（debug.ts）：调试控制台元素契约，
// 已在本文件上方按基准归位；replModel.ts 侧的 ReplModel（元素状态机）留在 replModel.h。

} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::workbench {
namespace Extensions {
// 对位 VSCode debug.ts 中 IDebugService 的服务标识。
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<IDebugService> DebugService{"debugService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
