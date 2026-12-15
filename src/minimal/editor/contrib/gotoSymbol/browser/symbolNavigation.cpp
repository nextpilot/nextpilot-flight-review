#include "editor/contrib/gotoSymbol/browser/symbolNavigation.h"

#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

using scintillaeditor::ScintillaEditorWidget;

SymbolNavigationService &SymbolNavigationService::instance()
{
    static SymbolNavigationService service; // NOLINT(bugprone-throwing-static-initialization)
    return service;
}

void SymbolNavigationService::reset()
{
    // 对位 symbolNavigation.ts :40-49 reset：记账全清。
    m_references.clear();
    m_currentIdx = -1;
    m_hasSymbols = false;
}

void SymbolNavigationService::put(const ReferencesModel &model)
{
    // 对位 :50-79 put：单引用直接 reset（无可导航）；否则登记 + 记账 true。
    if (model.references().size() <= 1)
    {
        reset();
        return;
    }
    m_references = model.references();
    m_currentIdx = 0;
    m_hasSymbols = true;
}

bool SymbolNavigationService::revealNext(ScintillaEditorWidget *source)
{
    // 对位 :80-115 revealNext：游标 +1（wrap）→ reveal（载体差异 3：单编辑器 reveal）。
    if (m_references.isEmpty())
        return false;
    m_currentIdx = (m_currentIdx + 1) % m_references.size();
    const OneReference &ref = m_references.at(m_currentIdx);
    const int pos = source->positionFromLineColumn(ref.range.startLineNumber, ref.range.startColumn);
    source->send(SCI_SETCURRENTPOS, pos);
    source->revealPosition(ref.range.startLineNumber, ref.range.startColumn);
    // 载体差异 2：状态提示（"Symbol i of N"）→ 状态栏消息面。
    source->notifyStatusChanged();
    return true;
}

} // namespace nextpilot::plotscope::editor
