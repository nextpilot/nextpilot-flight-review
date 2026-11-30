#pragma once

// 工具箱注册表：机制只有一种（Registry<T>），内容全是数据，挂进去就完事。
//
// 每种贡献一张 Registry<T> 表（uiActions / panels / scripts / dataAssets / docs /
// examples / packs），条目是纯数据 struct（见 Contribution.h）。挂载单位是 Pack——
// 一个纯数据清单（各类型列表 + 解析器），mount() 一次挂进去、unmount() 按
// provider 原子撤销，扩展之间互不牵连。
//
// 解析器是唯一的行为式条目（真有 parse 行为、所有权 unique_ptr），走单独通道，
// 视图与数据表并列。
//
// 两条发现路径都汇入这里：
//   - 内置包：各自 TU 静态自注册工厂（PS_REGISTER_PACK），宿主启动时 installBuiltinPacks()；
//   - 外部插件：插件扫描器加载后 mount() 进来。

#include "workbench/common/contributions/Contribution.h"
#include "PackContribution.h"
#include "ExtensionRegistration.h"
#include "workbench/common/contributions/ContributionParser.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"
#include "IMessageParser.h"
#include "Registry.h"
#include "RegistryNode.h"
#include "RegistryTree.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>
#include <vector>

namespace nextpilot::plotscope::host {
class IWorkbenchContribution;
}

namespace nextpilot::plotscope::workbench {
using nextpilot::plotscope::parser::Domain;

using nextpilot::plotscope::parser::IMessageParser;
using nextpilot::plotscope::parser::ParseOutput;

// 一个包的完整清单：纯数据（除解析器需所有权外，无任何逻辑）。
// 包作者填这份清单，mount() 把各列表分插进对应类型的表并自动写 provider/domain。
struct Pack
{
    QString id;   // 全局唯一，如 "pack.<owner>"
    QString name; // 显示名，如 "飞控工具箱"
    Domain domain = Domain::General;

    QList<UiAction> uiActions;
    QList<ScriptSpec> scripts;
    QList<DataAsset> dataAssets;
    QList<DocEntry> docs;
    QList<ExampleEntry> examples;
    QList<ReportTemplate> reports;
    // 四个"工作台呈现、模块声明"的贡献点（契约 §3.8）：
    QList<ViewTitleActionSpec> viewTitleActions;
    QList<ItemContextSpec> itemContexts;
    QList<ThemeTokenSpec> themeTokens;

    // 行为式条目：解析器（唯一有行为的贡献，所有权归包/注册表）。
    std::vector<std::unique_ptr<IMessageParser>> parsers;
};

// M2.8 R3：继承 RegistryNode 上树（kind=Extension，name=扩展包）——
// diag.registries 可枚举（count/keys 取 packs 表）。七张贡献表结构与
// mount/unmount 按包原子性不变；包挂载/卸载同步发射基类 objectAdded/objectRemoved。
class ExtensionRegistry : public RegistryNode
{
public:
    // 组合根/单测统一用：构造即上树（不存在不上树形态，M2.8 遗留2 收口拍板）。
    explicit ExtensionRegistry(RegistryTree &tree);

    // === 内置包静态自注册通道 ===
    using PackFactory = std::function<std::unique_ptr<Pack>()>;
    static bool registerBuiltinPack(const QString &id, PackFactory factory);
    QStringList installBuiltinPacks(); // 装进本实例，返回成功的包 id
    static void resetBuiltinPacks();   // 清空静态表（仅测试用）

    // === 内置扩展静态自注册通道（对位 VSCode builtinExtensionsScannerService.ts）===
    // 内置扩展的静态描述 + 工厂；激活归装配层 ExtensionService。机制复用同一套静态表。
    using ExtensionFactory = std::function<host::IWorkbenchContribution *()>;
    static bool registerBuiltinExtension(const ExtensionDescription &description, ExtensionFactory factory);
    static QList<QPair<ExtensionDescription, ExtensionFactory>> builtinExtensions();
    static QStringList builtinExtensionIds();
    static void resetBuiltinExtensions();

    // === 挂载/卸载：唯一的动作对，按包原子 ===
    // 校验：包 id 与全部条目 id 全局唯一；挂载时给每个条目自动写 provider/domain。
    bool mount(Pack pack);
    bool unmount(const QString &packId);

