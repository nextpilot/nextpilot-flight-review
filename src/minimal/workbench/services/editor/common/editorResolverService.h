#pragma once

// customEditor 的声明 + provider 注册 + resource→viewType 解析的**读回接口**。
// 对位 VSCode `IEditorResolverService`
// （`src/vs/workbench/services/editor/common/editorResolverService.ts`）：
// `registerEditor(editor)` → `IDisposable`、`resolveEditor(input)`、`getEditors(resource)`、
// `setEditorAssociation`。
//
// 实现在 `workbench/services/editor/browser/editorResolverService.h/.cpp`
// （`EditorResolverService`），与 editorService 的 common 接口 + browser 实现同构。
//
// 仓内差异（写明白，避免当成 VSCode 全量能力）：
// - `resolveEditor` 直接返回 viewType（字符串），不构造 `EditorInput` 对象：解析层与
//   模型层分离，选中的 viewType 由 `IEditorService` 消费并建对应 `EditorInput`。
// - 关联设置的物理落点由 `IConfigurationService` 承载（键 `workbench.editorAssociations`），
//   与基准一致；`setEditorAssociation` 只写用户层。

#include "base/common/lifecycle.h"
#include "workbench/common/contributions.h"
#include "workbench/common/editor/editorInput.h"
#include "workbench/common/editor/editorInput.h"

#include <QList>
#include <QString>
#include <QStringList>

#include <memory>

namespace nextpilot::plotscope::workbench {

class IEditorResolverService
{
public:
    virtual ~IEditorResolverService() = default;

    // customEditor viewType 跨 owner 全局唯一。与既有声明冲突时返回 false 并告警。
    virtual bool validate(const IExtensionContributions &doc, const QString &owner) const = 0;

    // 调用方负责先 validate。
    virtual void declare(const IExtensionContributions &doc, const QString &owner) = 0;

    // 按 owner 整批撤声明；provider 由持有方在 unmount 时调 `unregisterEditor`。
    virtual void undeclare(const QString &owner) = 0;

    virtual QList<IWebviewEditor> allCustomEditors() const = 0;
    virtual QList<IWebviewEditor> customEditorsOf(const QString &owner) const = 0;
    virtual QStringList declaredOwners() const = 0;
    virtual QString editorOwner(const QString &viewType) const = 0;

    // 对位 VSCode `registerEditor(globPattern, editorInfo, options, factoryObject): IDisposable`
    //（editorResolverService.ts:419-424）：一次调用完成 selector 声明 + provider 注册，
    // 返回 IDisposable 精确撤销该条。C++ 承载：editorInfo 的 id/label/priority/selector
    // 合入 IWebviewEditor；factoryObject 的 createEditorInput 由 CustomTextEditorProvider 承载
    //（QWidget 工厂对位 VSCode 的 EditorInput 工厂，语言差异）。
    // viewType 跨 owner 全局唯一；与既有声明冲突返回 nullptr（承载基准 throw）。
    virtual std::unique_ptr<base::IDisposable> registerEditor(const IWebviewEditor &editor,
                                                              CustomTextEditorProvider *provider) = 0;
    // 重载：声明已由扩展点 declare 写入时，仅为该 viewType 挂 provider（扩展点解析路径用）。
    // owner 必须等于声明者，防冒名；返回 IDisposable 只撤 provider 注册，不动声明。
    virtual std::unique_ptr<base::IDisposable>
    registerEditor(const QString &viewType, CustomTextEditorProvider *provider, const QString &owner) = 0;
    // 对位 `getEditors(resource)` 的注册面：按 viewType 取 provider（未注册返回 nullptr）。
    virtual CustomTextEditorProvider *providerFor(const QString &viewType) const = 0;
    // 对位 `resolveEditor`：按 selector（mime / filenamePattern / scheme）选择编辑器。
    // 裁决顺序与基准一致：用户关联（workbench.editorAssociations）→ default 优先的
    // customEditor → builtin 兜底；option 不参与默认裁决。
    virtual QString resolveEditor(const IResourceEditorInput &ref) const = 0;
    // 对位 `resolveEditor({ resource, forceOpenAs })`：forceViewType 非空时按该 viewType
    // 解析（option 也生效），用于 `Reopen Editor With...` 的当场切换。
    virtual QString resolveEditor(const IResourceEditorInput &ref, const QString &forceViewType) const = 0;

    // 对位 `getEditors(resource)`：列出该资源的候选编辑器（builtin → default → option），
    // 供 `Reopen Editor With...` 的候选列表。只回声明了 selector 且 provider 在位的条目。
    virtual QList<IWebviewEditor> getEditors(const IResourceEditorInput &ref) const = 0;

    // 对位基准 `EditorMatches.conflictingDefault`（common/editorResolverService.ts:276，
    // 判定 browser:787-789）：无用户关联、且 canSupportResource 放行后默认候选多于一个时 true。
    // EditorService 打开资源后据此弹冲突提示（对位 doHandleConflictingDefaults:960-996）。
    virtual bool hasConflictingDefault(const IResourceEditorInput &ref) const = 0;

    // 对位 `setEditorAssociation({ editorId, filePattern })`：把某个 glob 关联到编辑器
    // （editorId 传 "default" 表示退回内置）。写入用户层 `workbench.editorAssociations`。
    virtual bool setEditorAssociation(const QString &filePattern, const QString &editorId) = 0;
    // 关联读回：命中返回编辑器 id（"default" 表示内置），未命中返回空串。
    virtual QString editorAssociationFor(const IResourceEditorInput &ref) const = 0;
};

} // namespace nextpilot::plotscope::workbench
