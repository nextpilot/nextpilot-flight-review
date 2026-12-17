#pragma once

#include "workbench/common/contributions.h"
#include "platform/extensions/common/extensions.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/contrib/files/browser/explorerViewlet.h" // ExplorerViewletViewsContribution 归位 explorerViewlet.ts

#include <memory>

namespace nextpilot::plotscope::base {
class IDisposable;
}
namespace nextpilot::plotscope::workbench {
class CustomTextEditorProvider;
class IWorkbenchContributionsRegistry;
class ViewsRegistry;
class ViewProviderService;
class EditorResolverService;
namespace settings {
class ConfigurationService;
}
}

namespace nextpilot::plotscope::workbench::files {

// 对位 VSCode `files.contribution.ts` 的模块顶层自注册：files 是一个内置 workbench
// contribution，经 `registerWorkbenchContribution` 在 BlockStartup（Starting）阶段装配。
// 组合根只需调用本函数，不认识 ExplorerViewletViewsContribution 具体类型、不写工厂。
// 重复登记（同 contribution id）返回 false，便于组合根诊断。

// 内置文件资源管理器视图 id（对位 VSCode `workbench.explorer.fileView`）。
QString fileExplorerViewId();
// Activity Bar 入口 id（对位 VSCode `workbench.view.explorer`）。
QString fileExplorerActivityId();
// Sidebar 视图容器 id；视图的 container 指向这里。
QString fileExplorerContainerId();
// 内置文件能力 owner（workbench contribution id）。
QString fileExplorerOwner();

// 内置文件能力的声明面（`contributes` 结构：views）。
// 文本编辑器已退役：文件由 Scintilla（priority=Default, scheme=file）唯一承载，
// 本声明面不再含任何内置文本编辑器条目（对位基准 `files.contribution.ts` 只声明视图）。
nextpilot::plotscope::workbench::IExtensionContributions fileExplorerContributes();

// ExplorerViewletViewsContribution 归位 explorerViewlet.ts（本文件经 explorerViewlet.h 可见）：
// 基准 files.contribution.ts 只做注册，激活体与 ExplorerViewPaneContainer 同文件。

} // namespace nextpilot::plotscope::workbench::files
