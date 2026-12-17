#include "workbench/contrib/codeEditor/browser/quickaccess/gotoLineQuickAccess.h"

#include <functional>
#include <utility>
#include "editor/browser/services/codeEditorService.h"

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::base::IDisposable;

GotoLineQuickAccessProvider::GotoLineQuickAccessProvider(ICodeEditorService *codeEditorService)
    : m_codeEditorService(codeEditorService)
{
}

QString GotoLineQuickAccessProvider::prefix() const
{
    return QString::fromUtf8(editor::AbstractGotoLineQuickAccessProvider::GO_TO_LINE_PREFIX);
}

QString GotoLineQuickAccessProvider::placeholder() const
{
    return QStringLiteral("Type a line number or a line and character number to navigate to.");
}

ICodeEditor *GotoLineQuickAccessProvider::activeTextEditorControl() const
{
    return m_codeEditorService ? m_codeEditorService->getActiveCodeEditor() : nullptr;
}

std::unique_ptr<IDisposable>
GotoLineQuickAccessProvider::onDidActiveTextEditorControlChange(std::function<void()> listener)
{
    if (!m_codeEditorService)
        return nullptr;
    return m_codeEditorService->onDidActiveCodeEditorChange([listener](ICodeEditor *) {
        if (listener)
            listener();
    });
}

} // namespace nextpilot::plotscope::workbench
