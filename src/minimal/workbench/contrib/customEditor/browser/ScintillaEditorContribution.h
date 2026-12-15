#pragma once

#include "base/common/lifecycle.h"
#include "workbench/common/contributions.h"
#include "workbench/services/extensions/common/extensionContributions.h"
#include "platform/instantiation/common/instantiation.h"

#include <memory>

namespace nextpilot::plotscope::workbench {
class EditorResolverService;
class ILanguageService;
class IStatusbarService;
class IStatusbarEntryAccessor;
}
namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorProvider;
}

namespace nextpilot::plotscope::scintillaeditor {

// 普通 Workbench Contribution：声明高 priority 文本 customEditor 并注册 Scintilla provider。
// 靠静态登记自注册进组合根，无需改装配入口；键位声明在 workbench 默认表（kDefaults），
// 命令注册在本贡献——两者分离对位 VSCode 的 editor action（命令）+ keybindings（键位）。
class ScintillaEditorContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                                          public nextpilot::plotscope::base::IDisposable
{
public:
    explicit ScintillaEditorContribution(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    ~ScintillaEditorContribution() override = default;

    void dispose() override;

    // 声明面（对位基准 contributes.customEditors 的一条）：ctor 与单测共用同一份，
    // 避免测试复刻字段后与产品声明漂移。
    static nextpilot::plotscope::workbench::IWebviewEditor editorDeclaration();

private:
    nextpilot::plotscope::workbench::EditorResolverService *m_registry = nullptr;
    // 只依赖 statusbar 公开接口（VSCode IStatusbarService），不碰外壳实现类型。
    nextpilot::plotscope::workbench::IStatusbarService *m_statusbar = nullptr;
    // 语言注册面（对位 VSCode ILanguageService）：python/lua 由本贡献声明，卸载时撤销。
    nextpilot::plotscope::workbench::ILanguageService *m_languages = nullptr;
    std::unique_ptr<ScintillaEditorProvider> m_provider;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_registration;
    // 编辑器动作命令（对位 VSCode editor.action.toggleWordWrap / actions.find / editor.action.startFindReplaceAction）。
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_wordWrapCommand;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_findCommand;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_findReplaceCommand;
};

} // namespace nextpilot::plotscope::scintillaeditor
