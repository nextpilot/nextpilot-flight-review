#pragma once

// 视图/编辑器注册面的 **facade**。
//
// VSCode 没有这个类，职责在三处：
//   - `ViewsRegistry`（`src/vs/workbench/common/views.ts`）：容器 / 视图声明；
//   - `IWebviewViewService` / `ITreeViewService`：view provider 注册；
//   - `IEditorResolverService`（`workbench/services/editor/common/editorResolverService.ts`）：
//     customEditor 声明、`registerEditor`、`resolveEditor`。
//
// 本类保留的唯一原因是兼容：业务侧（`src/contrib`）与既有装配口按
// `views.registry` 服务 id 取它。它不维护独立状态，成员只为转发，方法映射如下：
//   declare/undeclare        → ViewsRegistry + EditorResolverService（两块先校验再写）
//   registerViewProvider / provider / create → ViewProviderRegistry（对位 IWebviewViewService.add）
//   registerEditorProvider / editorProvider / editorViewTypeFor → EditorResolverService
//     （VSCode 原名是 registerEditor / getEditors / resolveEditor，旧名保留以不动调用点）
// 新能力不要加到这里，加到对应类。

#include "base/common/lifecycle/IDisposable.h"
#include "workbench/common/views/EditorResolverService.h"
#include "workbench/common/views/ViewProviderRegistry.h"
#include "workbench/common/views/ViewsRegistry.h"

#include <QString>
#include <QStringList>

#include <memory>

class QWidget;

namespace nextpilot::plotscope::workbench {
class Workbench;
}

namespace nextpilot::plotscope::workbench {

class ViewRegistry
{
public:
    using ViewFactory = nextpilot::plotscope::workbench::ViewFactory;
    using ProviderEntry = ViewProviderRegistry::ProviderEntry;

    // ---- view provider（转发 ViewProviderRegistry）----
    bool registerViewProvider(const QString &viewId, ViewFactory factory, const QString &owner);
    int unregisterOwner(const QString &owner);
    const ProviderEntry *provider(const QString &viewId) const;
    QWidget *create(const QString &viewId, nextpilot::plotscope::workbench::Workbench &workbench,
                    nextpilot::plotscope::workbench::ICommands &executor, QWidget *parent) const;

    // ---- 声明（先校验后同时写 ViewsRegistry 与 EditorResolverService）----
    bool declare(const ContributesDoc &doc);
    bool declare(const ContributesDoc &doc, const QString &owner);
    void undeclare(const QString &owner);

    QList<ContributedViewContainer> containersOf(const QString &owner) const;
    QList<ContributedView> viewsOf(const QString &owner) const;
    QList<ContributedViewContainer> allContainers() const { return m_views.allContainers(); }
    QList<ContributedView> allViews() const { return m_views.allViews(); }
    QList<ContributedView> viewsIn(const QString &containerId) const;
    QStringList declaredOwners() const { return m_views.declaredOwners(); }

    // ---- customEditor（转发 EditorResolverService）----
    std::unique_ptr<nextpilot::plotscope::base::IDisposable>
    registerEditorProvider(const QString &viewType, nextpilot::plotscope::workbench::IEditorProvider *provider,
                           const QString &owner);
    nextpilot::plotscope::workbench::IEditorProvider *editorProvider(const QString &viewType) const;
    QString editorViewTypeFor(const nextpilot::plotscope::workbench::ResourceRef &ref) const;
    QList<ContributedCustomEditor> allCustomEditors() const { return m_editorResolver.allCustomEditors(); }
    QList<ContributedCustomEditor> customEditorsOf(const QString &owner) const;
    QString editorOwner(const QString &viewType) const;

private:
    ViewsRegistry m_views;
    ViewProviderRegistry m_viewProviders;
    EditorResolverService m_editorResolver;
};

// 对位 VSCode `export const ViewRegistry`：模块级单例，不是服务。
// 对位基准 `ViewsRegistry` 的进程级登记面（`Registry.as`）。
ViewRegistry &viewRegistry();

} // namespace nextpilot::plotscope::workbench
