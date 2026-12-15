#pragma once

#include "workbench/common/contributions.h"
#include "workbench/services/extensions/common/extensionContributions.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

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

// 只给 minimal 组合根使用的内置贡献：在工作区根上注册 File Explorer 视图 provider
// 与文本编辑器 provider。完整产品不注册它，避免把 minimal 的文件能力带进业务产品。
class ExplorerViewletViewsContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                                               public nextpilot::plotscope::base::IDisposable
{
public:
    // 对位基准：ctor 由 InstantiationService 用 ServicesAccessor 解析，装配在构造期完成
    // （原 initialize 逻辑并入此处）。marker 接口无 initialize 钩子。
    explicit ExplorerViewletViewsContribution(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    ~ExplorerViewletViewsContribution() override = default;

    // IDisposable：反激活时按 owner 整批撤销。
    void dispose() override;

private:
    // 声明 + provider 三块按 owner 整批撤（失败回滚与 dispose 共用）。
    void rollback(const QString &owner);

    nextpilot::plotscope::workbench::ViewsRegistry *m_declarations = nullptr;
    nextpilot::plotscope::workbench::ViewProviderService *m_providers = nullptr;
    nextpilot::plotscope::workbench::EditorResolverService *m_editorResolver = nullptr;
    // E3：explorer.* / files.exclude 设置 schema 声明面（declare/undeclare 对称）。
    nextpilot::plotscope::workbench::settings::ConfigurationService *m_configSpecs = nullptr;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_viewRegistration;
};

} // namespace nextpilot::plotscope::workbench::files
