#pragma once

// 对位 VSCode workbench/services/lifecycle/common/lifecycle.ts：
// ILifecycleService（@ILifecycleService，含 phase/onWillShutdown/onDidShutdown/shutdown）。
// C++ 承载差异：Event<T> 用 foundation::Event，Promise 的 when() 以"已过阶段查询"
// 同步承载；veto/reason 等浏览器层细节本仓不需要，不引入空壳面。

#include "base/common/event.h"
#include "platform/instantiation/common/instantiation.h"

namespace nextpilot::plotscope::workbench {

// 对位 VSCode `LifecyclePhase`：贡献按阶段初始化，数值即顺序。
enum class LifecyclePhase
{
    Starting = 1,  // 服务已就绪，工作台部件未建
    Ready = 2,     // 部件已建，可挂 UI
    Restored = 3,  // 工作区/窗口状态已恢复
    Eventually = 4 // 启动收尾，可做低优先级工作
};

// 对位 VSCode `WorkbenchPhase`（contributions.ts:31-62）：贡献实例化时机。
// 基准 `BlockStartup = LifecyclePhase.Starting` 等四值与 LifecyclePhase 一一对应，
// 它是 registerWorkbenchContribution2 第三参的公开类型；本仓工作台按 LifecyclePhase
// 驱动 instantiate，两者数值一致，注册面用 WorkbenchPhase 表达基准语义。
enum class WorkbenchPhase
{
    BlockStartup = static_cast<int>(LifecyclePhase::Starting),
    BlockRestore = static_cast<int>(LifecyclePhase::Ready),
    AfterRestored = static_cast<int>(LifecyclePhase::Restored),
    Eventually = static_cast<int>(LifecyclePhase::Eventually)
};

// WorkbenchPhase → LifecyclePhase：注册面按基准命名，实例化按 lifecycle 阶段驱动。
constexpr LifecyclePhase toLifecyclePhase(WorkbenchPhase phase)
{
    return static_cast<LifecyclePhase>(static_cast<int>(phase));
}

// 对位基准 ILifecycleService（lifecycle.ts:232）：关闭生命周期契约。
// onWillShutdown：关闭前通知（本仓订阅者=workbench 落盘 saveState，对位基准 onWillShutdown
// 里的存储 flush）；onDidShutdown：关闭完成；shutdown() 触发 willShutdown 序列。
// 注：基准 event 携带 WillShutdownEvent（reason/join/veto），C++ 承载裁剪为 Event<void>
// 本仓关闭无 veto/多窗口场景，无需事件参数。
class ILifecycleService
{
public:
    virtual ~ILifecycleService() = default;

    virtual LifecyclePhase phase() const = 0;
    virtual bool willShutdown() const = 0;

    virtual foundation::Event<void> onWillShutdown() const = 0;
    virtual foundation::Event<void> onDidShutdown() const = 0;

    // 对位基准 when(phase): Promise<void>；C++ 以"阶段已到达"同步查询承载。
    virtual bool hasReached(LifecyclePhase phase) const = 0;

    // 对位基准 shutdown(reason): 触发 onWillShutdown → onDidShutdown。
    virtual void shutdown() = 0;
};

// 对位基准 NativeLifecycleService / LifecycleService（browser/electron-sandbox 实现）。
class LifecycleService final : public ILifecycleService
{
public:
    LifecyclePhase phase() const override { return m_phase; }
    bool willShutdown() const override { return m_willShutdown; }

    foundation::Event<void> onWillShutdown() const override { return m_onWillShutdown.event(); }
    foundation::Event<void> onDidShutdown() const override { return m_onDidShutdown.event(); }

    bool hasReached(LifecyclePhase phase) const override
    {
        return static_cast<int>(m_phase) >= static_cast<int>(phase);
    }

    void setPhase(LifecyclePhase phase) { m_phase = phase; }

    void shutdown() override
    {
        if (m_willShutdown)
            return;
        m_willShutdown = true;
        m_onWillShutdown.fire();
        m_onDidShutdown.fire();
    }

private:
    LifecyclePhase m_phase = LifecyclePhase::Starting;
    bool m_willShutdown = false;
    foundation::Emitter<void> m_onWillShutdown;
    foundation::Emitter<void> m_onDidShutdown;
};

} // namespace nextpilot::plotscope::workbench

// 服务标识：对位基准 createDecorator<ILifecycleService>('lifecycleService')（lifecycle.ts:10）。
namespace nextpilot::plotscope::instantiation {
inline constexpr ServiceIdentifier<workbench::ILifecycleService> kLifecycleService{"lifecycleService"};
} // namespace nextpilot::plotscope::instantiation
