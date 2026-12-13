#pragma once

// 对位 VSCode workbench/common/views.ts：ViewContainerLocation + ViewsRegistry 单文件。
// 三块注册表各自独立登记（对位基准各自 registry/service，无聚合 facade）：
//   ViewsRegistry（本文件）/ ViewProviderService（本文件）/ EditorResolverService（独立文件）。

#include "workbench/common/contributions.h"
#include "base/common/lifecycle.h"
#include "platform/commands/common/commands.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/services/views/common/viewsService.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <memory>

// 视图容器位置（VSCode 对位 `ViewContainerLocation`，
// `src/vs/workbench/common/views.ts`）。
//
// 只有三个位置：`Sidebar`（主侧栏）/ `Panel`（底部面板组）/ `AuxiliaryBar`（辅助栏）。
//
// 刻意不含另外两处"看起来像区域"的东西——VSCode 也没把它们放进这个枚举：
//   - 活动栏（Activity Bar）：由 `ActivitybarPart` 的活动项（`IActivity`）承载，
//     活动项指向某个 view container；活动栏本身不是容器位置，
//     其位置另有 `ActivityBarPosition`（Default/Top/Bottom/Hidden）。
//   - 中央编辑区：属 `EditorPart` 与其 editor group，不是视图容器位置。
//
// 用途：视图容器归属与停靠查询。是工作台的**代码常量**，不是方位字符串；
// `viewContainerLocationName()` / `toViewContainerLocation()` 只在 JSON / IPC /
// 旧持久化边界做一次解析与序列化，模块与注册表之间不传字符串。

namespace nextpilot::plotscope::workbench {

enum class ViewContainerLocation
{
    Sidebar,      // 主侧栏（左栏，视图 section 栈）
    Panel,        // 底部面板组（输出 / 问题 / 终端 / 诊断 …）
    AuxiliaryBar, // 辅助栏（右栏，属性等并列视图）
};

// 规范名（序列化用）：`sidebar` / `panel` / `auxiliaryBar`。
QString viewContainerLocationName(ViewContainerLocation location);

// 边界解析：接受规范名，以及下表列出的一次性 alias（旧方位名与旧枚举名）。
//
// alias 是**一次性迁移映射**，不是长期双轨：新代码一律写枚举；只有读旧持久化、
// JSON 脚本、IPC 报文时才经过这里。
//
//   dock.left        → Sidebar
//   dock.right       → AuxiliaryBar
//   dock.bottom      → Panel
//   dock.diagnostics → Panel（诊断并入底部面板组，不单独占区）
//   primarySidebar   → Sidebar（旧枚举名）
//   secondarySidebar → AuxiliaryBar（旧枚举名）
//   bottom           → Panel（旧 area 词）
//   auxiliary        → AuxiliaryBar（旧 area 词）
//   canvas.center / canvas.tool → 已退役（编辑区不是视图容器位置），兜底 Sidebar
//   activitybar / editor → 已退役（见文件头），兜底 Sidebar
ViewContainerLocation toViewContainerLocation(const QString &name);

} // namespace nextpilot::plotscope::workbench

// view provider 服务。对位 VSCode `IWebviewViewService`（webviewViewService.ts:72-95）：
//   register(viewType, resolver): IDisposable —— 返回可撤销句柄，撤销只删本次注册的那一条。
// 本仓无 webview/tree 之分（破坏 headless + 语言差异豁免，见 vscode-alignment E4/E7），
// 以 QWidget factory 承载 resolver；注册契约与基准 register 1:1：返回 IDisposable。
//
// 注册契约按基准 `register(...): IDisposable` 对齐（原自造的 `add(...): bool` 已废弃）。
// 撤销粒度由 token 精确控制（对位基准 `toDisposable(() => this._resolvers.delete(viewType))`）。
//
// 本仓扩展（登记，非基准）：`unregisterOwner` 保留——无 Node/Electron 的同进程 contribution
// 卸载需按 owner 整批撤（对位基准各 contrib 的 dispose/extension 停用链路）；`register` 重复
// 同一 viewId 时返回空操作 disposable 而非基准的 throw，因工作台可多次启动需幂等（破坏
// headless 承载调整）。这两点是 C++/headless 承载差异，非语义偏离。
namespace nextpilot::plotscope::workbench {

class ViewProviderService
{
public:
    using ViewFactory = nextpilot::plotscope::workbench::ViewFactory;

    struct ProviderEntry
    {
        ViewFactory factory;
        QString owner;     // 注册者，卸载时按它整批撤（本仓扩展）
        quint64 token = 0; // 本次注册唯一标识，供返回的 IDisposable 精确撤销
        bool valid() const { return factory != nullptr; }
    };

    // 对位基准 `IWebviewViewService.register(viewType, resolver): IDisposable`。
    std::unique_ptr<base::IDisposable> registerProvider(const QString &viewId, ViewFactory factory,
                                                        const QString &owner);
    // 本仓扩展：按 owner 整批撤（headless 同进程卸载链路）。
    int unregisterOwner(const QString &owner);
    const ProviderEntry *provider(const QString &viewId) const;
    QWidget *create(const QString &viewId, nextpilot::plotscope::workbench::Workbench &workbench,
                    nextpilot::plotscope::workbench::ICommands &executor, QWidget *parent) const;

private:
    QHash<QString, ProviderEntry> m_providers;
    quint64 m_nextToken = 1;
};

} // namespace nextpilot::plotscope::workbench

