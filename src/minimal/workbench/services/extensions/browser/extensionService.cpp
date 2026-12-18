#include "platform/actions/common/actions.h"
#include "workbench/services/actions/common/menusExtensionPoint.h" // place→MenuId 走单表
#include "base/common/lifecycle.h"
#include "workbench/common/views.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "platform/configuration/common/configurationService.h"
#include "workbench/browser/parts/statusbar/statusbarPart.h"
#include "workbench/services/themes/browser/workbenchThemeService.h"
#include "workbench/services/views/common/viewsService.h"
#include "extensionService.h"

#include "platform/commands/common/commands.h"
#include "platform/environment/common/environment.h"
#include "workbench/services/extensions/common/extensions.h"
#include "workbench/services/extensions/common/extensionsRegistry.h"
#include "extensionsScannerService.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonObject>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

namespace {

// VSCode manifest 的声明面在扩展登记时就挂进工作台，不等到 activate：
// 命令面板/菜单/快捷键编辑器读 commands；视图/自定义编辑器读 views/customEditors。
void registerContributedCommands(nextpilot::plotscope::instantiation::InstantiationService &services,
                                 const IExtensionDescription &description)
{
    auto *commands = services.accessor().get(Extensions::CommandService);
    if (!commands)
    {
        qWarning() << "[ExtensionService] ICommandService 不可用，跳过命令贡献:" << description.identifier;
        return;
    }

    for (const ICommand &declared : description.contributes.commands)
    {
        if (declared.command.isEmpty())
            continue;

        nextpilot::plotscope::commands::CommandPresentation metadata;
        metadata.id = declared.command;
        metadata.title = declared.title;
        metadata.category = declared.category;
        metadata.icon = declared.icon;
        metadata.provider = description.identifier;
        for (const IMenu &item : description.contributes.menuItems)
            if (item.place == QLatin1String("commandPalette") && item.command == declared.command &&
                !item.when.isEmpty())
                metadata.when = item.when;
        if (!nextpilot::plotscope::commands::commandsRegistry().addCommandPresentation(metadata))
            qWarning() << "[ExtensionService] duplicate command contribution:" << declared.command;
    }

    // 对位基准 `menus.commandPalette` 贡献点：扩展命令显式贡献到 MenuId.CommandPalette，
    // 命令面板 provider 从该菜单收集（不再全量遍历命令注册表）。owner=扩展 id，卸载可整批撤销。
    for (const IMenu &item : description.contributes.menuItems)
    {
        if (item.place != QLatin1String("commandPalette"))
            continue;
        if (item.command.isEmpty())
            continue;
        // group 为 "group@N"，order 由后缀给出（基准 menus.commandPalette 排序归外壳）。
        int order = 0;
        const int at = item.group.lastIndexOf(QLatin1Char('@'));
        if (at >= 0)
        {
            bool ok = false;
            const int parsed = item.group.mid(at + 1).toInt(&ok);
            if (ok)
                order = parsed;
        }
        RibbonMenuItem menuItem(item.command, item.group, item.when, QVariant(), order, description.identifier);
        (void)menuRegistry().appendMenuItem(MenuId::commandPalette(), menuItem);
    }
}

// 视图声明（viewsContainers/views/customEditors）与命令同一时机挂载。
// 运行期的 provider 仍由扩展在 initialize 里注册；这里只落 manifest 声明。
void registerContributedViews(nextpilot::plotscope::instantiation::InstantiationService &services,
                              const IExtensionDescription &description)
{
    auto *views = &viewsRegistry();
    auto *editors = services.accessor().get(Extensions::EditorResolverService);
    if (!views || !editors)
    {
        qWarning() << "[ExtensionService] ViewsRegistry/EditorResolverService 不可用，跳过视图贡献:"
                   << description.identifier;
        return;
    }
    // 两块先各自 validate 通过再写，保持"整份登记或整份拒绝"，不留半挂载。
    // 对位基准 views 扩展点与 customEditors 扩展点各自注册；此处同函数内保持原子性判断。
    const QString &owner = description.identifier;
    if (owner.isEmpty() || !views->validate(description.contributes, owner) ||
        !editors->validate(description.contributes, owner))
    {
        qWarning() << "[ExtensionService] 视图声明未登记（全局 id 冲突）:" << description.identifier;
        return;
    }
    views->declare(description.contributes, owner);
    editors->declare(description.contributes, owner);
}

void registerContributedMenus(nextpilot::plotscope::instantiation::InstantiationService &services,
                              const IExtensionDescription &description)
{
    auto *menus = &menuRegistry();
    if (!menus)
    {
        qWarning() << "[ExtensionService] MenuRegistry 不可用，跳过菜单贡献:" << description.identifier;
        return;
    }
    for (const IMenu &declared : description.contributes.menuItems)
    {
        if (declared.command.isEmpty() || declared.place.isEmpty())
            continue;
        // place key → 不透明 MenuId 走 menusExtensionPoint 单表（对位基准
        // menusExtensionPoint.ts，贡献按 MenuId 登记而非 place 原串）。
        const QString menuId = menuIdForPlace(declared.place);
        if (menuId.isEmpty())
            continue;
        // 基准 IMenuItem 字段（command/group/when/order）+ Ribbon 扩展（owner/label/icon/actionId）。
        RibbonMenuItem item(declared.command, declared.group, declared.when, QVariant(), declared.order,
                            description.identifier, declared.label, declared.icon, declared.command);
        (void)menus->appendMenuItem(menuId, item);
    }
}

void registerContributedColors(nextpilot::plotscope::instantiation::InstantiationService &services,
                               const IExtensionDescription &description)
{
    auto *themes = services.accessor().get(Extensions::ThemeManager);
    if (!themes)
    {
        qWarning() << "[ExtensionService] WorkbenchThemeService 不可用，跳过颜色贡献:" << description.identifier;
        return;
    }
    if (!description.contributes.colors.isEmpty())
        themes->registerExtensionColors(description.identifier, description.contributes.colors);
}

void registerContributedConfigurations(nextpilot::plotscope::instantiation::InstantiationService &services,
                                       const IExtensionDescription &description)
{
    auto *configurations = services.accessor().get(Extensions::ConfigSpecs);
    if (!configurations)
    {
        qWarning() << "[ExtensionService] ConfigurationService 不可用，跳过配置贡献:" << description.identifier;
        return;
    }
    if (!description.contributes.configurations.isEmpty())
        configurations->declare(description.identifier, description.contributes.configurations);
}

void registerContributedThemeTokens(nextpilot::plotscope::instantiation::InstantiationService &services,
                                    const IExtensionDescription &description)
{
    auto *themes = services.accessor().get(Extensions::ThemeManager);
    if (!themes)
    {
        qWarning() << "[ExtensionService] WorkbenchThemeService 不可用，跳过主题令牌贡献:" << description.identifier;
        return;
    }
}

// 对位基准 `IActivationEventsReader` 的实现（extHost 侧 SyncedActivationEventsReader、
// 工作台侧 ImplicitActivationAwareReader）：本仓只读描述里声明的 activationEvents，
// 没有隐式激活事件推导，故不另立对外类型名。
struct ActivationEventsReader final : IActivationEventsReader
{
    QStringList readActivationEvents(const IExtensionDescription &description) const override
    {
        return description.activationEvents;
    }
};

} // namespace

