#include "ExtensionRegistry.h"

#include <QHash>
#include <QSet>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

namespace {

// 内置包工厂静态表：函数内 static，避免静态初始化顺序问题；保序（登记顺序即装载顺序）。
struct BuiltinPackStore
{
    QList<QPair<QString, ExtensionRegistry::PackFactory>> ordered;
    QHash<QString, int> indexById;
};

BuiltinPackStore &builtinPacks()
{
    // [静态纪律·合法] 进程一份、无生命周期、自注册表（PS_REGISTER_PACK TU 工厂）。
    static BuiltinPackStore s;
    return s;
}

// 内置扩展静态表：描述 + 工厂，保序（登记顺序即激活顺序）。
struct BuiltinExtensionStore
{
    QList<QPair<ExtensionDescription, ExtensionRegistry::ExtensionFactory>> ordered;
    QHash<QString, int> indexById;
};

BuiltinExtensionStore &builtinExtensionsStore()
{
    static BuiltinExtensionStore s;
    return s;
}

bool producesFrames(const IMessageParser *p) { return p && p->outputs().contains(ParseOutput::FrameBatch); }

} // namespace

ExtensionRegistry::ExtensionRegistry(RegistryTree &tree)
    : RegistryNode(tree, RegistryKind::Extension, QStringLiteral("扩展包"))
{
}

// RegistryNode 可观测：扩展 id = 内置包 id ∪ contributes owner（去重）。
// 内置包与外部 manifest 是同一个 ExtensionRegistry 的两种来源，diagnostics 必须
// 同时看见——只装外置 manifest 时 extension 行 count 也应 >0（审核 52440654 §3）。
QStringList ExtensionRegistry::keysAsStrings() const
{
    QSet<QString> seen;
    for (const QString &id : packs.keys())
        seen.insert(id);
    for (const QString &owner : m_contribByOwner.keys())
        seen.insert(owner);
    for (const QString &id : builtinExtensionIds())
        seen.insert(id);
    return seen.values();
}

int ExtensionRegistry::count() const { return keysAsStrings().size(); }

bool ExtensionRegistry::registerBuiltinPack(const QString &id, PackFactory factory)
{
    if (id.isEmpty() || !factory)
        return false;
    BuiltinPackStore &r = builtinPacks();
    if (r.indexById.contains(id))
        return false; // 重复 id：先到者为准
    r.indexById.insert(id, r.ordered.size());
    r.ordered.append({id, std::move(factory)});
    return true;
}

bool ExtensionRegistry::registerBuiltinExtension(const ExtensionDescription &description, ExtensionFactory factory)
{
    if (description.identifier.isEmpty() || !factory)
        return false;
    BuiltinExtensionStore &r = builtinExtensionsStore();
    if (r.indexById.contains(description.identifier))
        return false; // 重复 id：先到者为准
    r.indexById.insert(description.identifier, r.ordered.size());
    r.ordered.append({description, std::move(factory)});
    return true;
}

// 自注册入口的自由函数形态（扩展/包 TU 经 ExtensionRegistration.h 调用，
// 不必 include 本实现头）。
bool registerBuiltinExtension(const ExtensionDescription &description,
                              std::function<nextpilot::plotscope::workbench::IWorkbenchContribution *()> factory)
{
    return ExtensionRegistry::registerBuiltinExtension(description, std::move(factory));
}

bool registerBuiltinPack(const QString &id, std::function<std::unique_ptr<Pack>()> factory)
{
    return ExtensionRegistry::registerBuiltinPack(id, std::move(factory));
}

QList<QPair<ExtensionDescription, ExtensionRegistry::ExtensionFactory>> ExtensionRegistry::builtinExtensions()
{
    return builtinExtensionsStore().ordered;
}

QStringList ExtensionRegistry::builtinExtensionIds()
{
    QStringList out;
    for (const auto &entry : builtinExtensionsStore().ordered)
        out.append(entry.first.identifier);
    return out;
}

void ExtensionRegistry::resetBuiltinExtensions()
{
    BuiltinExtensionStore &r = builtinExtensionsStore();
    r.ordered.clear();
    r.indexById.clear();
}

