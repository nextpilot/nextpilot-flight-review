#pragma once

// 对位 VSCode src/vs/workbench/contrib/codeEditor/browser/quickaccess/gotoSymbolQuickAccess.ts（1.148.0）。
// 工作台侧装配：前缀与活动编辑器来源。

#include <QString>

#include <memory>

#include "editor/browser/editorBrowser.h"
#include "editor/browser/services/codeEditorService.h"
#include "editor/contrib/quickAccess/browser/gotoSymbolQuickAccess.h"

namespace nextpilot::plotscope::workbench {

// ICodeEditor/ICodeEditorService 契约在基准属 editor 层，已归位到 editor namespace。
using nextpilot::plotscope::editor::ICodeEditor;
using nextpilot::plotscope::editor::ICodeEditorService;

// 对位 gotoSymbolQuickAccess.ts 的 GotoSymbolQuickAccessProvider。
class GotoSymbolQuickAccessProvider final : public editor::AbstractGotoSymbolQuickAccessProvider
{
public:
    explicit GotoSymbolQuickAccessProvider(ICodeEditorService *codeEditorService);

    QString prefix() const override;
    QString placeholder() const override;

protected:
    ICodeEditor *activeTextEditorControl() const override;
    std::unique_ptr<base::IDisposable> onDidActiveTextEditorControlChange(std::function<void()> listener) override;

private:
    ICodeEditorService *m_codeEditorService = nullptr;
};

} // namespace nextpilot::plotscope::workbench
