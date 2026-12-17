#include "workbench/contrib/codeEditor/browser/quickaccess/gotoSymbolQuickAccess.h"

#include <functional>
#include <utility>
#include "editor/browser/services/codeEditorService.h"

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::base::IDisposable;

GotoSymbolQuickAccessProvider::GotoSymbolQuickAccessProvider(ICodeEditorService *codeEditorService)
    : m_codeEditorService(codeEditorService)
{
}

QString GotoSymbolQuickAccessProvider::prefix() const
{
    return QString::fromUtf8(editor::AbstractGotoSymbolQuickAccessProvider::PREFIX);
}

QString GotoSymbolQuickAccessProvider::placeholder() const
{
    return QStringLiteral("Type the name of a symbol to navigate to.");
}

ICodeEditor *GotoSymbolQuickAccessProvider::activeTextEditorControl() const
{
    return m_codeEditorService ? m_codeEditorService->getActiveCodeEditor() : nullptr;
}

std::unique_ptr<IDisposable>
GotoSymbolQuickAccessProvider::onDidActiveTextEditorControlChange(std::function<void()> listener)
{
    if (!m_codeEditorService)
        return nullptr;
    return m_codeEditorService->onDidActiveCodeEditorChange([listener](ICodeEditor *) {
        if (listener)
            listener();
    });
}

} // namespace nextpilot::plotscope::workbench