QStringList ExtensionRegistry::installBuiltinPacks()
{
    QStringList installed;
    for (const auto &entry : builtinPacks().ordered)
    {
        auto pack = entry.second();
        if (!pack)
            continue;
        const QString pid = pack->id;
        if (mount(std::move(*pack)))
            installed.append(pid);
    }
    return installed;
}

void ExtensionRegistry::resetBuiltinPacks()
{
    BuiltinPackStore &r = builtinPacks();
    r.ordered.clear();
    r.indexById.clear();
}

bool ExtensionRegistry::mount(Pack pack)
{
    if (pack.id.isEmpty())
        return false;

    // 校验：包 id 与全部条目 id 全局唯一（先到者为准）。
    if (packs.contains(pack.id))
        return false;
    QSet<QString> seen;
    seen.insert(pack.id);
    const auto checkId = [&seen](const QString &id) {
        if (id.isEmpty() || seen.contains(id))
            return false;
        seen.insert(id);
        return true;
    };
    for (const UiAction &a : pack.uiActions)
        if (!checkId(a.id) || uiActions.contains(a.id))
            return false;
    for (const ScriptSpec &s : pack.scripts)
        if (!checkId(s.id) || scripts.contains(s.id))
            return false;
    for (const DataAsset &d : pack.dataAssets)
        if (!checkId(d.id) || dataAssets.contains(d.id))
            return false;
    for (const DocEntry &d : pack.docs)
        if (!checkId(d.id) || docs.contains(d.id))
            return false;
    for (const ExampleEntry &e : pack.examples)
        if (!checkId(e.id) || examples.contains(e.id))
            return false;
    for (const ReportTemplate &r : pack.reports)
        if (!checkId(r.id) || reports.contains(r.id))
            return false;
    for (const ViewTitleActionSpec &t : pack.viewTitleActions)
        if (!checkId(t.commandId + QLatin1Char('@') + t.viewId) ||
            viewTitleActions.contains(t.commandId + QLatin1Char('@') + t.viewId))
            return false;
    for (const ItemContextSpec &c : pack.itemContexts)
        if (!checkId(c.commandId + QLatin1Char('@') + c.viewId) ||
            itemContexts.contains(c.commandId + QLatin1Char('@') + c.viewId))
            return false;
    for (const ThemeTokenSpec &t : pack.themeTokens)
        if (!checkId(t.id) || themeTokens.contains(t.id))
            return false;
    for (const auto &p : pack.parsers)
        if (!p || !checkId(p->id()) || parser(p->id()) != nullptr)
            return false;

    // 挂载：写归属字段，各列表分插进对应类型的表。
    const QString provider = pack.id;
    const Domain domain = pack.domain;
    const auto stamp = [provider, domain](auto &entry) {
        entry.provider = provider;
        entry.domain = domain;
    };
    for (UiAction &a : pack.uiActions)
    {
        stamp(a);
        uiActions.insert(a.id, a);
    }
    for (ScriptSpec &s : pack.scripts)
    {
        stamp(s);
        scripts.insert(s.id, s);
    }
    for (DataAsset &d : pack.dataAssets)
    {
        stamp(d);
        dataAssets.insert(d.id, d);
    }
    for (DocEntry &d : pack.docs)
    {
        stamp(d);
        docs.insert(d.id, d);
    }
    for (ExampleEntry &e : pack.examples)
    {
        stamp(e);
        examples.insert(e.id, e);
    }
    for (ReportTemplate &r : pack.reports)
    {
        stamp(r);
        reports.insert(r.id, r);
    }
    // 四个新贡献点：键用 `命令@视图`（同一命令可挂在多个视图的标题栏/右键上）。
    for (ViewTitleActionSpec &t : pack.viewTitleActions)
    {
        stamp(t);
        viewTitleActions.insert(t.commandId + QLatin1Char('@') + t.viewId, t);
    }
    for (ItemContextSpec &c : pack.itemContexts)
    {
        // 注意：本结构有**两个 domain**——`domain` 是键空间归属（字符串，D19），
        // `packDomain` 是包的领域枚举。stamp() 只写后者，前者是作者意图，不改写。
        c.provider = provider;
        c.packDomain = domain;
        itemContexts.insert(c.commandId + QLatin1Char('@') + c.viewId, c);
    }
    for (ThemeTokenSpec &t : pack.themeTokens)
    {
        stamp(t);
        themeTokens.insert(t.id, t);
    }
    for (auto &p : pack.parsers)
    {
        p->setProvider(provider);
        m_parsers.push_back(std::move(p));
    }
    packs.insert(pack.id, PackInfo{pack.id, pack.name, pack.domain});
    // 上树节点的统一信号：包粒度（画布联动/诊断广播消费）。
    Q_EMIT objectAdded(QVariant(pack.id));
    return true;
}

