#pragma once

// 脚本调试贡献：按 VSCode debug contribution 1:1 注册调试命令与 Ribbon 入口。
// 命令 id 逐字对齐 VSCode debugCommands.ts（workbench.action.debug.* /
// editor.debug.action.toggleBreakpoint），不自造。编辑器经 ICodeEditorService 取，
// 断点经 IDebugService/DebugModel 增删（对位 VSCode ToggleBreakpointAction.run），
// 只依赖 ps_minimal 公开面接口，不 include 内置编辑器 ps_editor_scintilla（守包边界）。每个编辑器持一个 VM。

#include "LuaEngine.h"
#include "workbench/common/contributions.h"
#include "workbench/contrib/debug/common/debug.h"
#include "editor/browser/editorBrowser.h"
#include "editor/browser/services/codeEditorService.h" // ICodeEditorService 服务标识（基准 codeEditorService.ts）

#include <QList>
#include <memory>
#include <unordered_map>

namespace nextpilot::plotscope::log {
class LogService;
}

namespace nextpilot::plotscope::contrib::scripting {

// 对位 VSCode debug 工作bench contribution：注册调试命令 + Ribbon，管理 VM per tab。
class ScriptDebugContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution
{
public:
    using ServicesAccessor = nextpilot::plotscope::instantiation::ServicesAccessor;
    explicit ScriptDebugContribution(const ServicesAccessor &accessor);
    ~ScriptDebugContribution() override;

    ScriptDebugContribution(const ScriptDebugContribution &) = delete;
    ScriptDebugContribution &operator=(const ScriptDebugContribution &) = delete;

private:
    // 当前编辑器：经 ICodeEditorService 取（对位 getFocusedCodeEditor || getActiveCodeEditor）。
    editor::ICodeEditor *activeEditor() const;
    // 取（或按需建）编辑器的 VM。VM 生命周期跟随本 contribution。
    nextpilot::plotscope::script::LuaEngine *engineFor(editor::ICodeEditor *editor);

    void registerCommands();
    void registerRibbon();
    void unregister();

    // 运行/调试当前文档：debug=true 走断点模式，否则普通运行。
    void runCurrent(bool debug);
    // 对位 editor.debug.action.toggleBreakpoint：从编辑器 selectedLines 增删 DebugModel 断点。
    void toggleBreakpoint();
    // 输出 sink → LogService 消息流（Output 面板 / 调试控制台同源）。
    void echo(const QString &text, const QString &level = QStringLiteral("info"));

    nextpilot::plotscope::commands::ICommandService *m_commands = nullptr;
    nextpilot::plotscope::log::LogService *m_log = nullptr;
    editor::ICodeEditorService *m_codeEditors = nullptr;
    workbench::IDebugService *m_debug = nullptr;

    // VM per tab：key 为编辑器（QObject 提供身份），值随 contribution 回收。
    // std::unordered_map（非 QHash）：value 是 move-only unique_ptr，QHash 要求可拷贝。
    std::unordered_map<editor::ICodeEditor *, std::unique_ptr<nextpilot::plotscope::script::LuaEngine>> m_vms;
    // 当前处于暂停态的调试 VM（控制命令作用于它，不依赖焦点）。
    nextpilot::plotscope::script::LuaEngine *m_pausedEngine = nullptr;

    QList<std::shared_ptr<nextpilot::plotscope::base::IDisposable>> m_disposables;
    bool m_registered = false;
};

} // namespace nextpilot::plotscope::contrib::scripting
