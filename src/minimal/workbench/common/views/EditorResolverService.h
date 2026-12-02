#pragma once

// customEditor 的声明 + provider 注册 + resource→viewType 解析。
// 对位 VSCode `IEditorResolverService`
// （`src/vs/workbench/services/editor/common/editorResolverService.ts`）：
// `registerEditor(editor)` → `IDisposable`、`resolveEditor(input)`、`getEditors(resource)`。
//
// 仓内差异（写明白，避免当成 VSCode 全量能力）：
// - 只处理 `contributes.customEditors`；不做默认编辑器关联（default editor association）
//   与 `workbench.editorAssociations` 设置。
// - `resolveEditor` 直接返回 viewType：本仓没有 `EditorInput` / `ResolvedEditor` 抽象，
//   选中的编辑器由 `IEditorService` 消费。

#include "base/common/lifecycle/IDisposable.h"
#include "workbench/common/contributions/ContributionParser.h"
#include "workbench/common/editor/IEditorProvider.h"
#include "workbench/common/editor/ResourceRef.h"

#include <QHash>
#include <QList>
#include <QString>

#include <memory>

namespace nextpilot::plotscope::workbench {

class EditorResolverService
{
public:
    // customEditor viewType 跨 owner 全局唯一。与既有声明冲突时返回 false 并告警。
    bool validate(const ContributesDoc &doc, const QString &owner) const;

    // 调用方负责先 validate。
    void declare(const ContributesDoc &doc, const QString &owner);

    // 按 owner 整批撤声明；provider 由持有方在 unmount 时调 `unregisterEditor`。
    void undeclare(const QString &owner);

    QList<ContributedCustomEditor> allCustomEditors() const { return m_editors; }
    QList<ContributedCustomEditor> customEditorsOf(const QString &owner) const;
    QString editorOwner(const QString &viewType) const;

    // 对位 `IEditorResolverService.registerEditor`：owner 必须等于该 viewType 的声明者
    //（防冒名），未声明一律拒；返回句柄，dispose 即撤该条。
    std::unique_ptr<base::IDisposable> registerEditor(const QString &viewType, IEditorProvider *provider,
                                                      const QString &owner);
    // 对位 `getEditors(resource)` 的注册面：按 viewType 取 provider（未注册返回 nullptr）。
    IEditorProvider *providerFor(const QString &viewType) const;
    // 对位 `resolveEditor`：按 selector（mime / filenamePattern）与 priority 取 viewType。
    QString resolveEditor(const ResourceRef &ref) const;

private:
    struct ProviderEntry
    {
        IEditorProvider *provider = nullptr; // 借用，不拥有
        QString owner;
        bool disposed = false;
    };

    QList<ContributedCustomEditor> m_editors;
    QHash<QString, ProviderEntry> m_providers; // viewType -> provider + owner
};

} // namespace nextpilot::plotscope::workbench