// 视图/容器声明登记表。对位 VSCode `ViewsRegistry`
// （`src/vs/workbench/common/views.ts`，`class ViewsRegistry extends Disposable`）：
// registerViewContainer / deregisterViewContainer / registerViews / deregisterViews /
// getViewContainers / getViews。
//
// 仓内差异（不把未实现的能力写成已有）：
// - VSCode 按 `ViewContainerLocation` 建位置索引、支持 `registerViews2` 批量登记；
//   本仓声明随 `IExtensionContributions` 整份登记，位置由 `IViewContainer.area` 字段表达，
//   不单独维护 location 表。
// - VSCode 的 `ViewDescriptorService`（容器/视图位置、可见性、`moveViewToLocation`）本仓
//   没有消费者，未引入（不造空壳）。

namespace nextpilot::plotscope::workbench {

class ViewsRegistry
{
public:
    // 跨 owner 全局 id 唯一（容器 id / view id）。与既有声明冲突时返回 false 并告警。
    bool validate(const IExtensionContributions &doc, const QString &owner) const;

    // 调用方负责先 validate：这里不再重复校验，避免同一冲突告警两次。
    void declare(const IExtensionContributions &doc, const QString &owner);

    // 按 owner 整批撤（VSCode `deregisterViews` / `deregisterViewContainer` 的整批形状）。
    void undeclare(const QString &owner);

    QList<IViewContainer> containersOf(const QString &owner) const;
    QList<IView> viewsOf(const QString &owner) const;
    QList<IViewContainer> allContainers() const { return m_containers; }
    QList<IView> allViews() const { return m_views; }
    // 容器内视图，按 order 升序、同 order 按 id 稳定排序。
    QList<IView> viewsIn(const QString &containerId) const;
    QStringList declaredOwners() const { return m_ownerOrder; }

    // === 基准命名薄壳（对位 VSCode IViewContainersRegistry / IViewsRegistry）===
    // 本仓一个 ViewsRegistry 对位基准两个 registry。薄壳与 declare/undeclare（聚合文档入口）
    // 操作同一张表，二者互补非双契约：declare 走 contributes 整份登记，薄壳走单项登记。
    // owner 为额外参数（本仓承载：跨 owner id 唯一 + 整份撤销；基准签名无 owner）。
    QList<IViewContainer> getViewContainers(ViewContainerLocation location) const;
    IViewContainer registerViewContainer(const IViewContainer &descriptor, ViewContainerLocation location,
                                         const QString &owner);
    void deregisterViewContainer(const IViewContainer &container, const QString &owner);
    void registerViews(const QList<IView> &views, const IViewContainer &container, const QString &owner);
    void deregisterViews(const QList<IView> &views, const IViewContainer &container);
    QList<IView> getViews(const IViewContainer &container) const;

private:
    QList<IViewContainer> m_containers;
    QList<IView> m_views;
    QList<QString> m_ownerOrder;
};

// 对位 VSCode IViewDescriptorService（views.ts:612）：视图/容器描述与位置的只读查询面。
// 本仓只落地"有底层数据可承载"的子集（7 项）；move*/reset/badge/getViewContainerModel 与
// onDidChange* 事件依赖位置持久化、storage、badge 模型与事件设施，本仓均无——造空壳即
// "形似质不似"，违背铁律，故不进契约（功能裁剪登记见 vscode-alignment 豁免表）。
// C++ 承载：ReadonlyArray → QList，ViewContainer/IViewDescriptor → IViewContainer/IView。
class IViewDescriptorService
{
public:
    virtual ~IViewDescriptorService() = default;

    virtual QList<IViewContainer> viewContainers() const = 0;
    virtual IViewContainer getViewContainerById(const QString &id) const = 0;
    virtual QList<IViewContainer> getViewContainersByLocation(ViewContainerLocation location) const = 0;
    virtual ViewContainerLocation getDefaultViewContainerLocation(const IViewContainer &container) const = 0;
    virtual IView getViewDescriptorById(const QString &id) const = 0;
    virtual IViewContainer getViewContainerByViewId(const QString &viewId) const = 0;
    virtual ViewContainerLocation getViewLocationById(const QString &viewId) const = 0;

    // 本仓视图位置固定（由 contributes.area 声明，无拖放），故恒 false（真值非壳）。
    virtual bool canMoveViews() const { return false; }
};

// 对位 VSCode `Registry.as<IViewsRegistry>(Extensions.ViewsRegistry)`：进程级单例，
// 不是 DI 服务。ViewsRegistry 是静态登记表（views.ts:36 的 Extensions.ViewsRegistry），
// 全进程一张，随模块加载而非随 Workbench 实例。
ViewsRegistry &viewsRegistry();

} // namespace nextpilot::plotscope::workbench

// 服务标识：对位 VSCode 的各 *Service（createDecorator 的 service 风格 id）。
// - ViewProviderService → 对位 `vs/workbench/contrib/webviewView/browser/webviewViewService.ts:72`
//   的 `IWebviewViewService`（值 `webviewViewService`）与 treeView 的 `ITreeViewService`：
//   二者均为 createDecorator 的 *Service（service 风格 id，非 registry）。本仓无 webview/tree
//   之分，合为一个 QWidget factory service，故取中性 id `workbench.viewProviderService`。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<
    ::nextpilot::plotscope::workbench::ViewProviderService>
    ViewProviderService{"workbench.viewProviderService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