ExtensionService::ExtensionService(nextpilot::plotscope::instantiation::InstantiationService &services)
    : m_services(services), m_activationEventsReader(std::make_unique<ActivationEventsReader>()),
      m_registry(*m_activationEventsReader)
{
}

ExtensionService::~ExtensionService()
{
    // 按激活逆序反激活，确保扩展注册的命令/回调在容器销毁前撤销。
    // 先摘 id 再 dispose：即使 dispose 抛异常，析构循环也不会活锁或漏掉其余扩展。
    while (!m_activatedOrder.isEmpty())
    {
        const QString extensionId = m_activatedOrder.takeLast();
        auto it = m_entries.find(extensionId);
        if (it == m_entries.end() || !it->second.instance)
            continue;
        try
        {
            if (auto *disposable = dynamic_cast<nextpilot::plotscope::base::IDisposable *>(it->second.instance.get()))
                disposable->dispose();
        }
        catch (...)
        {
            qWarning() << "[ExtensionService] dispose threw:" << extensionId;
        }
        it->second.instance.reset();
    }
}

bool ExtensionService::registerExtension(const IExtensionDescription &description, ExtensionFactory factory)
{
    // 纯声明扩展允许无工厂——只 mount contributes，激活时直接标记 active。
    if (description.identifier.isEmpty() || m_entries.find(description.identifier) != m_entries.end())
        return false;

    // core./app. 是工作台内置保留命名空间；外部扩展借用会抢占 view/owner/命令。
    const bool reservedNamespace = description.identifier.startsWith(QStringLiteral("core.")) ||
                                   description.identifier.startsWith(QStringLiteral("app."));
    if (!description.isBuiltin && reservedNamespace)
    {
        qWarning() << "[ExtensionService] reserved extension id rejected:" << description.identifier;
        return false;
    }
    Entry entry;
    entry.factory = std::move(factory);
    m_entries.emplace(description.identifier, std::move(entry));
    m_registry.deltaExtensions({description}, {});
    // 依赖成环的扩展会被描述注册表整批剔除（对位基准 deltaExtensions 的 removedDueToLooping）；
    // 登记表跟着回滚，不留「有工厂没描述」的半登记状态。
    if (!m_registry.containsExtension(description.identifier))
    {
        m_entries.erase(description.identifier);
        qWarning().noquote() << "[ExtensionService] rejected, dependencies loop:" << description.identifier;
        return false;
    }
    bindContributedSurfaces(description);
    m_boundSurfaces.insert(description.identifier);
    // 对位基准 :335：描述集合变化后重算受影响扩展点的声明集。
    doHandleExtensionPoints({description});
    return true;
}

