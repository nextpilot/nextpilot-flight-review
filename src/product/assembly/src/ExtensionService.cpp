#include "ExtensionService.h"

#include <algorithm>
#include "IWorkbenchContribution.h"

#include "IEditorService.h"
#include "IStatusbarService.h"
#include "IViewsService.h"

#include "commands/CommandsRegistry.h"
#include "commands/CommandService.h"
#include "Intent.h"

#include <QPointer>

using namespace nextpilot::plotscope::intent;
using namespace nextpilot::plotscope::foundation;
using namespace nextpilot::plotscope::commands;
using namespace nextpilot::plotscope::workbench;

namespace nextpilot::plotscope::assembly {
namespace wb = nextpilot::plotscope::workbench;
namespace registry = nextpilot::plotscope::workbench;

namespace {
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::workbench::ViewRegistry>
    kViewRegistryId{"views.registry"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::workbench::IViewsService>
    kViewsReadbackId{"views.readback"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::workbench::IEditorService>
    kEditorReadbackId{"editor.readback"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::workbench::IStatusbarService>
    kStatusbarId{"vscode.statusbar"};
} // namespace

// 单一执行 handler：认领所有当前仍挂载的贡献命令，记录触发次数并返回成功。
// VSCode 口径：命令就是 handler；这里只保留一个可复用的执行体，按 id 注册进命令表。
// unmount 后命令从扩展表消失，执行体自然不再被调用，无悬空。
class ExtensionService::ContributedCommandHandler final : public QObject
{
public:
    explicit ContributedCommandHandler(const workbench::ExtensionRegistry &extensions, QObject *parent = nullptr)
        : QObject(parent), m_extensions(extensions)
    {
    }

    bool handles(const QString &commandId) const
    {
        if (commandId.isEmpty())
            return false;
        // workbench.* 保留前缀归工作台内置 handler（内置命令
        // workbench.action.openSettings 等有自己的执行体），扩展 handler 不抢。
        if (commandId.startsWith(QLatin1String("workbench.")))
            return false;
        return m_extensions.findCommand(commandId) != nullptr;
    }

    Result<QVariant> invoke(const QString &commandId, const QVariantMap &)
    {
        if (!handles(commandId))
            return fail(QStringLiteral("E_NO_COMMAND"), QStringLiteral("命令未挂载: %1").arg(commandId));
        m_triggered[commandId] += 1;
        return Result<QVariant>(QVariant(commandId)); // 回显命令 id，e2e 可断言
    }

    int triggeredCount(const QString &id) const { return m_triggered.value(id, 0); }

private:
    const workbench::ExtensionRegistry &m_extensions;
    QHash<QString, int> m_triggered;
};

ExtensionService::ExtensionService(ctx::AppContext &appCtx, commands::CommandService &commands,
                                   nextpilot::plotscope::instantiation::InstantiationService &services,
                                   ContributionsInstaller *installer)
    : m_appCtx(appCtx), m_commands(commands), m_services(services), m_installer(installer),
      m_registry(
          *static_cast<workbench::ExtensionRegistry *>(appCtx.registryTree().find(workbench::RegistryKind::Extension)))
{
}

void ExtensionService::attachViewRegistry()
{
    // App 构造先注册 views.registry 再 bind（时序由组合根保证）；取不到保持 nullptr。
    m_views = m_services.accessor().get(kViewRegistryId);
}

void ExtensionService::bindCommands(CommandsRegistry *commands)
{
    if (!commands)
        return;

    attachViewRegistry();
    // 扩展包的 viewsContainers/views：mount 时登记在唯一扩展注册表，
    // 这里按 owner 灌进 ViewRegistry——扩展 contributes 与扩展包 manifest 汇同一张表。
    if (m_views)
    {
        for (const auto &owned : m_registry.contributedViewContainers())
        {
            workbench::ContributesDoc doc;
            doc.owner = owned.owner;
            doc.viewContainers.append(owned.item);
            m_views->declare(doc);
        }
        for (const auto &owned : m_registry.contributedViews())
        {
            workbench::ContributesDoc doc;
            doc.owner = owned.owner;
            doc.views.append(owned.item);
            m_views->declare(doc);
        }
        for (const auto &owned : m_registry.contributedCustomEditors())
        {
            workbench::ContributesDoc doc;
            doc.owner = owned.owner;
            doc.customEditors.append(owned.item);
            m_views->declare(doc);
        }
    }

    if (!m_handler)
    {
        // QObject 父给本服务；handler 只借用扩展表引用，两者都在组合根生命周期内存活。
        m_handler = new ContributedCommandHandler(m_registry, this);
    }

    for (const auto &c : m_registry.contributedCommands())
    {
        if (m_bound.contains(c.command))
            continue; // 幂等
        workbench::CommandMetadata d;
        d.id = c.command;
        d.title = c.title.isEmpty() ? c.command : c.title;
        d.category = c.category;
        d.icon = c.icon;
        d.provider = m_registry.ownerOfCommand(c.command);
        if (m_installer && m_installer->menuRegistry().addCommand(d))
        {
            // VSCode 命令＝handler：descriptor 只是菜单/面板的显示元数据，执行面单独注册。
            const QString id = c.command;
            m_commands.registerCommand(id, [this, id](const QVariantMap &args) { return m_handler->invoke(id, args); });
            m_bound.insert(id, d.provider);
        }
    }
}

void ExtensionService::unbind(const QString &owner, CommandsRegistry *commands)
{
    if (!commands)
        return;
    if (m_installer)
        (void)m_installer->menuRegistry().removeCommands(owner);
    // 用 bind 时记录的 owner 归属撤，不依赖扩展表当前状态（可能已 unmount）。
    if (m_views)
        m_views->undeclare(owner);
    for (auto it = m_bound.begin(); it != m_bound.end();)
    {
        if (it.value() == owner)
        {
            commands->unregisterCommand(it.key());
            it = m_bound.erase(it);
        }
        else
            ++it;
    }
}

int ExtensionService::triggeredCount(const QString &commandId) const
{
    return m_handler ? m_handler->triggeredCount(commandId) : 0;
}

// ---- ContributionsInstaller：灌回唯一实现。
// 声明式灌回：与原声明灌回入口的落点完全一致，只是写入方
// 从工作台换成装配层（写 ViewRegistry/MenuRegistry/StatusHub，工作台只渲染）。owner 用扩展 identifier。
void ContributionsInstaller::install(const workbench::ContributesDoc &c)
{
    // contributes.viewsContainers / views / customEditors 与 activity 入口：声明灌 ViewRegistry，
    // 工作台经 IViewsService 读回。F2：Activity Bar 入口按 viewsContainers[area=activitybar] 承接；
    // 入口最小面（ActivitySpec）不再携带 Ribbon/中央区/面板栈字段，这些绑定归容器声明。
    workbench::ContributesDoc doc;
    doc.owner = c.owner.isEmpty() ? QStringLiteral("extension") : c.owner;
    doc.viewContainers = c.viewContainers;
    doc.views = c.views;
    doc.customEditors = c.customEditors;
    for (const ActivitySpec &a : c.activities)
    {
        // 模块若已显式声明 activitybar 容器（带绑定字段），以容器声明为准，不再合成空壳。
        const auto exists =
            std::any_of(doc.viewContainers.cbegin(), doc.viewContainers.cend(),
                        [&a](const workbench::ContributedViewContainer &container) { return container.id == a.id; });
        if (exists)
            continue;
        workbench::ContributedViewContainer container;
        container.id = a.id;
        container.title = a.label;
        container.area = QStringLiteral("activitybar");
        container.icon = a.icon;
        container.order = a.order;
        doc.viewContainers.append(container);
    }
    if (!doc.viewContainers.isEmpty() || !doc.views.isEmpty() || !doc.customEditors.isEmpty())
        m_views.declare(doc);

    const QString owner = c.owner.isEmpty() ? QStringLiteral("extension") : c.owner;

    for (const RibbonPageDecl &page : c.ribbonPages)
        m_menus.registerMenu(page.id, page.label, page.order, owner);
    for (const RibbonGroupDecl &group : c.ribbonGroups)
        m_menus.registerMenuGroup(group.pageId, group.id, group.label, group.order, owner);

    // VSCode 形态：菜单项登记进 MenuRegistry（MenuId = menubar/<pageId>，IMenuItem.group = 组 id）。
    QHash<QString, QString> groupPage; // group id -> page id
    for (const RibbonGroupDecl &g : c.ribbonGroups)

        groupPage.insert(g.id, g.pageId); // 组可能由别的 owner 声明（如工作台骨架的 home/file/view 页组、模块页组），
    // 动作归属按注册表全量解析，不只认本 doc。
    auto &extRegistry =
        *static_cast<workbench::ExtensionRegistry *>(m_appCtx.registryTree().find(workbench::RegistryKind::Extension));
    for (const RibbonPageDecl &p : extRegistry.ribbonPages())
        for (const RibbonGroupDecl &g : extRegistry.ribbonGroupsOf(p.id))
            groupPage.insert(g.id, g.pageId);
    if (!groupPage.isEmpty())
    {
        for (const UiAction &action : c.actions)
        {
            const QString pageId = groupPage.value(action.slotId);
            if (pageId.isEmpty())
                continue;
            m_menus.appendMenuItem(workbench::MenuId::menubar(pageId),
                                   workbench::IMenuItem{action, action.slotId, QString(), owner});
        }
    }
    // 视图标题栏动作（VSCode view/title）：写既有 MenuRegistry 菜单面，group 保持 VSCode
    // 分组语义（不当 viewId 用）；viewId 过滤由工作台求值 when 作用域（ctx 注入 view=当前 viewId）。
    for (const ContributedMenuItem &mi : c.menuItems)
    {
        if (mi.place != MenuId::viewTitle())
            continue;
        UiAction action;
        action.id = mi.command;
        action.label = mi.label;
        action.icon = mi.icon;
        action.when = mi.when;
        action.order = mi.order;
        m_menus.appendMenuItem(MenuId::viewTitle(), IMenuItem{action, mi.group, QString(), owner});
    }
    for (const StatusSpec &s : c.statuses)
        m_appCtx.status().registerSpec(s);
}

// ---- ExtensionService 激活/反激活链路 ----

QHash<QString, QString> ExtensionService::activateByEvent(const QString &activationEvent,
                                                          const QStringList &disabledIds)
{
    Q_UNUSED(activationEvent);
    QHash<QString, QString> errors;

    const auto entries = workbench::ExtensionRegistry::builtinExtensions();
    QHash<QString, QPair<workbench::ExtensionDescription, workbench::ExtensionRegistry::ExtensionFactory>> byId;
    for (const auto &entry : entries)
        if (!disabledIds.contains(entry.first.identifier))
            byId.insert(entry.first.identifier, entry);

    // Kahn 拓扑排序：节点是扩展 identifier，边由 dependencies 产生。
    QHash<QString, int> indeg;
    QHash<QString, QStringList> consumers; // provider -> consumers
    for (auto it = byId.constBegin(); it != byId.constEnd(); ++it)
    {
        indeg[it.key()] = 0;
        for (const QString &dep : it.value().first.dependencies)
        {
            if (!byId.contains(dep))
            {
                errors.insert(it.key(), QStringLiteral("缺少依赖: %1").arg(dep));
                continue;
            }
            consumers[dep].append(it.key());
            indeg[it.key()] = indeg.value(it.key()) + 1;
        }
    }

    QList<QString> queue;
    for (auto it = indeg.constBegin(); it != indeg.constEnd(); ++it)
        if (it.value() == 0)
            queue.append(it.key());

    QList<QString> order;
    while (!queue.isEmpty())
    {
        const QString cur = queue.takeFirst();
        order.append(cur);
        for (const QString &next : consumers.value(cur))
        {
            indeg[next] = indeg.value(next) - 1;
            if (indeg[next] == 0)
                queue.append(next);
        }
    }

    // 剩余的即有环或依赖被错误扩展阻塞。
    for (auto it = indeg.constBegin(); it != indeg.constEnd(); ++it)
        if (it.value() > 0 && !errors.contains(it.key()))
            errors.insert(it.key(), QStringLiteral("依赖成环或依赖缺失"));

    for (const QString &id : order)
    {
        // 幂等：已激活扩展不重建。否则 deactivate 单个后再 activate 会把其余扩展
        // 全部实例化一遍，重复注册动作/贡献（IKYDH2 生命周期对称性测试暴露）。
        if (m_active.contains(id))
            continue;

        const auto entry = byId.value(id);
        nextpilot::plotscope::workbench::IWorkbenchContribution *instance = entry.second();
        if (!instance)
        {
            errors.insert(id, QStringLiteral("工厂返回空"));
            continue;
        }
        // 所有权归本服务：deactivate 时 delete 整棵子树回收。
        instance->setParent(this);
        // 扩展只收服务容器，命令注册走 ICommands（commandId 即命令身份，无归属洗牌）。
        instance->initialize(m_services);

        ActiveExtension ax;
        ax.description = entry.first;
        ax.instance = instance;
        m_active.insert(id, std::move(ax));

        // 收集声明式 contributes（initialize 后数据已就绪）。owner 用扩展 identifier。
        workbench::ContributesDoc doc = instance->contributes();
        doc.owner = id;
        m_registry.mountContribution(doc);
        // 装配层 installer 灌回（status/views/menus）；headless 不建 UI。
        if (m_installer)
            m_installer->install(doc);
        // 声明就绪后的一次入口：模块按需打开默认面板（headless 三服务皆空则跳过）。
        nextpilot::plotscope::workbench::IViewsService *views = m_services.accessor().get(kViewsReadbackId);
        nextpilot::plotscope::workbench::IEditorService *editor = m_services.accessor().get(kEditorReadbackId);
        nextpilot::plotscope::workbench::IStatusbarService *statusbar = m_services.accessor().get(kStatusbarId);
        if (views || editor || statusbar)
            instance->onAttach(views, editor, statusbar);
    }

    return errors;
}

bool ExtensionService::deactivateExtension(const QString &extensionId)
{
    auto it = m_active.find(extensionId);
    if (it == m_active.end() || !it->instance)
        return false;

    it->instance->onDetach();
    delete it->instance; // QObject 子树自动销毁其创建的 UI 与信号连接
    m_registry.unmountContribution(extensionId);
    m_active.erase(it);
    return true;
}

bool ExtensionService::isActivated(const QString &extensionId) const { return m_active.contains(extensionId); }

QStringList ExtensionService::getActivatedExtensions() const { return m_active.keys(); }

QList<workbench::ExtensionDescription> ExtensionService::getExtensions() const
{
    QList<workbench::ExtensionDescription> out;
    for (const auto &entry : workbench::ExtensionRegistry::builtinExtensions())
        out.append(entry.first);
    return out;
}

} // namespace nextpilot::plotscope::assembly
