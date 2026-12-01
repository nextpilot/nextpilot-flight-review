#include "ExtensionService.h"

#include "WorkbenchServiceIds.h"
#include "commands/ICommandService.h"

#include <QDebug>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

namespace {

// VSCode `contributes.commands` 在扩展登记时进命令元数据表，不等到激活：
// 命令面板/菜单/快捷键编辑器读的是 manifest，handler 才由扩展在 activate 时注册。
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
    if (description.identifier.isEmpty() || !factory || m_entries.find(description.identifier) != m_entries.end())
        return false;
    Entry entry;
    entry.description = description;
    entry.factory = std::move(factory);
    m_entries.emplace(description.identifier, std::move(entry));
    m_order.append(description.identifier);
    registerContributedCommands(m_services, description);
    return true;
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
    if (it->second.instance)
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

    std::unique_ptr<IWorkbenchContribution> instance;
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
    if (it == m_entries.end() || !it->second.instance)
        return false;
    try
    {
        it->second.instance->dispose();
    }
    catch (...)
    {
        qWarning() << "[ExtensionService] deactivate dispose threw:" << extensionId;
    }
    it->second.instance.reset();
    m_activatedOrder.removeAll(extensionId);
    // 反激活语义是整批撤：manifest 写进命令表的元数据也要随之清掉，
    // 否则命令面板会留下没有 handler 的悬空条目。
    if (auto *commands = m_services.accessor().get(kCommandServiceId))
        (void)commands->removeCommandMetadata(extensionId);
    return true;
}

bool ExtensionService::isActivated(const QString &extensionId) const
{
    auto it = m_entries.find(extensionId);
    return it != m_entries.end() && it->second.instance != nullptr;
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