    // === RegistryNode 可观测：扩展 id 经节点间接可枚举 ===
    // 口径 = 内置包 id ∪ contributes owner（同一 owner 只算一次）。只装外置 manifest
    // 时 extension 行也必须 count>0——诊断不能说"没有扩展"而命令面板全是扩展命令。
    int count() const override;
    QStringList keysAsStrings() const override;

    // === vscode contributes 贡献面（A8b-M1 / IKXXJ2）===
    // 一个 owner 一份 contributes 文档就是本注册表的一个 Extension：内置包与外部
    // manifest 走同一张表，"贡献"是 Extension 的属性，不是第二个宿主。与 mount(Pack)
    // 并列但数据独立——contributes 只带声明数据，不创建 Pack（避免双份来源）。
    bool mountContribution(const ContributesDoc &doc);
    bool unmountContribution(const QString &owner);
    bool isContributionMounted(const QString &owner) const { return m_contribByOwner.contains(owner); }
    QStringList contributionOwners() const { return m_contribOwnerOrder; }

    const ContributedCommand *findCommand(const QString &commandId) const;
    QString ownerOfCommand(const QString &commandId) const { return m_contribCommandOwner.value(commandId); }
    QList<ContributedCommand> contributedCommands() const { return m_contribCommands.values(); }
    QStringList commandIdsOf(const QString &owner) const;

    struct PaletteEntry
    {
        CommandPaletteMenuItem item;
        QString owner;
    };
    QList<PaletteEntry> paletteEntries() const { return m_contribPalette; }

    // === M2：视图/菜单/颜色/状态声明（同一 contributes 文档的其余键）===
    // 每条带 owner 归属，unmount(owner) 整批撤。纯数据，装配层读它摆 UI。
    struct OwnedViewContainer
    {
        ContributedViewContainer item;
        QString owner;
    };
    struct OwnedView
    {
        ContributedView item;
        QString owner;
    };
    struct OwnedMenuItem
    {
        ContributedMenuItem item;
        QString owner;
    };
    struct OwnedColor
    {
        ContributedColor item;
        QString owner;
    };
    struct OwnedStatus
    {
        ContributedStatus item;
        QString owner;
    };
    struct OwnedCustomEditor
    {
        ContributedCustomEditor item;
        QString owner;
    };
    struct OwnedConfiguration
    {
        ConfigurationSpec item;
        QString owner;
    };

    QList<OwnedViewContainer> contributedViewContainers() const { return m_contribViewContainers; }
    QList<OwnedView> contributedViews() const { return m_contribViews; }
    QList<OwnedMenuItem> contributedMenuItems() const { return m_contribMenuItems; }
    QList<OwnedColor> contributedColors() const { return m_contribColors; }
    QList<OwnedStatus> contributedStatuses() const { return m_contribStatuses; }
    QList<OwnedCustomEditor> contributedCustomEditors() const { return m_contribCustomEditors; }
    QList<OwnedConfiguration> contributedConfigurations() const { return m_contribConfigurations; }
    // Ribbon 页/组贡献（纯数据；条目自带 provider，mount 打标、unmount 按 provider 撤）。
    QList<RibbonPageDecl> ribbonPages() const { return m_ribbonPages; }
    QList<RibbonGroupDecl> ribbonGroupsOf(const QString &pageId) const;
    // 按 place 取菜单项（place 原串，如 "view/title" / "menubar/plot"）。
    QList<OwnedMenuItem> menuItemsIn(const QString &place) const;

    struct ContributionDiagnostic
    {
        QString owner;
        QString keyPath;
        QString message;
    };
    QList<ContributionDiagnostic> contributionDiagnostics() const { return m_contribDiagnostics; }
    void clearContributionDiagnostics() { m_contribDiagnostics.clear(); }
    void addContributionDiagnostic(const QString &owner, const QString &keyPath, const QString &message)
    {
        m_contribDiagnostics.append(ContributionDiagnostic{owner, keyPath, message});
    }