bool ExtensionRegistry::unmount(const QString &packId)
{
    if (!packs.contains(packId))
        return false;
    // 按包原子撤销：从各表移除 provider == packId 的全部条目，扩展之间互不牵连。
    const auto dropByProvider = [packId](auto &table) {
        for (const QString &id : table.keys())
        {
            const auto *e = table.find(id);
            if (e && e->provider == packId)
                table.remove(id);
        }
    };
    dropByProvider(uiActions);
    dropByProvider(scripts);
    dropByProvider(dataAssets);
    dropByProvider(docs);
    dropByProvider(examples);
    dropByProvider(reports);
    dropByProvider(viewTitleActions);
    dropByProvider(itemContexts);
    dropByProvider(themeTokens);
    m_parsers.erase(std::remove_if(m_parsers.begin(), m_parsers.end(),
                                   [&packId](const auto &p) { return p && p->provider() == packId; }),
                    m_parsers.end());
    packs.remove(packId);
    Q_EMIT objectRemoved(QVariant(packId));
    return true;
}

// === 工作台的查询面（按视图裁剪 + 排序，工作台不直接翻表）===

QList<ViewTitleActionSpec> ExtensionRegistry::titleActionsFor(const QString &viewId) const
{
    QList<ViewTitleActionSpec> out;
    for (const ViewTitleActionSpec &t : viewTitleActions.values())
        if (t.viewId == viewId)
            out.append(t);
    std::stable_sort(out.begin(), out.end(), [](const ViewTitleActionSpec &a, const ViewTitleActionSpec &b) {
        return a.order != b.order ? a.order < b.order : a.commandId < b.commandId;
    });
    return out;
}

QList<ItemContextSpec> ExtensionRegistry::itemContextsFor(const QString &viewId) const
{
    QList<ItemContextSpec> out;
    for (const ItemContextSpec &c : itemContexts.values())
        if (c.viewId == viewId)
            out.append(c);
    std::stable_sort(out.begin(), out.end(), [](const ItemContextSpec &a, const ItemContextSpec &b) {
        return a.order != b.order ? a.order < b.order : a.commandId < b.commandId;
    });
    return out;
}

QList<ThemeTokenSpec> ExtensionRegistry::themeTokensAll() const
{
    QList<ThemeTokenSpec> out = themeTokens.values();
    std::stable_sort(out.begin(), out.end(),
                     [](const ThemeTokenSpec &a, const ThemeTokenSpec &b) { return a.id < b.id; });
    return out;
}

QString ExtensionRegistry::themeFallback(const QString &tokenId) const
{
    const ThemeTokenSpec *t = themeTokens.find(tokenId);
    return t ? t->fallback : QString();
}

// === 解析器视图（行为式条目）===

QList<IMessageParser *> ExtensionRegistry::parsers() const
{
    QList<IMessageParser *> out;
    out.reserve(static_cast<int>(m_parsers.size()));
    for (const auto &p : m_parsers)
        out.append(p.get());
    return out;
}

QList<IMessageParser *> ExtensionRegistry::parsersByDomain(Domain domain) const
{
    QList<IMessageParser *> out;
    for (IMessageParser *p : parsers())
        if (p->domain() == domain)
            out.append(p);
    return out;
}

