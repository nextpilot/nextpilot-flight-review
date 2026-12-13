#pragma once

// 视图声明的读回与打开经本服务——工作台（sideBar 容器）
// 不直接持有具体 registry，声明/打开链路都走接口；minimal 实现：
// workbench/services/views/browser/viewsService（内部转各独立 registry）。VSCode 对位
// `vscode.window.registerWebviewViewProvider` 的消费面 + `viewsContainers` 查询。

#include "workbench/common/contributions.h" // IView / IViewContainer（纯数据）
#include "base/common/lifecycle.h"          // base::IDisposable
#include "platform/instantiation/common/instantiation.h"

#include <functional>
#include <memory>

class QWidget;

namespace nextpilot::plotscope::commands {
class ICommandService;
}
namespace nextpilot::plotscope::workbench {
class Workbench;
}

namespace nextpilot::plotscope::workbench {

// 视图内容工厂：签名 = (Workbench&, ICommandService&, QWidget*)，工作台创建时注入上下文/
// 执行器/父控件。契约放在服务接口头，IViewsService 不再为了一个 std::function
// 去 include 注册表实现头。
using ViewFactory = std::function<QWidget *(nextpilot::plotscope::workbench::Workbench &,
                                            nextpilot::plotscope::commands::ICommandService &, QWidget *)>;

class IViewsService
{
public:
    virtual ~IViewsService() = default;

    // 某视图容器位置（"sidebar"/"panel"/"auxiliaryBar"）当前声明的容器（按 order 升序）。
    // area 词与 `workbench::ViewContainerLocation` 规范名一致；旧词 bottom/auxiliary 在读取边界兼容。
    virtual QList<nextpilot::plotscope::workbench::IViewContainer> containersIn(const QString &area) const = 0;

    // 某容器当前声明的视图（按 order 升序）。
    virtual QList<nextpilot::plotscope::workbench::IView> viewsInContainer(const QString &containerId) const = 0;

    // 容器声明（未命中返回 id 为空的默认值）——工作台把 viewId 解到落区时的只读
    // readback 面（A2b 笔2b 复审必修 C）：工作台只查一次容器拿 area，不再把三个
    // area 各扫一遍按字符串猜。补 readback 不是平行入口。
    virtual nextpilot::plotscope::workbench::IViewContainer containerForId(const QString &containerId) const = 0;

    // 视图声明（未命中返回 owner 为空的默认值；用 owner 判空）。
    virtual nextpilot::plotscope::workbench::IView viewForId(const QString &viewId) const = 0;

    // 装配口：呈现层装配 TU 经本接口注册 provider——工作台/模块侧都不再直查具体 registry。
    // 对位基准 IWebviewViewService.register(viewType, resolver): IDisposable，返回可撤销句柄
    // 只撤本次注册；owner 参与卸载与校验（本仓扩展）。幂等（重复注册返回空操作 disposable）。
    virtual std::unique_ptr<nextpilot::plotscope::base::IDisposable>
    registerViewProvider(const QString &viewId, nextpilot::plotscope::workbench::ViewFactory factory,
                         const QString &owner) = 0;

    // 对位基准 openView<T>(id, focus?): Promise<T|null>。C++ 承载：同步返回 QWidget*
    // （Promise → 同步、T extends IView → QWidget，语言差异）；focus=true 时置前聚焦。
    virtual QWidget *openView(const QString &viewId, bool focus = false) = 0;

    // 对位基准 closeView(id)：关闭单个已打开视图。
    virtual void closeView(const QString &viewId) = 0;

    // 对位基准 isViewVisible(id)：视图是否已打开且可见。
    virtual bool isViewVisible(const QString &viewId) const = 0;

    // 对位基准 getActiveViewWithId(id)：已打开的活实例（未打开返回 nullptr）。
    virtual QWidget *getActiveViewWithId(const QString &viewId) const = 0;

    // owner 反激活/卸载时关闭它已打开的视图：撤 dock、侧栏页登记与活实例簿记。
    // 返回实际关闭数量；声明面由调用方随后 `ViewsRegistry::undeclare(owner)` 撤。
    virtual int closeViewsOfOwner(const QString &owner) = 0;
};

// 纯接口（无 QObject 基类）：registerSingleton 存接口地址，类型化取用时 static_cast 恒安全。

} // namespace nextpilot::plotscope::workbench

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::workbench::IViewsService>
    ViewsService{"viewsService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
