#pragma once

// 对位 VSCode src/vs/workbench/contrib/codeEditor/browser/quickaccess/gotoLineQuickAccess.ts（1.148.0）。
// 工作台侧装配：前缀、活动编辑器来源与 0 基偏移记忆。

#include <QString>

#include <memory>

#include "editor/browser/editorBrowser.h"
#include "editor/browser/services/codeEditorService.h"
#include "editor/contrib/quickAccess/browser/gotoLineQuickAccess.h"

namespace nextpilot::plotscope::workbench {

// ICodeEditor/ICodeEditorService 契约在基准属 editor 层，已归位到 editor namespace。
using nextpilot::plotscope::editor::ICodeEditor;
using nextpilot::plotscope::editor::ICodeEditorService;

// 对位 gotoLineQuickAccess.ts 的 GotoLineQuickAccessProvider。
class GotoLineQuickAccessProvider final : public editor::AbstractGotoLineQuickAccessProvider
{
public:
    explicit GotoLineQuickAccessProvider(ICodeEditorService *codeEditorService);

    QString prefix() const override;
    QString placeholder() const override;

protected:
    ICodeEditor *activeTextEditorControl() const override;
    std::unique_ptr<base::IDisposable> onDidActiveTextEditorControlChange(std::function<void()> listener) override;

private:
    bool useZeroBasedOffset() const override { return m_useZeroBasedOffset; }
    void setUseZeroBasedOffset(bool value) override { m_useZeroBasedOffset = value; }

    ICodeEditorService *m_codeEditorService = nullptr;
    bool m_useZeroBasedOffset = false;
};

} // namespace nextpilot::plotscope::workbench