IMessageParser *ExtensionRegistry::parser(const QString &id) const
{
    for (const auto &p : m_parsers)
        if (p && p->id() == id)
            return p.get();
    return nullptr;
}

IMessageParser *ExtensionRegistry::parserForProtocol(const QString &protocolId) const
{
    const QString key = protocolId.trimmed().toLower();
    for (IMessageParser *p : parsers())
        if (p->id().toLower() == key || p->protocolName().toLower() == key)
            return p;
    return nullptr;
}

QList<IMessageParser *> ExtensionRegistry::parsersByTransport(const QString &transport) const
{
    QList<IMessageParser *> out;
    for (IMessageParser *p : parsers())
        if (p->supportedTransports().contains(transport, Qt::CaseInsensitive))
            out.append(p);
    return out;
}

// === 旧 API 兼容别名：筛 outputs() 含 FrameBatch 的解析器 ===

bool ExtensionRegistry::registerDriver(std::unique_ptr<IMessageParser> driver)
{
    if (!driver)
        return false;
    Pack pack;
    pack.id = QStringLiteral("auto.") + driver->id();
    pack.name = driver->displayName();
    pack.domain = driver->domain();
    pack.parsers.push_back(std::move(driver));
    return mount(std::move(pack));
}

bool ExtensionRegistry::unregisterDriver(const QString &id)
{
    IMessageParser *p = parser(id);
    return p ? unmount(p->provider()) : false;
}

IMessageParser *ExtensionRegistry::driverForFormat(const QString &format) const
{
    if (format.isEmpty())
        return nullptr;
    for (IMessageParser *p : parsers())
        if (producesFrames(p) && p->acceptsFormat(format))
            return p;
    return nullptr;
}

IMessageParser *ExtensionRegistry::driverForPath(const QString &path) const
{
    for (IMessageParser *p : parsers())
        if (producesFrames(p) && p->acceptsSuffix(path))
            return p;
    return nullptr;
}

QList<IMessageParser *> ExtensionRegistry::drivers() const
{
    QList<IMessageParser *> out;
    for (IMessageParser *p : parsers())
        if (producesFrames(p))
            out.append(p);
    return out;
}

QList<IMessageParser *> ExtensionRegistry::driversByDomain(Domain domain) const
{
    QList<IMessageParser *> out;
    for (IMessageParser *p : parsers())
        if (producesFrames(p) && p->domain() == domain)
            out.append(p);
    return out;
}

QList<Domain> ExtensionRegistry::domains() const
{
    QList<Domain> out;
    for (IMessageParser *p : drivers())
        if (!out.contains(p->domain()))
            out.append(p->domain());
    return out;
}

QStringList ExtensionRegistry::ids() const
{
    QStringList out;
    for (IMessageParser *p : drivers())
        out.append(p->id());
    return out;
}

bool ExtensionRegistry::contains(const QString &id) const { return parser(id) != nullptr; }

// count() 改为 RegistryNode::count override（头文件内联，packs 表口径）。

// === vscode contributes 贡献面（A8b-M1 / IKXXJ2）===
// 与 mount(Pack) 并存于同一 Extension 节点：贡献是扩展的属性，不是第二个宿主。

