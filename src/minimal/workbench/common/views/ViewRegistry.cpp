#include "workbench/common/views/ViewRegistry.h"

#include "base/common/lifecycle/IDisposable.h" // workbench（Handle 基类需要完整定义）
#include "workbench/common/editor/IEditorProvider.h"
#include "workbench/common/editor/ResourceRef.h"

#include <algorithm>
#include <limits>

#include <QDebug>

namespace nextpilot::plotscope::workbench {

using base::IDisposable;

bool ViewRegistry::registerViewProvider(const QString &viewId, ViewFactory factory, const QString &owner)
{
    if (viewId.isEmpty() || !factory)
        return false;
    if (m_providers.contains(viewId))
        return false; // 先到者为准
    m_providers.insert(viewId, ProviderEntry{std::move(factory), owner});
    return true;
}

int ViewRegistry::unregisterOwner(const QString &owner)
{
    int removed = 0;
    for (auto it = m_providers.begin(); it != m_providers.end();)
    {
        if (it.value().owner == owner)
        {
            it = m_providers.erase(it);
            ++removed;
        }
        else
            ++it;
    }
    return removed;
}

QWidget *ViewRegistry::create(const QString &viewId, workbench::Workbench &workbench,
                              nextpilot::plotscope::workbench::ICommands &executor, QWidget *parent) const
{
    const ProviderEntry *e = provider(viewId);
    return e ? e->factory(workbench, executor, parent) : nullptr;
}

bool ViewRegistry::declare(const ContributesDoc &doc) { return declare(doc, doc.owner); }

bool ViewRegistry::declare(const ContributesDoc &doc, const QString &owner)
{
    if (owner.isEmpty())
        return false;

    // 全局 id 跨 owner 唯一：容器/view/customEditor viewType 都不能被第二个 owner 冒名。
    // 先整份校验再登记，避免一半挂上、一半冲突的中间态。
    for (const auto &candidate : doc.viewContainers)
        for (const auto &existing : m_containers)
            if (!candidate.id.isEmpty() && candidate.id == existing.id && existing.owner != owner)
            {
                qWarning() << "ViewRegistry::declare: viewContainer id 已被其他 owner 声明:" << candidate.id
                           << "existing=" << existing.owner << "new=" << owner;
                return false;
            }
    for (const auto &candidate : doc.views)
        for (const auto &existing : m_views)
            if (!candidate.id.isEmpty() && candidate.id == existing.id && existing.owner != owner)
            {
                qWarning() << "ViewRegistry::declare: view id 已被其他 owner 声明:" << candidate.id
                           << "existing=" << existing.owner << "new=" << owner;
                return false;
            }
    for (const auto &candidate : doc.customEditors)
        for (const auto &existing : m_editors)
            if (!candidate.viewType.isEmpty() && candidate.viewType == existing.viewType && existing.owner != owner)
            {
                qWarning() << "ViewRegistry::declare: customEditor viewType 已被其他 owner 声明:" << candidate.viewType
                           << "existing=" << existing.owner << "new=" << owner;
                return false;
            }

    if (!m_ownerOrder.contains(owner))
        m_ownerOrder.append(owner);
    for (auto c : doc.viewContainers)
    {
        c.owner = owner;
        m_containers.append(c);
    }
    for (auto v : doc.views)
    {
        v.owner = owner;
        m_views.append(v);
    }
    for (const auto &e : doc.customEditors)
    {
        auto withOwner = e;
        withOwner.owner = owner;
        m_editors.append(withOwner);
    }
    return true;
}

void ViewRegistry::undeclare(const QString &owner)
{
    m_ownerOrder.removeAll(owner);
    for (int i = m_containers.size() - 1; i >= 0; --i)
        if (m_containers.at(i).owner == owner)
            m_containers.removeAt(i);
    for (int i = m_views.size() - 1; i >= 0; --i)
        if (m_views.at(i).owner == owner)
            m_views.removeAt(i);
    for (int i = m_editors.size() - 1; i >= 0; --i)
        if (m_editors.at(i).owner == owner)
            m_editors.removeAt(i);
    unregisterOwner(owner);
}

QList<ContributedViewContainer> ViewRegistry::containersOf(const QString &owner) const
{
    QList<ContributedViewContainer> out;
    for (const auto &c : m_containers)
        if (c.owner == owner)
            out.append(c);
    return out;
}

QList<ContributedView> ViewRegistry::viewsOf(const QString &owner) const
{
    QList<ContributedView> out;
    for (const auto &v : m_views)
        if (v.owner == owner)
            out.append(v);
    return out;
}

QList<ContributedView> ViewRegistry::viewsIn(const QString &containerId) const
{
    QList<ContributedView> out;
    for (const auto &v : m_views)
        if (v.container == containerId)
            out.append(v);
    std::stable_sort(out.begin(), out.end(), [](const ContributedView &a, const ContributedView &b) {
        if (a.order != b.order)
            return a.order < b.order;
        return a.id < b.id;
    });
    return out;
}

// ---- 编辑器（M3-a 第 2 笔）----

namespace {
// 简单 glob：仅支持 '*'（任意段）与 '?'（单字符），大小写不敏感。
bool globMatch(const QString &pattern, const QString &text)
{
    auto match = [](auto self, int pi, int ti, const QString &p, const QString &t) -> bool {
        while (pi < p.size())
        {
            const QChar pc = p.at(pi);
            if (pc == QLatin1Char('*'))
            {
                if (pi + 1 == p.size())
                    return true;
                for (int k = ti; k <= t.size(); ++k)
                    if (self(self, pi + 1, k, p, t))
                        return true;
                return false;
            }
            if (ti >= t.size())
                return false;
            const QChar tc = t.at(ti);
            const bool ok = (pc == QLatin1Char('?')) || pc.toLower() == tc.toLower();
            if (!ok)
                return false;
            ++pi;
            ++ti;
        }
        return ti == t.size();
    };
    return match(match, 0, 0, pattern, text);
}
} // namespace

std::unique_ptr<IDisposable> ViewRegistry::registerEditorProvider(const QString &viewType, IEditorProvider *provider,
                                                                  const QString &owner)
{
    if (viewType.isEmpty() || provider == nullptr || owner.isEmpty())
        return nullptr;
    // 防冒名（正文 §3.0.4）：owner 必须等于该 viewType 的声明者；未声明一律拒。
    if (editorOwner(viewType) != owner)
        return nullptr;
    if (m_editorProviders.contains(viewType))
        return nullptr; // 先到者为准
    m_editorProviders.insert(viewType, EditorProviderEntry{provider, owner, false});

    class Handle final : public IDisposable
    {
    public:
        Handle(ViewRegistry *reg, QString viewType) : m_reg(reg), m_viewType(std::move(viewType)) {}
        void dispose() override
        {
            if (m_reg && !m_viewType.isEmpty())
            {
                m_reg->m_editorProviders.remove(m_viewType);
                m_viewType.clear();
            }
        }

    private:
        ViewRegistry *m_reg;
        QString m_viewType;
    };
    return std::make_unique<Handle>(this, viewType);
}

IEditorProvider *ViewRegistry::editorProvider(const QString &viewType) const
{
    auto it = m_editorProviders.constFind(viewType);
    return it == m_editorProviders.constEnd() ? nullptr : it.value().provider;
}

QString ViewRegistry::editorViewTypeFor(const ResourceRef &ref) const
{
    // priority 降序取第一个「有声明、运行层 provider 在位且 canOpen」的 viewType。
    // 只看 selector 会让 settings 这类声明抢走普通 JSON 文件：它的 selector 是
    // application/json，但 canOpen 只接 settings: URI。
    // 哨兵必须是 int 最小值：-1 会把 priority < -1 的声明（如 settings -10）整段排除。
    QString best;
    int bestPriority = std::numeric_limits<int>::min();
    for (const auto &e : m_editors)
    {
        if (e.priority < bestPriority)
            continue;
        bool hit = false;
        for (const auto &sel : e.selector)
        {
            if (!sel.mime.isEmpty() && sel.mime == ref.mime)
            {
                hit = true;
                break;
            }
            if (!sel.filenamePattern.isEmpty() && globMatch(sel.filenamePattern, ref.uri))
            {
                hit = true;
                break;
            }
        }
        auto *provider = editorProvider(e.viewType);
        if (!hit || provider == nullptr || !provider->canOpen(ref))
            continue;
        best = e.viewType;
        bestPriority = e.priority;
    }
    return best;
}

QList<ContributedCustomEditor> ViewRegistry::customEditorsOf(const QString &owner) const
{
    QList<ContributedCustomEditor> out;
    for (const auto &e : m_editors)
        if (e.owner == owner)
            out.append(e);
    return out;
}

QString ViewRegistry::editorOwner(const QString &viewType) const
{
    for (const auto &e : m_editors)
        if (e.viewType == viewType)
            return e.owner;
    return QString();
}

} // namespace nextpilot::plotscope::workbench
