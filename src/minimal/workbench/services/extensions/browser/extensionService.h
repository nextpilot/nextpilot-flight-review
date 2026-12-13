#pragma once

#include "workbench/services/extensions/common/extensions.h"
#include "workbench/common/contributions.h"

#include <QSet>
#include <QStringList>

#include <functional>
#include <map>
#include <memory>

namespace nextpilot::plotscope::workbench {

// minimal 的内置扩展运行时：登记描述 + 工厂，按 activationEvents 激活。
// 独立的 extension host 进程/RPC 不在本类职责内；本类只负责同进程内置扩展。
class ExtensionService final : public IExtensionService
{
public:
    // 对位基准 `IConstructorSignature`：工厂拿 ServicesAccessor 在构造期注入依赖，
    // 不再有 initialize 后置钩子。
    using ExtensionFactory =
        std::function<IWorkbenchContribution *(const nextpilot::plotscope::instantiation::ServicesAccessor &)>;

    explicit ExtensionService(nextpilot::plotscope::instantiation::InstantiationService &services);
    ~ExtensionService() override;

    // 对位 IExtensionService.initialize()：扫 extensionsDir 并登记候选扩展（声明式 + native）。
    void initialize() override;
    // 登记一个扩展；identifier 重复返回 false。isBuiltin 由 description 携带，
    // core./app. 保留命名空间只放行 isBuiltin=true（边界唯一实现在此）。
    bool registerExtension(const IExtensionDescription &description, ExtensionFactory factory);
    // 彻底移除已登记扩展（区别于 deactivate：deactivate 保留登记以便再次激活）：
    // 先反激活/回收声明面，再从登记表删除，之后可用同一 id 重新 register。
    bool unregisterExtension(const QString &extensionId);

    QHash<QString, QString> activateByEvent(const QString &activationEvent, const QStringList &disabledIds) override;
    bool deactivateExtension(const QString &extensionId) override;
    bool isActivated(const QString &extensionId) const override;
    QStringList getActivatedExtensions() const override;
    QList<IExtensionDescription> getExtensions() const override;

    // 数据格式声明目录（仓内扩展点 contributes.datatypes 的汇总面；基准无对位物，
    // 见 docs/design/vscode-alignment.md §3.1）：汇总所有登记的条目，
    // 供宿主按后缀/首行发现"谁解析这种字节"。
    // 声明随 register/unregister 增量维护，无需 dataload 反查任何 toolbox。
    const DatatypesRegistry &datatypesRegistry() const override { return m_datatypesRegistry; }

    // 运行期直接声明格式（不伪装成 extension）：dataload 把 SPI parser 的格式声明
    // 投影进来，ExtensionService 只做汇总。owner 用于撤销（对位按 owner 整批撤口径）。
    // 运行期直接声明数据格式（dataload 投影 SPI parser 格式声明的路径）。
    // 对位物：无（仓内扩展键 contributes.datatypes，基准无此键）。
    void declareDatatypes(const QString &owner, const QList<ILanguageContribution> &datatypes) override;
    void undeclareDatatypes(const QString &owner) override;

    int registeredCount() const { return static_cast<int>(m_entries.size()); }

private:
    struct Entry
    {
        IExtensionDescription description;
        ExtensionFactory factory;
        std::unique_ptr<IWorkbenchContribution> instance;
    };

    bool matchesActivationEvent(const IExtensionDescription &description, const QString &event) const;
    void bindContributedSurfaces(const IExtensionDescription &description);
    void rebuildDatatypesRegistry(); // unregister 后按剩余登记顺序重建格式声明目录
    bool activateExtension(const QString &extensionId, const QStringList &disabledIds, QSet<QString> &stack,
                           QHash<QString, QString> &skipped);

    nextpilot::plotscope::instantiation::InstantiationService &m_services;
    std::map<QString, Entry> m_entries;
    QStringList m_order;
    QStringList m_activatedOrder;
    QSet<QString> m_boundSurfaces;
    DatatypesRegistry m_datatypesRegistry;                           // contributes.datatypes 汇总（格式发现数据面）
    QHash<QString, QList<ILanguageContribution>> m_runtimeDatatypes; // owner → 运行期直接声明
};

} // namespace nextpilot::plotscope::workbench