void ExtensionService::initialize()
{
    // 对位 VSCode `ExtensionService.initialize()`：扫描扩展目录并登记候选扩展，供 activateByEvent 使用。
    // 扫描根只从容器取 environment 服务（--extensions-dir / PS_EXTENSIONS_DIR 已在组合根构造时注入），
    // 不另读环境变量，避免第二份权威。
    auto *env = m_services.accessor().get(nextpilot::plotscope::workbench::Extensions::EnvironmentService);
    // 服务缺失要留痕：它与"合法空根"是两回事（前者是装配顺序被改动的排查线索），不能混为一谈。
    if (!env)
        qWarning().noquote() << "[extensions] environment 服务不可用，扫描根按空目录处理（装配顺序需排查）";
    const QString root = env ? env->extensionsDir() : QString();
    // 空根不特判：scanNativeExtensions("") 返回空报告。
    const NativeScanReport report = scanNativeExtensions(root);
    for (const ParseIssue &issue : report.issues)
        qWarning().noquote() << "[extensions] issue:" << issue.keyPath << "-" << issue.message;

    for (const NativeExtensionCandidate &cand : report.candidates)
    {
        IExtensionDescription description;
        description.identifier = cand.identifier;
        description.name = cand.name;
        description.version = cand.version;
        description.isBuiltin = false;
        description.activationEvents = cand.activationEvents;
        description.contributes = cand.contributes;
        description.rawContributions = cand.rawContributions;
        // 纯声明扩展允许无工厂（注册期挂 contributes，激活时直接标 active）；
        // native 扩展工厂惰性加载（激活期 dlopen）。两者都补缺省 onStartupFinished，
        // 否则 isActivated 永远为假、状态语义不一致。
        if (description.activationEvents.isEmpty())
            description.activationEvents = {QStringLiteral("onStartupFinished")};
        if (!cand.hasNative)
        {
            registerExtension(description, {});
            continue;
        }
        const QString libPath = cand.mainFilePath;
        const QList<NativeProviderDecl> providers = cand.native.providers;
        const QString id = cand.identifier;
        registerExtension(description,
                          [libPath, providers, id](const nextpilot::plotscope::instantiation::ServicesAccessor &)
                              -> IWorkbenchContribution * {
                              const NativeLoadResult loaded = loadNativeProvider(libPath, providers);
                              if (!loaded.error.isEmpty())
                              {
                                  qWarning().noquote() << "[extensions]" << id << "native 加载失败:" << loaded.error;
                                  return nullptr; // 激活失败由 ExtensionService 记 skipped，不拖垮工作台
                              }
                              // 无错误但零 provider：manifest 声明与实际导出不符，宁可跳过也不注册空贡献。
                              if (loaded.providers.isEmpty())
                              {
                                  qWarning().noquote() << "[extensions]" << id << "native 加载成功但零 provider";
                                  return nullptr;
                              }
                              return new NativeProviderContribution(loaded.providers);
                          });
    }
}

