#include "workbench.h" // 本 TU 的 bootstrap 声明（code/electron-browser/workbench/workbench.h）

#include "workbench/browser/workbench.h"     // 工作台本体
#include "workbench/workbench.common.main.h" // registerWorkbenchServices()
#include "platform/instantiation/common/extensions.h"
#include "platform/instantiation/common/instantiation.h"

namespace nextpilot::plotscope::code::workbench {

std::unique_ptr<::nextpilot::plotscope::workbench::Workbench>
createWorkbench(const product::IProductConfiguration &spec, const QString &settingsPath, const QString &extensionsDir)
{
    namespace inst = ::nextpilot::plotscope::instantiation;
    namespace pw = ::nextpilot::plotscope::workbench;

    // 1) initServices()：全局 descriptor 表登记（基准对应 import 期的 registerSingleton；
    //    bootstrap 负责把它们灌进本次窗口的 collection）。
    pw::registerWorkbenchServices();

    auto collection = std::make_shared<inst::ServiceCollection>();
    for (const auto &descriptor : inst::getSingletonServiceDescriptors())
        descriptor.insert(*collection);

    // 2) 容器交给本体：本体只往里补它自己的依赖描述符（环境/工作区/布局），再建根 InstantiationService。
    //    parent 传 nullptr —— 工作台是顶层窗口，子件由布局部件认领。
    auto workbench = std::make_unique<pw::Workbench>(spec, settingsPath, extensionsDir, nullptr, collection);

    // 3) startup()（对位 `workbench.startup()`）；open() 由调用方按需 showWindow()。
    workbench->startup();
    return workbench;
}

} // namespace nextpilot::plotscope::code::workbench
