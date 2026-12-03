#include "workbench/common/views/ViewRegistry.h"

#include <utility>

namespace nextpilot::plotscope::workbench {

bool ViewRegistry::registerViewProvider(const QString &viewId, ViewFactory factory, const QString &owner)
{
    return m_viewProviders.add(viewId, std::move(factory), owner);
}

int ViewRegistry::unregisterOwner(const QString &owner) { return m_viewProviders.unregisterOwner(owner); }

const ViewRegistry::ProviderEntry *ViewRegistry::provider(const QString &viewId) const
{
    return m_viewProviders.provider(viewId);
}

QWidget *ViewRegistry::create(const QString &viewId, workbench::Workbench &workbench, ICommands &executor,
                              QWidget *parent) const
{
    return m_viewProviders.create(viewId, workbench, executor, parent);
}

bool ViewRegistry::declare(const ContributesDoc &doc) { return declare(doc, doc.owner); }

bool ViewRegistry::declare(const ContributesDoc &doc, const QString &owner)
{
    if (owner.isEmpty())
        return false;
    // 两块先校验再写，保持原来的"整份登记或整份拒绝"，避免半挂载。
    if (!m_views.validate(doc, owner))
        return false;
    if (!m_editorResolver.validate(doc, owner))
        return false;
    m_views.declare(doc, owner);
    m_editorResolver.declare(doc, owner);
    return true;
}

void ViewRegistry::undeclare(const QString &owner)
{
    m_views.undeclare(owner);
    m_editorResolver.undeclare(owner);
    m_viewProviders.unregisterOwner(owner);
}

QList<ContributedViewContainer> ViewRegistry::containersOf(const QString &owner) const
{
    return m_views.containersOf(owner);
}

QList<ContributedView> ViewRegistry::viewsOf(const QString &owner) const { return m_views.viewsOf(owner); }

QList<ContributedView> ViewRegistry::viewsIn(const QString &containerId) const { return m_views.viewsIn(containerId); }

std::unique_ptr<base::IDisposable> ViewRegistry::registerEditorProvider(const QString &viewType,
                                                                        IEditorProvider *provider, const QString &owner)
{
    return m_editorResolver.registerEditor(viewType, provider, owner);
}

IEditorProvider *ViewRegistry::editorProvider(const QString &viewType) const
{
    return m_editorResolver.providerFor(viewType);
}

QString ViewRegistry::editorViewTypeFor(const ResourceRef &ref) const { return m_editorResolver.resolveEditor(ref); }

QList<ContributedCustomEditor> ViewRegistry::customEditorsOf(const QString &owner) const
{
    return m_editorResolver.customEditorsOf(owner);
}

QString ViewRegistry::editorOwner(const QString &viewType) const { return m_editorResolver.editorOwner(viewType); }

ViewRegistry &viewRegistry()
{
    static ViewRegistry instance;
    return instance;
}

} // namespace nextpilot::plotscope::workbench
