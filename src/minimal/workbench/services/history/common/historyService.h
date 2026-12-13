#pragma once

// 对位 VSCode workbench/services/history/common/history.ts（GoFilter / GoScope /
// IHistoryService）与 browser/historyService.ts（HistoryService 导航栈）。
//
// 实现范围（语言差异）：基准导航栈依赖 IEditorService/IEditorGroupsService 的完整编辑器组
// 导航；本仓 IEditorService.openEditor(viewType, ref) 已是真实打开链路，history 以
// (viewType, ref) 记录条目、goBack/goForward 时重新 openEditor 即可对位（功能结果一致）。
// Promise → 同步返回；Event → Qt 信号；URI → QString 承载。
// 基准：vs/workbench/services/history/common/history.ts:19-141、browser/historyService.ts:453-466。

#include "base/common/lifecycle.h"
#include "workbench/common/editor/editorInput.h"

#include <QObject>
#include <QString>
#include <QVector>
#include <functional>
#include <memory>

namespace nextpilot::plotscope::workbench {

class IEditorService;

// 对位基准 history.ts:19 GoFilter（导航来源过滤）。
// 能力缺失如实标注：本仓导航栈只按 GoScope 分栈，尚未按 GoFilter（None/Edits/Navigation）
// 记录并过滤导航来源；goForward/goBack/goPrevious/goLast 的 filter 形参当前未参与筛选。
// 按铁律记为未实现，不虚标为已对齐；后续按来源分栈需单独实现。
enum class GoFilter
{
    None = 0,
    Edits,
    Navigation
};

// 对位基准 history.ts:44 GoScope（导航作用域）。
enum class GoScope
{
    Default = 0,
    EditorGroup,
    Editor
};

// 一条导航历史：viewType + 资源输入（对位基准 EditorInput | IResourceEditorInput）。
// groupKey/editorKey 对位基准 EditorNavigationStacks 按 scope 分栈的键：
// EditorGroup 栈以 group.id 为键、Editor 栈再以 editor 为键（browser/historyService.ts:416/431）。
struct HistoryEntry
{
    QString viewType;
    IResourceEditorInput ref;
    QString groupKey;  // 对位 group.id；空表示全局（无 group 上下文）
    QString editorKey; // 对位 editor 身份；空表示未细到单编辑器
};

// 对位基准 IHistoryService（history.ts:62）：进程级单例 instance()（同 search/debug 惯例），
// 注入 IEditorService 取真实打开链路；workspaceFolder 以回调注入（本仓单根，避免反向依赖 Workbench）。
class HistoryService : public QObject
{
    Q_OBJECT
public:
    static HistoryService &instance();

    // 装配期注入依赖（对位基准构造注入 IEditorService / IWorkspaceContextService）。
    void setEditorService(IEditorService *editor);
    void setWorkspaceFolderProvider(std::function<QString()> provider);
    // 注入当前导航作用域键（对位基准 getStack 取 activeGroup/activeEditor）：
    // 回调给出当前 groupKey；editorKey 由各 entry 的 viewType+resource 组合（对位 editor 身份）。
    // 未注入则视为全局（Default）。
    void setScopeKeyProvider(std::function<QString()> provider);

    // 对位基准 IHistoryService.goForward/goBack/goPrevious/goLast（history.ts:69/74/82/87）。
    // scope 对位基准 getStack（browser/historyService.ts:395）：按 EditorGroup/Editor 过滤候选栈。
    bool goForward(GoFilter filter = GoFilter::None, GoScope scope = GoScope::Default);
    bool goBack(GoFilter filter = GoFilter::None, GoScope scope = GoScope::Default);
    bool goPrevious(GoFilter filter = GoFilter::None, GoScope scope = GoScope::Default);
    bool goLast(GoFilter filter = GoFilter::None, GoScope scope = GoScope::Default);

    // 对位基准 reopenLastClosedEditor（history.ts:92）。
    bool reopenLastClosedEditor();

    // 对位基准 getHistory / removeFromHistory（history.ts:97/102）。
    QVector<HistoryEntry> getHistory() const;
    void removeFromHistory(const IResourceEditorInput &ref);

    // 对位基准 getLastActiveWorkspaceRoot / getLastActiveFile（history.ts:110/117）。
    // authorityFilter 对位基准第二参数：本仓 resource 为本地路径/自定义 scheme 字符串，
    // 无 URI authority 概念，保留参数形态但仅在非空时按 "scheme://authority" 前缀过滤。
    QString getLastActiveWorkspaceRoot(const QString &schemeFilter = QString(),
                                       const QString &authorityFilter = QString()) const;
    QString getLastActiveFile(const QString &schemeFilter = QString(),
                              const QString &authorityFilter = QString()) const;

    // 对位基准 openNextRecentlyUsedEditor / openPreviouslyUsedEditor（history.ts:124/131）。
    bool openNextRecentlyUsedEditor();
    bool openPreviouslyUsedEditor();

    // 对位基准 clear / clearRecentlyOpened（history.ts:136/141）。
    void clear();
    void clearRecentlyOpened();

    // 导航栈写入口：由 EditorService.openEditor 成功后调用（对位基准 HistoryService 监听
    // onDidOpenEditor 入栈）；关闭入口由编辑器关闭链路调用，供 reopenLastClosedEditor。
    void notifyOpened(const QString &viewType, const IResourceEditorInput &ref);
    void notifyClosed(const QString &viewType, const IResourceEditorInput &ref);

Q_SIGNALS:
    void didChangeHistory();

private:
    HistoryService() = default;
    bool navigateTo(int index);
    int findEntry(const IResourceEditorInput &ref) const;
    // 对位基准 getStack 按 scope 选栈：返回是否命中当前导航作用域。
    bool inScope(const HistoryEntry &entry, GoScope scope, const QString &groupKey, const QString &editorKey) const;
    // 在 scope 过滤后的候选中找上/下一个可导航索引；-1 表示无。
    int nextInScope(int from, int step, GoScope scope) const;

    IEditorService *m_editor = nullptr;
    std::function<QString()> m_workspaceFolder;
    std::function<QString()> m_scopeKeys;
    QVector<HistoryEntry> m_history;
    int m_index = -1;               // 当前游标；-1 表示栈空
    int m_previousIndex = -1;       // 对位基准 previousIndex：goPrevious 在两点间 toggle 用
    QVector<HistoryEntry> m_closed; // 最近关闭，reopen 用
};

} // namespace nextpilot::plotscope::workbench
