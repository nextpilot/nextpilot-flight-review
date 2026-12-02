#include "ExtensionService.h"

#include "WorkbenchServiceIds.h"
#include "platform/commands/common/ICommandService.h"
#include "environment/IEnvironmentService.h"
#include "workbench/services/extensions/common/ExtensionScanner.h"
#include "NativeExtensionLoader.h"

#include <QDebug>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

namespace {

// VSCode manifest 的声明面在扩展登记时就挂进工作台，不等到 activate：
// 命令面板/菜单/快捷键编辑器读 commands；视图/自定义编辑器读 views/customEditors。
void registerContributedCommands(nextpilot::plotscope::instantiation::InstantiationService &services,
                                 const ExtensionDescription &description)
{
    auto *commands = services.accessor().get(kCommandServiceId);
    if (!commands)
    {
        qWarning() << "[ExtensionService] ICommandService 不可用，跳过命令贡献:" << description.identifier;
        return;
    }

    for (const ContributedCommand &declared : description.contributes.commands)
    {
        if (declared.command.isEmpty())
            continue;

        nextpilot::plotscope::commands::CommandMetadata metadata;
        metadata.id = declared.command;
        metadata.title = declared.title;
        metadata.category = declared.category;
        metadata.icon = declared.icon;
        metadata.provider = description.identifier;
        for (const CommandPaletteMenuItem &item : description.contributes.commandPalette)
            if (item.command == declared.command && !item.when.isEmpty())
                metadata.when = item.when;
        if (!commands->addCommandMetadata(metadata))
            qWarning() << "[ExtensionService] duplicate command contribution:" << declared.command;
    }
}

// 视图声明（viewsContainers/views/customEditors）与命令同一时机挂载。
// 运行期的 provider 仍由扩展在 initialize 里注册；这里只落 manifest 声明。
void registerContributedViews(nextpilot::plotscope::instantiation::InstantiationService &services,
                              const ExtensionDescription &description)
{
    auto *views = services.accessor().get(kViewRegistryServiceId);
    if (!views)
    {
        qWarning() << "[ExtensionService] ViewRegistry 不可用，跳过视图贡献:" << description.identifier;
        return;
    }
    if (!views->declare(description.contributes, description.identifier))
        qWarning() << "[ExtensionService] 视图声明未登记（全局 id 冲突）:" << description.identifier;
}

void registerContributedMenus(nextpilot::plotscope::instantiation::InstantiationService &services,
                              const ExtensionDescription &description)
{
    auto *menus = services.accessor().get(kMenuRegistryServiceId);
    if (!menus)
    {
        qWarning() << "[ExtensionService] MenuRegistry 不可用，跳过菜单贡献:" << description.identifier;
        return;
    }
    for (const ContributedMenuItem &declared : description.contributes.menuItems)
    {
        if (declared.command.isEmpty() || declared.place.isEmpty())
            continue;
        IMenuItem item;
        item.command = declared.command;
        item.actionId = declared.command;
        item.group = declared.group;
        item.when = declared.when;
        item.order = declared.order;
        item.owner = description.identifier;
        item.label = declared.label;
        item.icon = declared.icon;
        menus->appendMenuItem(declared.place, item);
    }
}

void registerContributedColors(nextpilot::plotscope::instantiation::InstantiationService &services,
                               const ExtensionDescription &description)
{
    auto *themes = services.accessor().get(kThemeManagerServiceId);
    if (!themes)
    {
        qWarning() << "[ExtensionService] WorkbenchThemeService 不可用，跳过颜色贡献:" << description.identifier;
        return;
    }
    if (!description.contributes.colors.isEmpty())
        themes->registerExtensionColors(description.identifier, description.contributes.colors);
}

void registerContributedConfigurations(nextpilot::plotscope::instantiation::InstantiationService &services,
                                       const ExtensionDescription &description)
{
    auto *configurations = services.accessor().get(kConfigSpecServiceId);
    if (!configurations)
    {
        qWarning() << "[ExtensionService] ConfigurationService 不可用，跳过配置贡献:" << description.identifier;
        return;
    }
    if (!description.contributes.configurations.isEmpty())
        configurations->declare(description.identifier, description.contributes.configurations);
}

void registerContributedThemeTokens(nextpilot::plotscope::instantiation::InstantiationService &services,
                                    const ExtensionDescription &description)
{
    auto *themes = services.accessor().get(kThemeManagerServiceId);
    if (!themes)
    {
        qWarning() << "[ExtensionService] WorkbenchThemeService 不可用，跳过主题令牌贡献:" << description.identifier;
        return;
    }
    if (!description.contributes.themeTokens.isEmpty())
        themes->registerExtensionTokens(description.identifier, description.contributes.themeTokens);
}

void registerContributedStatuses(nextpilot::plotscope::instantiation::InstantiationService &services,
                                 const ExtensionDescription &description)
{
    auto *statusbar = services.accessor().get(kStatusbarSpecServiceId);
    if (!statusbar)
    {
        qWarning() << "[ExtensionService] StatusbarService 不可用，跳过状态栏贡献:" << description.identifier;
        return;
    }
    for (const StatusbarEntry &declared : description.contributes.statuses)
    {
        if (declared.id.isEmpty())
            continue;
        StatusbarEntry spec = declared;
        spec.provider = description.identifier;
        statusbar->registerSpec(spec);
    }
}

} // namespace

