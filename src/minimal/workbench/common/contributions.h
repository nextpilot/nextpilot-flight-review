#pragma once

// 对位 VSCode workbench/common/contributions.ts：IWorkbenchContribution +
// IWorkbenchContributionsRegistry + WorkbenchContributionsRegistry 单文件。
// C++ 三类合一（基准同 ts），头源分离保留 contributions.cpp。

#include "platform/instantiation/common/instantiationService.h"
#include "platform/extensions/common/extensions.h" // contributes 声明层归位转发
#include "workbench/services/lifecycle/common/lifecycle.h"
#include "workbench/common/editor/editorInput.h"

#include <QDebug>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>
#include <vector>

// VSCode `IWorkbenchContribution`（contributions.ts:20）的对位：空 marker interface。
// 基准原文只有 `// Marker Interface`，没有任何方法——依赖经构造函数注入
// （`registerWorkbenchContribution2(id, ctor, phase)` 的 ctor 由 InstantiationService
// 用 ServicesAccessor 解析），生命周期由实例实现 `base::IDisposable`，registry 用
// `isDisposable` 判定后纳入回收（对位基准 safeCreateContribution 的 isDisposable 分支）。
//
// 装配途径有两种，产物统一是本接口（都是工作台贡献）：`registerWorkbenchContribution2`
// 用带 ServicesAccessor 的工厂在构造时注入；`registerExtension` 用工厂创建后由
// ExtensionService 在激活阶段注入。src/plotscope/workbench/contrib 的业务底座是 plotscope 工作台贡献的
// 基底，随产品编译装配，与 minimal 的 Settings/FileExplorer 同为 contribution。

namespace nextpilot::plotscope::workbench {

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

class IWorkbenchContribution
{
public:
    virtual ~IWorkbenchContribution() = default;
    // Marker Interface：无方法（对位基准 contributions.ts:20）。
};

} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::workbench {

// 对位 VSCode `IWorkbenchContributionSignature<Services>`（contributions.ts:109）：
// `new (...services) => IWorkbenchContribution`。C++ 无装饰器 DI，以工厂 callable
// 承载"构造签名"：入参 ServicesAccessor 即注入点，返回构造好的贡献实例（转移所有权）。
// 直接传 callable，不再用 SyncDescriptor 包装（SyncDescriptor 在基准只用于 view 的
// ctorDescriptor，不用于 workbench contribution 注册面）。
using WorkbenchContributionCtor =
    std::function<IWorkbenchContribution *(const nextpilot::plotscope::instantiation::ServicesAccessor &)>;

// 对位 VSCode `IWorkbenchContributionsRegistry`：按阶段登记/实例化同进程贡献。
class IWorkbenchContributionsRegistry
{
public:
    virtual ~IWorkbenchContributionsRegistry() = default;

    // 对位 VSCode `registerWorkbenchContribution2(id, ctor, phase)`：id 是贡献的稳定身份，
    // 重复 id 拒绝登记并返回 false；诊断按 id 定位，不靠 phase 猜。
    virtual bool registerWorkbenchContribution(const QString &id, WorkbenchContributionCtor ctor,
                                               WorkbenchPhase phase) = 0;

    virtual void instantiate(nextpilot::plotscope::instantiation::InstantiationService &services,
                             LifecyclePhase phase) = 0;
};

} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::workbench {

// 对位 VSCode `registerWorkbenchContribution2(id, ctor, phase)`：进程级登记面，
// 各 Workbench 组合根的注册表在构造时复制这份清单。贡献实现随宿主编译/链接，
// 不需要产品入口逐个 include 或传回调。
void registerWorkbenchContribution2(const QString &id, WorkbenchContributionCtor ctor, WorkbenchPhase phase);

// 进程级登记的贡献清单（只读）：id + phase，按登记顺序。诊断用，不实例化任何贡献。
struct WorkbenchContributionInfo
{
    QString id;
    WorkbenchPhase phase = WorkbenchPhase::BlockStartup;
};
QList<WorkbenchContributionInfo> registeredWorkbenchContributions();

// 贡献诊断的共享实现（本产品本地诊断命令 --contributions，VSCode 无对应命令）：纯 Core，
// GUI 入口与 headless CLI 共用同一份，输出 id + phase 清单与 business 统计。
// 不建 Workbench、不实例化任何贡献，因此两个 CLI 产物（无 GUI）也能调用。
// shell 白名单显式列出壳身份；业务贡献也用 core.* 命名空间，故不能按 core.* 前缀一刀切。
struct ContributionDiagnostic
{
    QStringList lines;      // 逐行 "workbenchContribution <id> phase=<n>"
    int businessOwners = 0; // 非 shell 贡献 id 的数量（按 entry.id 白名单判定，非按 owner）
};
ContributionDiagnostic buildContributionDiagnostic();

class WorkbenchContributionsRegistry final : public IWorkbenchContributionsRegistry
{
public:
    WorkbenchContributionsRegistry();
    ~WorkbenchContributionsRegistry() override;

    bool registerWorkbenchContribution(const QString &id, WorkbenchContributionCtor ctor,
                                       WorkbenchPhase phase) override;
    void instantiate(nextpilot::plotscope::instantiation::InstantiationService &services,
                     LifecyclePhase phase) override;

    // 按实例化逆序 dispose，并清空实例表；供组合根在 Workbench 销毁前显式调用。
    void disposeAll();

    int instantiatedCount() const { return static_cast<int>(m_instances.size()); }
    QStringList diagnostics() const { return m_diagnostics; }

private:
    struct Entry
    {
        QString id;
        WorkbenchContributionCtor ctor;
        WorkbenchPhase phase = WorkbenchPhase::BlockStartup;
        bool instantiated = false;
    };

    std::vector<Entry> m_entries;
    std::vector<std::unique_ptr<IWorkbenchContribution>> m_instances;
    QStringList m_diagnostics;
};

// 对位 VSCode `export const WorkbenchContributionsRegistry`：模块级单例，不是服务。
// 对位基准 `WorkbenchContributionsRegistry.INSTANCE`（进程级单例）。
WorkbenchContributionsRegistry &workbenchContributionsRegistry();

} // namespace nextpilot::plotscope::workbench
