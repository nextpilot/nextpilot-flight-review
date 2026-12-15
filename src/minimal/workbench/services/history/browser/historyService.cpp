#include "historyService.h"

#include "workbench/services/editor/common/editorService.h"

namespace nextpilot::plotscope::workbench {

HistoryService &HistoryService::instance()
{
    static HistoryService self;
    return self;
}

void HistoryService::setEditorService(IEditorService *editor) { m_editor = editor; }

void HistoryService::setWorkspaceFolderProvider(std::function<QString()> provider)
{
    m_workspaceFolder = std::move(provider);
}

void HistoryService::setScopeKeyProvider(std::function<QString()> provider) { m_scopeKeys = std::move(provider); }

int HistoryService::findEntry(const IResourceEditorInput &ref) const
{
    for (int i = 0; i < m_history.size(); ++i)
        if (m_history.at(i).ref == ref)
            return i;
    return -1;
}

void HistoryService::notifyOpened(const QString &viewType, const IResourceEditorInput &ref)
{
    // 对位基准 HistoryService 监听 onDidOpenEditor 入栈；同一资源入栈时前移（MRU）。
    if (viewType.isEmpty() || ref.resource.isEmpty())
        return;
    HistoryEntry entry{viewType, ref};
    // 对位基准 EditorNavigationStacks 按 scope 分栈：入栈时记录当前 group/editor 键。
    // groupKey 由装配注入（activeGroupIndex）；editorKey = viewType+resource（对位 editor 身份）。
    if (m_scopeKeys)
    {
        entry.groupKey = m_scopeKeys();
        entry.editorKey = viewType + QStringLiteral("|") + ref.resource;
    }
    const int found = findEntry(ref);
    if (found >= 0)
    {
        if (found == m_index)
            return;
        // 游标之后的分支被新导航截断（对位基准栈前进后新入栈丢弃旧 forward 分支）。
        if (found < m_index)
        {
            m_index = found;
            emit didChangeHistory();
            return;
        }
        m_history.remove(found);
        if (found < m_index)
            --m_index;
    }
    if (m_index >= 0 && m_index + 1 < m_history.size())
        m_history.remove(m_index + 1, m_history.size() - m_index - 1); // 截断 forward 分支
    m_history.append(entry);
    m_index = m_history.size() - 1;
    m_closed.removeIf([&ref](const HistoryEntry &e) { return e.ref == ref; });
    emit didChangeHistory();
}

void HistoryService::notifyClosed(const QString &viewType, const IResourceEditorInput &ref)
{
    // 对位基准 HistoryService 记录最近关闭，供 reopenLastClosedEditor。
    if (ref.resource.isEmpty())
        return;
    m_closed.append({viewType, ref});
    emit didChangeHistory();
}

bool HistoryService::navigateTo(int index)
{
    if (index < 0 || index >= m_history.size() || !m_editor)
        return false;
    const HistoryEntry &entry = m_history.at(index);
    QWidget *view = m_editor->openEditor(entry.viewType, entry.ref);
    if (!view)
        return false;
    // 对位基准 navigate/setIndex：保留上一游标供 goPrevious 在两点间 toggle。
    m_previousIndex = m_index;
    m_index = index;
    emit didChangeHistory();
    return true;
}

bool HistoryService::inScope(const HistoryEntry &entry, GoScope scope, const QString &groupKey,
                             const QString &editorKey) const
{
    // 对位基准 getStack（browser/historyService.ts:395-455）：
    // DEFAULT 用全局栈（所有条目）；EDITOR_GROUP 用 group.id 栈；EDITOR 再细分到单编辑器。
    // 本仓 entry 记录入栈时的 groupKey/editorKey，当前键由 provider 提供。
    // 无 provider（单栈承载）时所有键为空 → 任何 scope 等价全局，保持兼容。
    if (m_scopeKeys)
    {
        if (scope == GoScope::EditorGroup && entry.groupKey != groupKey)
            return false;
        if (scope == GoScope::Editor && (entry.groupKey != groupKey || entry.editorKey != editorKey))
            return false;
    }
    return true;
}

int HistoryService::nextInScope(int from, int step, GoScope scope) const
{
    const QString groupKey = m_scopeKeys ? m_scopeKeys() : QString();
    // 当前 editorKey 取当前游标的 entry（对位基准 group.activeEditor）。
    const QString editorKey =
        (m_scopeKeys && m_index >= 0 && m_index < m_history.size()) ? m_history.at(m_index).editorKey : QString();
    // 从 from 按 step 方向找第一个落在当前 scope 的索引。
    for (int i = from; i >= 0 && i < m_history.size(); i += step)
        if (inScope(m_history.at(i), scope, groupKey, editorKey))
            return i;
    return -1;
}

bool HistoryService::goForward(GoFilter, GoScope scope)
{
    // 对位基准 goForward（history.ts:69）：游标前移并重开目标编辑器（按 scope 选栈）。
    const int target = nextInScope(m_index + 1, +1, scope);
    return navigateTo(target);
}

bool HistoryService::goBack(GoFilter, GoScope scope)
{
    // 对位基准 goBack（history.ts:74）：游标后退并重开目标编辑器（按 scope 选栈）。
    const int target = nextInScope(m_index - 1, -1, scope);
    return navigateTo(target);
}

bool HistoryService::goPrevious(GoFilter filter, GoScope scope)
{
    // 对位基准 historyService.ts:1944 goPrevious：从未导航则 goBack；否则跳到
    // previousIndex，在最近两个导航点间 toggle（连续调用来回切换）。
    if (m_previousIndex < 0 || m_previousIndex >= m_history.size())
        return goBack(filter, scope);
    const int target = m_previousIndex;
    return navigateTo(target);
}

bool HistoryService::goLast(GoFilter, GoScope scope)
{
    // 对位基准 goLast（history.ts:87）：跳到栈尾（按 scope 选最后一个命中项）。
    const int target = nextInScope(m_history.size() - 1, -1, scope);
    return navigateTo(target);
}

bool HistoryService::reopenLastClosedEditor()
{
    // 对位基准 reopenLastClosedEditor（history.ts:92）：重开最近关闭，成功后入栈。
    if (m_closed.isEmpty() || !m_editor)
        return false;
    const HistoryEntry entry = m_closed.takeLast();
    QWidget *view = m_editor->openEditor(entry.viewType, entry.ref);
    if (!view)
    {
        m_closed.append(entry);
        return false;
    }
    notifyOpened(entry.viewType, entry.ref);
    return true;
}

QVector<HistoryEntry> HistoryService::getHistory() const
{
    // 对位基准 getHistory（history.ts:97）。
    return m_history;
}

void HistoryService::removeFromHistory(const IResourceEditorInput &ref)
{
    // 对位基准 removeFromHistory（history.ts:102）。
    const int found = findEntry(ref);
    if (found < 0)
        return;
    m_history.remove(found);
    if (found < m_index)
        --m_index;
    else if (found == m_index)
        m_index = qMin(m_index, m_history.size() - 1);
    emit didChangeHistory();
}

// 对位基准 getLastActive* 的 scheme/authority 过滤：本仓 resource 为
// "scheme://authority/path" 或本地路径（无 scheme 按 file）。
static bool matchesFilters(const QString &resource, const QString &schemeFilter, const QString &authorityFilter)
{
    const int colon = resource.indexOf(QLatin1Char(':'));
    const QString scheme = colon > 0 ? resource.left(colon) : QStringLiteral("file");
    if (!schemeFilter.isEmpty() && schemeFilter != scheme)
        return false;
    if (authorityFilter.isEmpty())
        return true;
    const QString authorityMarker = QStringLiteral("://");
    const int authStart = resource.indexOf(authorityMarker);
    if (authStart < 0)
        return false;
    const int authEnd = resource.indexOf(QLatin1Char('/'), authStart + authorityMarker.size());
    const QString authority =
        authEnd < 0 ? resource.mid(authStart + authorityMarker.size())
                    : resource.mid(authStart + authorityMarker.size(), authEnd - authStart - authorityMarker.size());
    return authority == authorityFilter;
}

QString HistoryService::getLastActiveWorkspaceRoot(const QString &schemeFilter, const QString &authorityFilter) const
{
    // 对位基准 getLastActiveWorkspaceRoot（history.ts:110）：本仓单根，scheme/authority 过滤最小承载。
    const QString root = m_workspaceFolder ? m_workspaceFolder() : QString();
    return matchesFilters(root, schemeFilter, authorityFilter) ? root : QString();
}

QString HistoryService::getLastActiveFile(const QString &schemeFilter, const QString &authorityFilter) const
{
    // 对位基准 getLastActiveFile（history.ts:117）：从历史尾向前找资源文件，按 scheme/authority 过滤。
    for (int i = m_history.size() - 1; i >= 0; --i)
    {
        const QString resource = m_history.at(i).ref.resource;
        if (!resource.isEmpty() && matchesFilters(resource, schemeFilter, authorityFilter))
            return resource;
    }
    return {};
}

bool HistoryService::openNextRecentlyUsedEditor()
{
    // 对位基准 openNextRecentlyUsedEditor（history.ts:124）：MRU 向新的一页。
    if (m_history.isEmpty() || !m_editor)
        return false;
    const int target = m_index + 1 < m_history.size() ? m_index + 1 : 0;
    return navigateTo(target);
}

bool HistoryService::openPreviouslyUsedEditor()
{
    // 对位基准 openPreviouslyUsedEditor（history.ts:131）：MRU 向旧的一页。
    if (m_history.isEmpty() || !m_editor)
        return false;
    const int target = m_index > 0 ? m_index - 1 : m_history.size() - 1;
    return navigateTo(target);
}

void HistoryService::clear()
{
    // 对位基准 clear（history.ts:136）：清导航栈。
    m_history.clear();
    m_index = -1;
    m_previousIndex = -1;
    emit didChangeHistory();
}

void HistoryService::clearRecentlyOpened()
{
    // 对位基准 clearRecentlyOpened（history.ts:141）：清最近打开（本仓以关闭队列承载）。
    m_closed.clear();
    emit didChangeHistory();
}

} // namespace nextpilot::plotscope::workbench