bool ExtensionRegistry::mountContribution(const ContributesDoc &doc)
{
    if (doc.owner.isEmpty())
    {
        recordContributionIssue(QStringLiteral("<empty>"), QStringLiteral("owner"), QStringLiteral("owner 为空，拒载"));
        return false;
    }
    if (m_contribByOwner.contains(doc.owner))
    {
        recordContributionIssue(doc.owner, QStringLiteral("owner"),
                                QStringLiteral("owner 已挂载，重复 mount 拒（请先 unmount）"));
        return false;
    }

    m_contribByOwner.insert(doc.owner, QStringList());
    m_contribOwnerOrder.append(doc.owner);

    QStringList ownedIds;
    for (const auto &c : doc.commands)
    {
        if (m_contribCommands.contains(c.command))
        {
            recordContributionIssue(doc.owner, QStringLiteral("commands.") + c.command,
                                    QStringLiteral("命令 id 已被其他 owner 占用，跳过（先到者保留）"));
            continue;
        }
        m_contribCommands.insert(c.command, c);
        m_contribCommandOwner.insert(c.command, doc.owner);
        ownedIds.append(c.command);
    }
    m_contribByOwner.insert(doc.owner, ownedIds);

    for (const auto &item : doc.commandPalette)
        m_contribPalette.append(PaletteEntry{item, doc.owner});

    // M2：其余键同样按 owner 归属存表，unmount 时整批撤。
    for (const auto &item : doc.viewContainers)
        m_contribViewContainers.append(OwnedViewContainer{item, doc.owner});
    for (const auto &item : doc.views)
        m_contribViews.append(OwnedView{item, doc.owner});
    for (const auto &item : doc.menuItems)
        m_contribMenuItems.append(OwnedMenuItem{item, doc.owner});
    for (auto item : doc.ribbonPages)
    {
        item.provider = doc.owner;
        m_ribbonPages.append(item);
    }
    for (auto item : doc.ribbonGroups)
    {
        item.provider = doc.owner;
        m_ribbonGroups.append(item);
    }
    // 主题令牌（contributes 代码侧声明）：provider 归属 owner，卸载时随该 owner 整批撤。
    // 与工具箱 pack 的 themeTokens 共用一张表，按 id 先到者为准。
    for (auto item : doc.themeTokens)
    {
        if (item.provider.isEmpty())
            item.provider = doc.owner;
        if (!themeTokens.contains(item.id))
            themeTokens.insert(item.id, item);
    }
    for (const auto &item : doc.colors)
        m_contribColors.append(OwnedColor{item, doc.owner});
    for (const auto &spec : doc.statuses)
    {
        ContributedStatus item;
        item.id = spec.id;
        item.side = spec.side == StatusSide::Right ? QStringLiteral("right") : QStringLiteral("left");
        item.priority = spec.priority;
        item.when = spec.when;
        item.icon = spec.icon;
        item.tooltip = spec.tooltip;
        item.commandId = spec.commandId;
        item.text = spec.text;
        m_contribStatuses.append(OwnedStatus{item, doc.owner});
    }
    // M3-a：customEditors 按 owner 归属存表；viewType 跨 owner 全局唯一，重复跳过 + 诊断（含双方 owner）。
    for (const auto &item : doc.customEditors)
    {
        if (m_contribEditorViewTypes.contains(item.viewType))
        {
            recordContributionIssue(doc.owner, QStringLiteral("customEditors.") + item.viewType,
                                    QStringLiteral("owner %2 的 viewType 已被 owner %1 声明，跳过（先到者保留）")
                                        .arg(m_contribEditorViewTypes.value(item.viewType), doc.owner));
            continue;
        }
        m_contribEditorViewTypes.insert(item.viewType, doc.owner);
        m_contribCustomEditors.append(OwnedCustomEditor{item, doc.owner});
    }
    // M3-b：configuration 按 owner 归属存表；属性点号键跨 owner 全局唯一，
    // 重复跳过 + 诊断（含双方 owner），同一节点内合法属性保留。
    for (const auto &spec : doc.configurations)
    {
        ConfigurationSpec kept = spec;
        for (int i = kept.properties.size() - 1; i >= 0; --i)
        {
            const QString &key = kept.properties.at(i).key;
            if (m_contribConfigKeys.contains(key))
            {
                recordContributionIssue(doc.owner, QStringLiteral("configuration.") + key,
                                        QStringLiteral("owner %2 的配置键已被 owner %1 声明，跳过（先到者保留）")
                                            .arg(m_contribConfigKeys.value(key), doc.owner));
                kept.properties.removeAt(i);
            }
        }
        if (kept.properties.isEmpty())
            continue;
        // 分组 id 跨 owner 唯一：focusSection 按 id 精确匹配，重名会命中首个、行为不确定。
        // 冲突时保留属性可见，但清空后到者的 id（不参与聚焦），并出诊断（先到者保留）。
        if (!kept.id.isEmpty())
        {
            if (m_contribConfigIds.contains(kept.id))
            {
                recordContributionIssue(doc.owner, QStringLiteral("configuration.") + kept.id,
                                        QStringLiteral("owner %2 的配置分组 id 已被 owner %1 声明，"
                                                       "跳过聚焦（先到者保留）")
                                            .arg(m_contribConfigIds.value(kept.id), doc.owner));
                kept.id.clear();
            }
            else
                m_contribConfigIds.insert(kept.id, doc.owner);
        }
        for (const auto &prop : kept.properties)
            m_contribConfigKeys.insert(prop.key, doc.owner);
        m_contribConfigurations.append(OwnedConfiguration{kept, doc.owner});
    }

    Q_EMIT objectAdded(doc.owner);
    return true;
}

