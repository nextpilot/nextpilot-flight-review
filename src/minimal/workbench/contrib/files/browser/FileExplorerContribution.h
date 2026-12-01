#pragma once

#include "workbench/common/contributions/IWorkbenchContribution.h"

#include <memory>

namespace nextpilot::plotscope::base {
class IDisposable;
}
namespace nextpilot::plotscope::workbench {
class IEditorProvider;
class IThemeService;
class IWorkbenchContributionsRegistry;
class ViewRegistry;
}

namespace nextpilot::plotscope::workbench::files {

// 对位 VSCode `files.contribution.ts` 的模块顶层自注册：files 是一个内置 workbench
// contribution，经 `registerWorkbenchContribution` 在 BlockStartup（Starting）阶段装配。
// 组合根只需调用本函数，不认识 FileExplorerContribution 具体类型、不写工厂。
// 重复登记（同 contribution id）返回 false，便于组合根诊断。
bool registerFileExplorerContribution(IWorkbenchContributionsRegistry &contributions, const QString &workspaceFolder);

// 内置文件资源管理器视图 id（对位 VSCode `workbench.explorer.fileView`）。
QString fileExplorerViewId();
// Activity Bar 入口 id（对位 VSCode `workbench.view.explorer`）。
QString fileExplorerActivityId();
// Sidebar 视图容器 id；视图的 container 指向这里。
QString fileExplorerContainerId();
// 内置文本编辑器 viewType（对位 VSCode `workbench.editor.text`）。
QString textEditorViewType();
// 内置文件能力 owner（workbench contribution id）。
QString fileExplorerOwner();

// 只给 minimal 组合根使用的内置贡献：在工作区根上注册 File Explorer 视图 provider
// 与文本编辑器 provider。完整产品不注册它，避免把 minimal 的文件能力带进业务产品。
class FileExplorerContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution
{
public:
    explicit FileExplorerContribution(QString workspaceFolder);
    ~FileExplorerContribution() override;

    void initialize(nextpilot::plotscope::instantiation::InstantiationService &services) override;
    void dispose() override;

private:
    QString m_workspaceFolder;
    nextpilot::plotscope::workbench::ViewRegistry *m_registry = nullptr;
    nextpilot::plotscope::workbench::IThemeService *m_theme = nullptr;
    std::unique_ptr<nextpilot::plotscope::workbench::IEditorProvider> m_textProvider;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_textRegistration;
};

} // namespace nextpilot::plotscope::workbench::files