bool ExtensionService::unregisterExtension(const QString &extensionId)
{
    auto it = m_entries.find(extensionId);
    if (it == m_entries.end())
        return false;

    // 先走完整反激活/声明面回收；deactivate 对已登记未激活扩展也会清声明。
    (void)deactivateExtension(extensionId);
    const std::optional<IExtensionDescription> removed = m_registry.getExtensionDescription(extensionId);
    m_entries.erase(it);
    m_registry.deltaExtensions({}, {extensionId});
    m_activatedOrder.removeAll(extensionId);
    m_boundSurfaces.remove(extensionId);
    // 对位基准 :335：描述集合变化后重算受影响扩展点的声明集（被删的扩展随之从 users 里消失）。
    if (removed)
        doHandleExtensionPoints({*removed});
    return true;
}

void ExtensionService::bindContributedSurfaces(const IExtensionDescription &description)
{
    registerContributedCommands(m_services, description);
    registerContributedViews(m_services, description);
    registerContributedMenus(m_services, description);
    registerContributedThemeTokens(m_services, description);
    registerContributedColors(m_services, description);
    registerContributedConfigurations(m_services, description);
    // 状态栏项不在声明面（VSCode 无 contributes.statusbar）：由各 contribution 运行时
    // 经 StatusbarService::addEntry 登记；deactivate 时按 extensionId 兜底撤销。
}

void ExtensionService::doHandleExtensionPoints(const QList<IExtensionDescription> &affectedExtensions)
{
    // 基准 :1154 先算受影响扩展点：受影响扩展声明了哪些 contributes 键。
    QSet<QString> affectedExtensionPoints;
    for (const IExtensionDescription &description : affectedExtensions)
    {
        const QJsonObject &raw = description.rawContributions;
        for (auto it = raw.begin(); it != raw.end(); ++it)
            affectedExtensionPoints.insert(it.key());
    }

    const std::function<void(const IMessage &)> messageHandler = [](const IMessage &msg) {
        handleExtensionPointMessage(msg);
    };
    // 基准 :1166 用全部扩展描述重建（不是只用受影响的那份）。
    const QList<IExtensionDescription> availableExtensions = m_registry.getAllExtensionDescriptions();
    for (ExtensionPoint *extensionPoint : ExtensionsRegistry.getExtensionPoints())
    {
        // 基准 :1170 `if (affectedExtensionPoints[extensionPoint.name] && ...)`：
        // 只重算本次受影响的点，其余点保持原 users 与 handler 状态。
        if (!affectedExtensionPoints.contains(extensionPoint->name()))
            continue;
        handleExtensionPoint(*extensionPoint, availableExtensions, messageHandler);
    }
}

