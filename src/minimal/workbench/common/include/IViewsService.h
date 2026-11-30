#pragma once

// A8b-M2 裁定 52442006 Step 5：视图声明的读回与打开经本服务——工作台（sideBar 容器）
// 不直接持有 ViewRegistry，声明/打开链路都走接口；实现放 assembly
// （ViewsServiceAdapter，内部转 ViewRegistry）。VSCode 对位
// `vscode.window.registerWebviewViewProvider` 的消费面 + `viewsContainers` 查询。

#include "workbench/common/contributions/ContributionParser.h" // ContributedView / ContributedViewContainer（纯数据）
#include "workbench/common/views/ViewRegistry.h"               // ViewFactory（纯类型：std::function 工厂签名）

class QWidget;

namespace nextpilot::plotscope::workbench {
class Workbench;
}
namespace nextpilot::plotscope::workbench {
class ICommands;
}

namespace nextpilot::plotscope::workbench {

class IViewsService
{
public:
    virtual ~IViewsService() = default;

    // 某视图容器位置（"sidebar"/"panel"/"auxiliaryBar"）当前声明的容器（按 order 升序）。
    // area 词与 `workbench::ViewContainerLocation` 规范名一致；旧词 bottom/auxiliary 在读取边界兼容。
    virtual QList<nextpilot::plotscope::workbench::ContributedViewContainer>
    containersIn(const QString &area) const = 0;

    // 某容器当前声明的视图（按 order 升序）。
    virtual QList<nextpilot::plotscope::workbench::ContributedView>
    viewsInContainer(const QString &containerId) const = 0;

    // 容器声明（未命中返回 id 为空的默认值）——工作台把 viewId 解到落区时的只读
    // readback 面（A2b 笔2b 复审必修 C）：工作台只查一次容器拿 area，不再把三个
    // area 各扫一遍按字符串猜。补 readback 不是平行入口。
    virtual nextpilot::plotscope::workbench::ContributedViewContainer
    containerForId(const QString &containerId) const = 0;

    // 视图声明（未命中返回 owner 为空的默认值；用 owner 判空）。
    virtual nextpilot::plotscope::workbench::ContributedView viewForId(const QString &viewId) const = 0;

    // 装配口（A2d 第⑤步）：呈现层装配 TU 经本接口注册 provider——工作台/模块侧
    // 都不再直查 ViewRegistry（先到者为准；owner 参与卸载与校验）。
    virtual bool registerViewProvider(const QString &viewId,
                                      nextpilot::plotscope::workbench::ViewRegistry::ViewFactory factory,
                                      const QString &owner) = 0;

    // 打开视图内容（VSCode 对位 `IViewsService.openView`）：工作台侧实现负责
    // 创建（工厂经 registerViewProvider 注册）与摆放，未注册返回 nullptr。
    virtual QWidget *openView(const QString &viewId) = 0;
};

// 纯接口（无 QObject 基类）：registerSingleton 存接口地址，getService static_cast 恒安全。
} // namespace nextpilot::plotscope::workbench