QList<ExtensionRegistry::OwnedMenuItem> ExtensionRegistry::menuItemsIn(const QString &place) const
{
    QList<OwnedMenuItem> out;
    for (const auto &it : m_contribMenuItems)
        if (it.item.place == place)
            out.append(it);
    return out;
}

QList<RibbonGroupDecl> ExtensionRegistry::ribbonGroupsOf(const QString &pageId) const
{
    QList<RibbonGroupDecl> out;
    for (const auto &g : m_ribbonGroups)
        if (g.pageId == pageId)
            out.append(g);
    return out;
}

bool ExtensionRegistry::unmountContribution(const QString &owner)
{
    if (!m_contribByOwner.contains(owner))
        return false;

    for (int i = m_contribPalette.size() - 1; i >= 0; --i)
        if (m_contribPalette.at(i).owner == owner)
            m_contribPalette.removeAt(i);
    // M2 其余键整批撤（倒序删，避开索引失效）。
    auto removeOwned = [&owner](auto &list) {
        for (int i = list.size() - 1; i >= 0; --i)
            if (list.at(i).owner == owner)
                list.removeAt(i);
    };
    removeOwned(m_contribViewContainers);
    removeOwned(m_contribViews);
    removeOwned(m_contribMenuItems);
    for (int i = m_ribbonPages.size() - 1; i >= 0; --i)
        if (m_ribbonPages.at(i).provider == owner)
            m_ribbonPages.removeAt(i);
    for (int i = m_ribbonGroups.size() - 1; i >= 0; --i)
        if (m_ribbonGroups.at(i).provider == owner)
            m_ribbonGroups.removeAt(i);
    removeOwned(m_contribColors);
    removeOwned(m_contribStatuses);
    removeOwned(m_contribCustomEditors);
    for (auto it = m_contribEditorViewTypes.begin(); it != m_contribEditorViewTypes.end();)
    {
        if (it.value() == owner)
            it = m_contribEditorViewTypes.erase(it);
        else
            ++it;
    }
    removeOwned(m_contribConfigurations);
    for (auto it = m_contribConfigKeys.begin(); it != m_contribConfigKeys.end();)
    {
        if (it.value() == owner)
            it = m_contribConfigKeys.erase(it);
        else
            ++it;
    }
    for (auto it = m_contribConfigIds.begin(); it != m_contribConfigIds.end();)
    {
        if (it.value() == owner)
            it = m_contribConfigIds.erase(it);
        else
            ++it;
    }

    const QStringList ids = m_contribByOwner.value(owner);
    for (const QString &id : ids)
    {
        m_contribCommands.remove(id);
        m_contribCommandOwner.remove(id);
    }
    m_contribByOwner.remove(owner);
    m_contribOwnerOrder.removeAll(owner);

    Q_EMIT objectRemoved(owner);
    return true;
}

const ContributedCommand *ExtensionRegistry::findCommand(const QString &commandId) const
{
    return m_contribCommands.find(commandId);
}

QStringList ExtensionRegistry::commandIdsOf(const QString &owner) const { return m_contribByOwner.value(owner); }

void ExtensionRegistry::recordContributionIssue(const QString &owner, const QString &keyPath, const QString &message)
{
    m_contribDiagnostics.append(ContributionDiagnostic{owner, keyPath, message});
}

} // namespace nextpilot::plotscope::workbench
