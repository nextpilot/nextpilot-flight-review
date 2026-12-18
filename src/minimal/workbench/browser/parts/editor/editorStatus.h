#pragma once

// 对位 VSCode `workbench/browser/parts/editor/editorStatus.ts`：编辑器活动状态栏项。
// EditorStatusContribution（BlockRestore 注册）随活动文本编辑器变化，往状态栏右侧
// 登记 6 个常驻项：selection / indentation / encoding / EOL / mode / info。
// 条目 id、name、command、对齐、priority 逐字照基准 1.148.0；priority 为浮点，
// C++ 侧 addEntry 收 int，按比例 ×10 保持相对顺序（100.5→1005 ... 100→1000）。
//
// 数据源走 ITextEditorModel / ITextModel 契约（本仓 editorStatus 的数据地基）：
//   - selection ← 活动编辑器光标行/列（本仓 ICodeEditor）
//   - indentation ← ITextEditorModel.tabSize()/insertSpaces()
//   - encoding ← ITextEditorModel.getEncoding()
//   - EOL ← ITextEditorModel.getEOL()
//   - mode ← ITextEditorModel.getLanguageId()
//   - info ← 行数/字符数（ITextModel.getLineCount()/getValue()）
// 这四项在基准里也是从 ICodeEditor.model 读，本仓以简化模型承载，契约一致。

#include "workbench/common/contributions.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

#include <memory>

#include <QString>
#include "editor/browser/services/codeEditorService.h"

// 状态栏类型在 nextpilot::plotscope::statusbar（顶层，非 workbench 子命名空间）。
namespace nextpilot::plotscope::statusbar {
class StatusBarItem;
class StatusbarService;
} // namespace nextpilot::plotscope::statusbar

namespace nextpilot::plotscope::editor {
class ICodeEditorService;
} // namespace nextpilot::plotscope::editor

namespace nextpilot::plotscope::workbench {

// 对位基准 EditorStatusContribution（editorStatus.ts:942）：进程级注册 + 实例。
class EditorStatusContribution final : public IWorkbenchContribution, public base::IDisposable
{
public:
    static constexpr const char *ID = "workbench.contrib.editorStatus";

    explicit EditorStatusContribution(const instantiation::ServicesAccessor &accessor);
    ~EditorStatusContribution() override;

    void dispose() override;

private:
    // 6 项按活动编辑器实时刷新（对位 editorStatus.ts 的 updateStatusbarItem）。
    void refresh();
    // 重新绑定当前活动编辑器的光标事件（对位 onDidActiveCodeEditorChange 里重绑）。
    void bindToActiveEditor();

    std::unique_ptr<base::IDisposable> m_activeSubscription;
    std::unique_ptr<base::IDisposable> m_cursorSubscription;

    ::nextpilot::plotscope::statusbar::StatusbarService *m_statusbar = nullptr;
    ::nextpilot::plotscope::editor::ICodeEditorService *m_editorService = nullptr;

    // 6 个条目的更新句柄（addEntry 返回；dispose 时逐个释放）。
    ::nextpilot::plotscope::statusbar::StatusBarItem *m_selection = nullptr;
    ::nextpilot::plotscope::statusbar::StatusBarItem *m_indentation = nullptr;
    ::nextpilot::plotscope::statusbar::StatusBarItem *m_encoding = nullptr;
    ::nextpilot::plotscope::statusbar::StatusBarItem *m_eol = nullptr;
    ::nextpilot::plotscope::statusbar::StatusBarItem *m_mode = nullptr;
    ::nextpilot::plotscope::statusbar::StatusBarItem *m_info = nullptr;
};

} // namespace nextpilot::plotscope::workbench