void ExtensionService::handleExtensionPoint(ExtensionPoint &extensionPoint,
                                            const QList<IExtensionDescription> &availableExtensions,
                                            const std::function<void(const IMessage &)> &messageHandler)
{
    // 基准 :1232 为每个声明了该键的扩展构造一条 user（description + value + collector）。
    // 承载差异：value 取 manifest 原始 JSON（rawContributions），基准取已解释的 contributes 结构。
    QList<IExtensionPointUser> users;
    for (const IExtensionDescription &description : availableExtensions)
    {
        if (!description.rawContributions.contains(extensionPoint.name()))
            continue;
        users.append(
            IExtensionPointUser{description, description.rawContributions.value(extensionPoint.name()),
                                ExtensionMessageCollector(messageHandler, description, extensionPoint.name())});
    }
    extensionPoint.acceptUsers(users);
}

void ExtensionService::handleExtensionPointMessage(const IMessage &msg)
{
    // 基准 :1186 按 severity 落日志（并给 under development 扩展弹通知、发 telemetry）；
    // 本仓无通知服务与 telemetry，只落日志。
    const QString text = QStringLiteral("[%1]: %2").arg(msg.extensionId, msg.message);
    if (msg.type == foundation::Severity::Info)
        qInfo().noquote() << text;
    else
        qWarning().noquote() << text;
}

bool ExtensionService::activateExtension(const QString &extensionId, const QStringList &disabledIds,
                                         QSet<QString> &stack, QHash<QString, QString> &skipped)
{
    auto it = m_entries.find(extensionId);
    const std::optional<IExtensionDescription> description = m_registry.getExtensionDescription(extensionId);
    if (it == m_entries.end() || !description)
    {
        skipped.insert(extensionId, QStringLiteral("未登记"));
        return false;
    }
    if (disabledIds.contains(extensionId))
    {
        skipped.insert(extensionId, QStringLiteral("已禁用"));
        return false;
    }
    // 已激活判定：instance 非空（有工厂且已创建）或已在激活序表中（无工厂纯声明）。
    // 只查 m_activatedOrder 会让重复事件重复 append；只查 instance 会让纯声明扩展
    // 每次都重走激活。
    if (it->second.instance || m_activatedOrder.contains(extensionId))
        return true;
    if (stack.contains(extensionId))
    {
        skipped.insert(extensionId, QStringLiteral("依赖环"));
        return false;
    }

    stack.insert(extensionId);
    struct StackGuard
    {
        QSet<QString> &stack;
        QString id;
        ~StackGuard() { stack.remove(id); }
    } guard{stack, extensionId};

    for (const QString &dependency : description->dependencies)
        if (!activateExtension(dependency, disabledIds, stack, skipped))
        {
            // 保留最早、最具体的原因（例如依赖环），不被泛化的“依赖未激活”覆盖。
            if (!skipped.contains(extensionId))
                skipped.insert(extensionId, QStringLiteral("依赖未激活: %1").arg(dependency));
            return false;
        }

    // deactivate 已回收声明面；再次激活必须重新挂载，provider 注册才有 owner 可对。
    if (!m_boundSurfaces.contains(extensionId))
    {
        bindContributedSurfaces(*description);
        m_boundSurfaces.insert(extensionId);
    }

    std::unique_ptr<IWorkbenchContribution> instance;
    if (it->second.factory)
    {
        try
        {
            instance.reset(it->second.factory(m_services.accessor()));
            if (!instance)
            {
                skipped.insert(extensionId, QStringLiteral("工厂返回空"));
                return false;
            }
            // 对位基准：ctor 已完成装配，无 initialize 后置钩子。
        }
        catch (...)
        {
            skipped.insert(extensionId, QStringLiteral("激活异常: %1").arg(extensionId));
            return false;
        }
    }
    // 无工厂（纯声明扩展）：contributes 已在注册期挂载，激活直接标记 active。

    it->second.instance = std::move(instance);
    m_activatedOrder.append(extensionId);
    return true;
}

