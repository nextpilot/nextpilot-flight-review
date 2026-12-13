#pragma once

// EditorResolverService（实现）：见 common/editorResolverService.h 的接口定义与基准对位。
// 与 editorService 同构：接口在 services/editor/common，实现在 services/editor/browser。

#include "workbench/services/editor/common/editorResolverService.h"
#include "platform/configuration/common/configuration.h"
#include "platform/instantiation/common/instantiation.h"

#include <QHash>
#include <QList>

#include <memory>

namespace nextpilot::plotscope::workbench {

class EditorResolverService final : public IEditorResolverService
{
public:
    // 关联设置的物理承载（`workbench.editorAssociations`）。外壳在服务装配期注入；
    // 未注入时关联读回为空、写入返回 false（独立测试可只测声明/解析）。
    void setConfigurationService(IConfigurationService *service) { m_configuration = service; }

    bool validate(const IExtensionContributions &doc, const QString &owner) const override;
    void declare(const IExtensionContributions &doc, const QString &owner) override;
    void undeclare(const QString &owner) override;

    QList<IWebviewEditor> allCustomEditors() const override { return m_editors; }
    QList<IWebviewEditor> customEditorsOf(const QString &owner) const override;
    QStringList declaredOwners() const override;
    QString editorOwner(const QString &viewType) const override;

    std::unique_ptr<base::IDisposable> registerEditor(const IWebviewEditor &editor,
                                                      CustomTextEditorProvider *provider) override;
    std::unique_ptr<base::IDisposable> registerEditor(const QString &viewType, CustomTextEditorProvider *provider,
                                                      const QString &owner) override;
    CustomTextEditorProvider *providerFor(const QString &viewType) const override;
    QString resolveEditor(const IResourceEditorInput &ref) const override;
    QString resolveEditor(const IResourceEditorInput &ref, const QString &forceViewType) const override;
    QList<IWebviewEditor> getEditors(const IResourceEditorInput &ref) const override;
    bool hasConflictingDefault(const IResourceEditorInput &ref) const override;
    bool setEditorAssociation(const QString &filePattern, const QString &editorId) override;
    QString editorAssociationFor(const IResourceEditorInput &ref) const override;

private:
    struct ProviderEntry
    {
        CustomTextEditorProvider *provider = nullptr; // 借用，不拥有
        QString owner;
        bool disposed = false;
    };

    // 该条声明的 selector 是否命中资源（mime / filenamePattern / scheme 任一路）。
    // glob 匹配对位基准 globMatchesResource（common/editorResolverService.ts:483-496）：
    // 被排除的 scheme（settings / extension / webviewPanel / workspaceTrust）不匹配任何 glob。
    static bool selectorMatches(const IWebviewEditor &editor, const IResourceEditorInput &ref);
    // 资源 scheme：显式前缀（如 settings:）取前缀，否则按文件路径算 "file"。
    static QString schemeOf(const IResourceEditorInput &ref);
    // 基准 globMatchesResource 的四类排除 scheme。
    static bool isGlobExcludedScheme(const QString &scheme);
    // 声明的 canSupportResource 是否放行该资源（空=全支持）。对位基准
    // findMatchingEditors:676 / getDefaultEditorSelection:777,786 / findEditor:806。
    static bool canSupport(const IWebviewEditor &editor, const IResourceEditorInput &ref);
    // 该声明是否命中资源且 provider 在位且 canSupportResource 放行（裁决阶段的统一入口）。
    bool isCandidate(const IWebviewEditor &editor, const IResourceEditorInput &ref) const;
    // 默认裁决（无用户关联时）：对位基准 getDefaultEditorSelection（browser:753-796）。
    QString resolveWithoutAssociation(const IResourceEditorInput &ref) const;
    // 默认编辑器本体（id==default）：对位基准 resolveEditor:190 的兜底 getEditor(DEFAULT_EDITOR_ASSOCIATION.id)。
    QString defaultEditorFor(const IResourceEditorInput &ref) const;

    QList<IWebviewEditor> m_editors;
    QHash<QString, ProviderEntry> m_providers; // viewType -> provider + owner
    IConfigurationService *m_configuration = nullptr;
};

} // namespace nextpilot::plotscope::workbench

// 服务标识：对位 VSCode `src/vs/workbench/services/editor/common/editorResolverService.ts`
// 的 `IEditorResolverService = createDecorator('editorResolverService')`。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<
    ::nextpilot::plotscope::workbench::EditorResolverService>
    EditorResolverService{"editorResolverService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
