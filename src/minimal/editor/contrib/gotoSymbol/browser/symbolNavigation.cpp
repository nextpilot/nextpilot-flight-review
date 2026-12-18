#include "editor/contrib/gotoSymbol/browser/symbolNavigation.h"

#include "editor/browser/editorBrowser.h"

namespace nextpilot::plotscope::editor {

using editor::ICodeEditor;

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

bool SymbolNavigationService::revealNext(editor::ICodeEditor *source)
{
    // 对位 :80-115 revealNext：游标 +1（wrap）→ reveal（载体差异 3：单编辑器 reveal）。
    if (m_references.isEmpty())
        return false;
    m_currentIdx = (m_currentIdx + 1) % m_references.size();
    const OneReference &ref = m_references.at(m_currentIdx);
    // 置位走契约 ICodeEditor.setPosition（清零 SCI_SETCURRENTPOS）；
    // revealPosition 对位基准 :115 reveal（setPosition 内含 reveal，保留显式调用不改变语义）。
    source->setPosition(core::Position(ref.range.startLineNumber, ref.range.startColumn));
    source->revealPosition(ref.range.startLineNumber, ref.range.startColumn);
    // 载体差异 2：状态提示（"Symbol i of N"）→ 状态栏消息面。
    source->notifyStatusChanged();
    return true;
}

namespace symbolnavigation {

EditorState::EditorState() = default;

EditorState::~EditorState() { dispose(); }

void EditorState::dispose()
{
    // 对位 :197-202：释放订阅（本仓监听由调用方持有，清空记账即释放面）。
    m_editors.clear();
}

void EditorState::onDidAddEditor(editor::ICodeEditor *editor)
{
    // 对位 :205-211 _onDidAddEditor：登记编辑器并以编辑器变更事件为监听源。
    if (!editor || m_editors.contains(editor))
        return;
    m_editors.append(editor);
    // 光标/内容变更 → onDidChange（订阅由调用方在编辑器侧转发至此）。
    m_onDidChange.fire(editor);
}

void EditorState::onDidRemoveEditor(editor::ICodeEditor *editor)
{
    // 对位 :213-217 _onDidRemoveEditor：移除记账。
    m_editors.removeAll(editor);
}

} // namespace symbolnavigation

} // namespace nextpilot::plotscope::editor
