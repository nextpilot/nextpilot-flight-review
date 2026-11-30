#pragma once

// 工作台贡献契约（居 libs/workbench）：IWorkbenchContribution。
// 纯接口面——运行时（装载、生命周期）在 assembly::ExtensionService（对位
// AbstractExtensionService.activateExtension）。A1b（IKXUTD）：initialize 只收
// 服务容器 InstantiationService&；扩展不再拿宿主/AppContext，按 VSCode
// 名字取服务。

#include "InstantiationService.h"

#include "Domain.h"
#include "IIntentExecutor.h"
#include "workbench/common/contributions/Contribution.h"
#include "Intent.h"
#include "JobRecorder.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"

#include <QObject>

class QWidget;

namespace nextpilot::plotscope::workbench {
class IViewsService;
class IEditorService;
class IStatusbarService;
} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::host {

// 统一工作台贡献接口。基础功能模块实现它，宿主一视同仁地装载。

class IWorkbenchContribution : public QObject
{
    // 纯抽象接口：不声明 Q_OBJECT，moc 由各具体模块子类负责。
public:
    explicit IWorkbenchContribution(QObject *parent = nullptr) : QObject(parent) {}
    ~IWorkbenchContribution() override = default;

    // 扩展静态描述（identifier/版本/依赖/激活事件/contributes 声明）。
    virtual nextpilot::plotscope::workbench::ExtensionDescription description() const = 0;

    // 阶段一：声明能力、订阅事件、注册命令。不碰 UI。
    // 只收服务容器：扩展按 VSCode 名字从 services 取能力，不接触宿主/AppContext。
    virtual void initialize(nextpilot::plotscope::instantiation::InstantiationService &services) = 0;

    // A8b-M2 裁定 52441074：UI 声明改为声明式数据（单一通道）。
    // ExtensionService 在 initialize 后收集 contributes()，统一灌回工作台的 slot/status/theme；
    // 扩展不再过程式调声明接口。默认空实现。
    virtual nextpilot::plotscope::workbench::ContributesDoc contributes() const { return {}; }

    // 阶段二：创建 UI 并 parent 给自己，然后请求宿主放置。
    // headless 时宿主不调用；默认空实现。
    // 声明灌回之后的一次入口（本仓库的 contributes 是运行期数据，VSCode 的声明
    // 是静态 manifest，故没有同名钩子）。只给具体工作台服务，不传上下文门面；
    // 未装配（headless）时三者皆空、不调用。
    virtual void onAttach(nextpilot::plotscope::workbench::IViewsService *,
                          nextpilot::plotscope::workbench::IEditorService *,
                          nextpilot::plotscope::workbench::IStatusbarService *)
    {
    }

    // 阶段三：可选，模块被卸载前的清理。QObject 析构负责资源回收。
    virtual void onDetach() {}
};

} // namespace nextpilot::plotscope::host