ExtensionService::ExtensionService(nextpilot::plotscope::instantiation::InstantiationService &services)
    : m_services(services)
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
            it->second.instance->dispose();
        }
        catch (...)
        {
            qWarning() << "[ExtensionService] dispose threw:" << extensionId;
        }
        it->second.instance.reset();
    }
}

bool ExtensionService::registerExtension(const ExtensionDescription &description, ExtensionFactory factory)
{
    // IKZ621：纯声明扩展允许无工厂——只 mount contributes，激活时直接标记 active。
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
    entry.description = description;
    entry.factory = std::move(factory);
    m_entries.emplace(description.identifier, std::move(entry));
    m_order.append(description.identifier);
    bindContributedSurfaces(description);
    m_boundSurfaces.insert(description.identifier);
    return true;
}

void ExtensionService::initialize()
{
    // 对位 VSCode `ExtensionService.initialize()`：扫描扩展目录并登记候选扩展，供 activateByEvent 使用。
    // 扫描根只从容器取 environment 服务（--extensions-dir / PS_EXTENSIONS_DIR 已在组合根构造时注入），
    // 不另读环境变量，避免第二份权威。
    auto *env = m_services.accessor().get(nextpilot::plotscope::workbench::kEnvironmentServiceId);
    // 服务缺失要留痕：它与"合法空根"是两回事（前者是装配顺序被改动的排查线索），不能混为一谈。
    if (!env)
        qWarning().noquote() << "[extensions] environment 服务不可用，扫描根按空目录处理（装配顺序需排查）";
    const QString root = env ? env->extensionsDir() : QString();
    // 空根不特判：scanNativeExtensions("") 返回空报告，路径与 A0-M7d 落地时一致。
    const NativeScanReport report = scanNativeExtensions(root);
    for (const ParseIssue &issue : report.issues)
        qWarning().noquote() << "[extensions] issue:" << issue.keyPath << "-" << issue.message;

    for (const NativeExtensionCandidate &cand : report.candidates)
    {
        ExtensionDescription description;
        description.identifier = cand.identifier;
        description.name = cand.name;
        description.version = cand.version;
        description.isBuiltin = false;
        description.activationEvents = cand.activationEvents;
        description.contributes = cand.contributes;
        // IKZ621：纯声明扩展允许无工厂（注册期挂 contributes，激活时直接标 active）；
        // native 扩展工厂惰性加载（激活期 dlopen）。两者都补缺省 onStartupFinished，
        // 否则 isActivated 永远为假、状态语义不一致（IKZ621 评审阻断 C）。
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
        registerExtension(description, [libPath, providers, id]() -> IWorkbenchContribution * {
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
    m_entries.erase(it);
    m_order.removeAll(extensionId);
    m_activatedOrder.removeAll(extensionId);
    m_boundSurfaces.remove(extensionId);
    return true;
}

void ExtensionService::bindContributedSurfaces(const ExtensionDescription &description)
{
    registerContributedCommands(m_services, description);
    registerContributedViews(m_services, description);
    registerContributedMenus(m_services, description);
    registerContributedThemeTokens(m_services, description);
    registerContributedColors(m_services, description);
    registerContributedConfigurations(m_services, description);
    registerContributedStatuses(m_services, description);
}

bool ExtensionService::matchesActivationEvent(const ExtensionDescription &description, const QString &event) const
{
    for (const QString &candidate : description.activationEvents)
        if (candidate == QStringLiteral("*") || candidate == event)
            return true;
    return false;
}

bool ExtensionService::activateExtension(const QString &extensionId, const QStringList &disabledIds,
                                         QSet<QString> &stack, QHash<QString, QString> &skipped)
{
    auto it = m_entries.find(extensionId);
    if (it == m_entries.end())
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
    // 每次都重走激活（IKZ621 评审阻断 C）。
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

    for (const QString &dependency : it->second.description.dependencies)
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
        bindContributedSurfaces(it->second.description);
        m_boundSurfaces.insert(extensionId);
    }

    std::unique_ptr<IWorkbenchContribution> instance;
    if (it->second.factory)
    {
        try
        {
            instance.reset(it->second.factory());
            if (!instance)
            {
                skipped.insert(extensionId, QStringLiteral("工厂返回空"));
                return false;
            }
            instance->initialize(m_services);
        }
        catch (...)
        {
            skipped.insert(extensionId, QStringLiteral("激活异常: %1").arg(extensionId));
            return false;
        }
    }
    // 无工厂（纯声明扩展，IKZ621）：contributes 已在注册期挂载，激活直接标记 active。

    it->second.instance = std::move(instance);
    m_activatedOrder.append(extensionId);
    return true;
}

QHash<QString, QString> ExtensionService::activateByEvent(const QString &activationEvent,
                                                          const QStringList &disabledIds)
{
    QHash<QString, QString> skipped;
    QSet<QString> stack;
    for (const QString &extensionId : m_order)
    {
        auto it = m_entries.find(extensionId);
        if (it == m_entries.end() || !matchesActivationEvent(it->second.description, activationEvent))
            continue;
        (void)activateExtension(extensionId, disabledIds, stack, skipped);
    }
    return skipped;
}

bool ExtensionService::deactivateExtension(const QString &extensionId)
{
    auto it = m_entries.find(extensionId);
    if (it == m_entries.end())
        return false;

    // 激活状态以 m_activatedOrder 为准（IKZ621：无工厂纯声明扩展激活后 instance 为空，
    // 但仍是 active——反激活照常走 dispose/回收路径）。
    const bool wasActive = m_activatedOrder.contains(extensionId);
    if (it->second.instance)
    {
        try
        {
            it->second.instance->dispose();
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
    if (auto *commands = m_services.accessor().get(kCommandServiceId))
        (void)commands->removeCommandMetadata(extensionId);
    // 先销毁该 owner 已打开的 ViewPane/dock，再撤声明；否则声明没了，
    // ViewsService 已无法按 owner 找到并关闭活实例。
    if (auto *viewsService = m_services.accessor().get(kViewsReadbackId))
        (void)viewsService->closeViewsOfOwner(extensionId);
    if (auto *views = m_services.accessor().get(kViewRegistryServiceId))
        views->undeclare(extensionId);
    if (auto *menus = m_services.accessor().get(kMenuRegistryServiceId))
    {
        menus->removeMenuItemsByOwner(extensionId);
        menus->removeMenuMetadata(extensionId);
    }
    if (auto *statusbar = m_services.accessor().get(kStatusbarSpecServiceId))
        statusbar->unregisterSpecsByProvider(extensionId);
    if (auto *themes = m_services.accessor().get(kThemeManagerServiceId))
    {
        themes->unregisterExtensionTokens(extensionId);
        themes->unregisterExtensionColors(extensionId);
    }
    if (auto *configurations = m_services.accessor().get(kConfigSpecServiceId))
        configurations->undeclare(extensionId);
    return wasActive;
}

bool ExtensionService::isActivated(const QString &extensionId) const
{
    // 以激活序表为准，而不是 instance 非空：无工厂纯声明扩展（IKZ621）激活后
    // 没有 contribution 实例，但状态必须是 active。
    return m_activatedOrder.contains(extensionId);
}

QStringList ExtensionService::getActivatedExtensions() const { return m_activatedOrder; }

QList<ExtensionDescription> ExtensionService::getExtensions() const
{
    QList<ExtensionDescription> out;
    for (const QString &id : m_order)
    {
        auto it = m_entries.find(id);
        if (it != m_entries.end())
            out.append(it->second.description);
    }
    return out;
}

} // namespace nextpilot::plotscope::workbench
