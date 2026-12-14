#include "workbench/browser/editor.h"

namespace nextpilot::plotscope::workbench {

EditorPaneRegistry &EditorPaneRegistry::instance()
{
    static EditorPaneRegistry reg;
    return reg;
}

std::unique_ptr<base::IDisposable>
EditorPaneRegistry::registerEditorPane(const std::shared_ptr<IEditorPaneDescriptor> &descriptor,
                                       const QStringList &editorInputs)
{
    if (!descriptor)
        return nullptr;
    // 对位基准 registerEditorPane：descriptor → 输入集合；重复注册同 typeId 覆盖旧项。
    const QString typeId = descriptor->typeId();
    bool replaced = false;
    for (int i = 0; i < m_entries.size(); ++i)
        if (m_entries.at(i).descriptor && m_entries.at(i).descriptor->typeId() == typeId)
        {
            m_entries[i] = Entry{descriptor, editorInputs};
            replaced = true;
            break;
        }
    if (!replaced)
        m_entries.append(Entry{descriptor, editorInputs});

    // dispose 撤销该注册（对位基准 toDisposable(() => map.delete(descriptor))）。
    return base::toDisposable([this, typeId]() {
        for (int i = 0; i < m_entries.size(); ++i)
            if (m_entries.at(i).descriptor && m_entries.at(i).descriptor->typeId() == typeId)
            {
                m_entries.removeAt(i);
                m_viewStates.remove(typeId);
                break;
            }
    });
}

std::shared_ptr<IEditorPaneDescriptor> EditorPaneRegistry::getEditorPaneByType(const QString &typeId) const
{
    for (const Entry &e : m_entries)
        if (e.descriptor && e.descriptor->typeId() == typeId)
            return e.descriptor;
    return nullptr;
}

QList<std::shared_ptr<IEditorPaneDescriptor>> EditorPaneRegistry::getEditorPanes() const
{
    QList<std::shared_ptr<IEditorPaneDescriptor>> out;
    for (const Entry &e : m_entries)
        if (e.descriptor)
            out.append(e.descriptor);
    return out;
}

std::shared_ptr<IEditorPaneDescriptor> EditorPaneRegistry::getEditorPane(const EditorInputPtr &input) const
{
    if (!input)
        return nullptr;
    // 对位基准 findEditorPaneDescriptors：按注册的 editorInputs 匹配输入类型；先按 typeId 精确匹配，
    // 找不到再以 descriptor.typeId 兜底（本仓 settings2 亦把 viewType 作为 editorInputs 保留）。
    const QString typeId = input->typeId();
    for (const Entry &e : m_entries)
        for (const QString &registeredInput : e.editorInputs)
            if (!typeId.isEmpty() && registeredInput == typeId)
                return e.descriptor;
    return nullptr;
}

bool EditorPaneRegistry::hasEditorPane(const QString &typeId) const { return getEditorPaneByType(typeId) != nullptr; }

void EditorPaneRegistry::setViewState(const QString &typeId, const QVariantMap &state)
{
    m_viewStates.insert(typeId, state);
}

QVariantMap EditorPaneRegistry::viewState(const QString &typeId) const { return m_viewStates.value(typeId); }

void EditorPaneRegistry::clearForTest()
{
    m_entries.clear();
    m_viewStates.clear();
}

} // namespace nextpilot::plotscope::workbench