    // === 数据表（机制唯一：Registry<T>；内容全是数据，直接读）===
    Registry<PackInfo> packs; // 包自我声明
    Registry<UiAction> uiActions;
    Registry<ScriptSpec> scripts;
    Registry<DataAsset> dataAssets;
    Registry<DocEntry> docs;
    Registry<ExampleEntry> examples;
    Registry<ReportTemplate> reports;
    Registry<ViewTitleActionSpec> viewTitleActions;
    Registry<ItemContextSpec> itemContexts;
    Registry<ThemeTokenSpec> themeTokens;

    // === 外壳查询面：按视图/使用者裁剪，工作台不直接翻表 ===
    QList<ViewTitleActionSpec> titleActionsFor(const QString &viewId) const;
    QList<ItemContextSpec> itemContextsFor(const QString &viewId) const;
    QList<ThemeTokenSpec> themeTokensAll() const;
    // 主题令牌兜底色查询：未贡献返回空串（工作台用它决定"用默认色还是用包声明的色"）。
    QString themeFallback(const QString &tokenId) const;

    // === 解析器视图（行为式条目，所有权在注册表）===
    QList<IMessageParser *> parsers() const;
    QList<IMessageParser *> parsersByDomain(Domain domain) const;
    IMessageParser *parser(const QString &id) const;
    IMessageParser *parserForProtocol(const QString &protocolId) const;
    QList<IMessageParser *> parsersByTransport(const QString &transport) const;

    // === 旧 API 兼容别名（内部筛 outputs() 含 FrameBatch 的解析器）===
    bool registerDriver(std::unique_ptr<IMessageParser> driver);
    bool unregisterDriver(const QString &id);
    IMessageParser *driverForFormat(const QString &format) const;
    IMessageParser *driverForPath(const QString &path) const;
    QList<IMessageParser *> drivers() const;
    QList<IMessageParser *> driversByDomain(Domain domain) const;
    QList<Domain> domains() const;
    QStringList ids() const;
    bool contains(const QString &id) const;
    // count() 即 RegistryNode::count override，**唯一口径 = packs 表数**
    // （diag.registries 用；无第二口径，杜绝歧义）。查解析器数量一律
    // drivers().size()——两个数字两套名字，不存在隐式转换。

    // === 协议视图别名（供 ProtocolInspectorDialog / CLI）===
    QList<IMessageParser *> messageParsers() const { return parsers(); }
    QList<IMessageParser *> messageParsersByDomain(Domain domain) const { return parsersByDomain(domain); }
    IMessageParser *messageParser(const QString &id) const { return parser(id); }
    IMessageParser *messageParserForProtocol(const QString &protocolId) const { return parserForProtocol(protocolId); }
    QList<IMessageParser *> messageParsersByTransport(const QString &transport) const
    {
        return parsersByTransport(transport);
    }

private:
    void recordContributionIssue(const QString &owner, const QString &keyPath, const QString &message);

    // contributes 贡献面：command id → 条目（保序，先到者为准）
    Registry<ContributedCommand> m_contribCommands;
    QHash<QString, QString> m_contribCommandOwner; // command id → owner（归属索引）
    QHash<QString, QStringList> m_contribByOwner;  // owner → 该 owner 的 command id
    QList<QString> m_contribOwnerOrder;
    QList<PaletteEntry> m_contribPalette;
    QList<OwnedViewContainer> m_contribViewContainers;
    QList<OwnedView> m_contribViews;
    QList<OwnedMenuItem> m_contribMenuItems;
    QList<OwnedColor> m_contribColors;
    QList<OwnedStatus> m_contribStatuses;
    QList<OwnedCustomEditor> m_contribCustomEditors;
    QHash<QString, QString> m_contribEditorViewTypes; // viewType -> owner（跨 owner 唯一）
    QList<OwnedConfiguration> m_contribConfigurations;
    QList<RibbonPageDecl> m_ribbonPages;
    QList<RibbonGroupDecl> m_ribbonGroups;
    QHash<QString, QString> m_contribConfigKeys; // 属性点号键 -> owner（跨 owner 唯一）
    QHash<QString, QString> m_contribConfigIds;  // 分组 id -> owner（跨 owner 唯一，focusSection 精确匹配）
    QList<ContributionDiagnostic> m_contribDiagnostics;

    std::vector<std::unique_ptr<IMessageParser>> m_parsers; // 全部解析器（含旧 driver 包装包的）
};

} // namespace nextpilot::plotscope::workbench