QHash<QString, QString> ExtensionService::activateByEvent(const QString &activationEvent,
                                                          const QStringList &disabledIds)
{
    QHash<QString, QString> skipped;
    QSet<QString> stack;
    // 候选来自描述注册表的「激活事件 → 扩展」反向索引，顺序即 registry 的桶序 + identifier 序。
    // "*" 在本仓当通配：基准由 ExtensionsActivator 在 startup 阶段单激活 "*" 桶，本仓无分阶段
    // activator，故事件触发时把 "*" 桶一并带上。
    QList<IExtensionDescription> candidates = m_registry.getExtensionDescriptionsForActivationEvent(activationEvent);
    if (activationEvent != QStringLiteral("*"))
        candidates += m_registry.getExtensionDescriptionsForActivationEvent(QStringLiteral("*"));
    for (const IExtensionDescription &description : candidates)
        (void)activateExtension(description.identifier, disabledIds, stack, skipped);
    return skipped;
}

bool ExtensionService::deactivateExtension(const QString &extensionId)
{
    auto it = m_entries.find(extensionId);
    if (it == m_entries.end())
        return false;

    // 激活状态以 m_activatedOrder 为准（无工厂纯声明扩展激活后 instance 为空，
    // 但仍是 active——反激活照常走 dispose/回收路径）。
    const bool wasActive = m_activatedOrder.contains(extensionId);
    if (it->second.instance)
    {
        try
        {
            if (auto *disposable = dynamic_cast<nextpilot::plotscope::base::IDisposable *>(it->second.instance.get()))
                disposable->dispose();
        }
        catch (...)
        {
            qWarning() << "[ExtensionService] deactivate dispose threw:" << extensionId;
        }
        it->second.instance.reset();
    }
    if (wasActive)
        m_activatedOrder.removeAll(extensionId);

    // 声明面在 registerExtension 时已挂载，不依赖是否激活；卸载必须无条件回收，
    // 否则未激活扩展会在全局注册表里留下无主条目。
    m_boundSurfaces.remove(extensionId);
    if (m_services.accessor().get(Extensions::CommandService))
        (void)nextpilot::plotscope::commands::commandsRegistry().removeCommandPresentations(extensionId);
    // 先销毁该 owner 已打开的 ViewPane/dock，再撤声明；否则声明没了，
    // ViewsService 已无法按 owner 找到并关闭活实例。
    if (auto *viewsService = m_services.accessor().get(Extensions::ViewsService))
        (void)viewsService->closeViewsOfOwner(extensionId);
    if (auto *views = &viewsRegistry())
        views->undeclare(extensionId);
    if (auto *editors = m_services.accessor().get(Extensions::EditorResolverService))
        editors->undeclare(extensionId);
    if (auto *providers = m_services.accessor().get(Extensions::ViewProviderService))
        providers->unregisterOwner(extensionId);
    if (auto *menus = &menuRegistry())
    {
        menus->removeMenuItemsByOwner(extensionId);
        menus->removeMenuMetadata(extensionId);
    }
    if (auto *statusbar = m_services.accessor().get(Extensions::StatusbarSpecs))
        statusbar->unregisterSpecsByExtensionId(extensionId);
    if (auto *themes = m_services.accessor().get(Extensions::ThemeManager))
    {
        themes->unregisterExtensionColors(extensionId);
    }
    if (auto *configurations = m_services.accessor().get(Extensions::ConfigSpecs))
        configurations->undeclare(extensionId);
    return wasActive;
}

bool ExtensionService::isActivated(const QString &extensionId) const
{
    // 以激活序表为准，而不是 instance 非空：无工厂纯声明扩展激活后
    // 没有 contribution 实例，但状态必须是 active。
    return m_activatedOrder.contains(extensionId);
}

QStringList ExtensionService::getActivatedExtensions() const { return m_activatedOrder; }

QList<IExtensionDescription> ExtensionService::getExtensions() const
{
    return m_registry.getAllExtensionDescriptions();
}

} // namespace nextpilot::plotscope::workbench
