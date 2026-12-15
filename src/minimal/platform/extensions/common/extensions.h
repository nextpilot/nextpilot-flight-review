#pragma once

// contributes 声明层契约（对位 VSCode platform/extensions/common/extensions.ts 的
// IExtensionContributions 家族）。路径与文件名 1:1 归位到 platform/extensions/common/extensions。
// namespace 沿用 workbench（C++ namespace vs TS module 的语言差异，对位 configurationRegistry
// 归位 platform 后保留原 namespace 的先例），以免破坏四十余处消费者语义。
// 头内三个产品自有承载字段（actions/activities/themeTokens，类型 UiAction/ActivityItem/
// ThemeTokenSpec 定义在 editor/browser/services/contribution.h）依赖 editor 层纯数据结构；
// 由 L3 target ps_contributions 编译（platform 目录源文件由上层 target 编译有先例：
// ps_configuration 编译 workbench/services/preferences/preferencesValidation.cpp），无平台倒挂。
// 从 workbench/common/contributions.h 合并体拆出（该文件基准 contributions.ts 只留 Registry 骨架）。

#include "platform/configuration/common/configurationRegistry.h"
#include "workbench/common/editor/editorInput.h"
#include "editor/browser/services/contribution.h"

#include <QByteArray>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

// === contributes 契约数据结构（对位 VSCode platform/extensions/common/extensions.ts 的
// IExtensionContributions / ICommand / IMenu / IView / IViewContainer / IColor / IWebviewEditor）===
namespace nextpilot::plotscope::workbench {

// Ribbon 页签声明。对位 VSCode menusExtensionPoint.ts 的 place（menubar/<pageId>）
// 与 actions.ts 的 MenuId；pageId 是本仓 Ribbon 布局常量，工作台不解析业务语义。
struct RibbonPageDescriptor
{
    QString id;
    QString label;
    int order = 0;
    QString provider; // 归属（mount 时 stamp；卸载按 provider 整批撤，沿用 UiAction/ActivityItem 同名）
    QString when;     // 页级可见条件（VSCode contributes 原生键名；空 = 恒真，求值归命令层）
};

// Ribbon 分组声明。对位 actions.ts 的 IMenuItem.group（组 id）；pageId 指回 RibbonPageDescriptor.id。
struct RibbonGroupDescriptor
{
    QString id;
    QString label;
    QString pageId;
    int order = 0;
    QString provider; // 归属（mount 时 stamp；卸载按 provider 整批撤）
};

// 动态动作提供器声明：slotId -> provider 对象指针（借用）。变化经
// contributes.commands[] —— 键名照 VSCode（command/title/category/icon），order 为本仓排序扩展。
struct ICommand
{
    QString command; // 全局唯一 id
    QString title;
    QString category; // 命令面板分组标题
    QString icon;     // iconId；未注册用占位图标（icons 键落地后校验）
    int order = 0;
};

// contributes.menus.commandPalette[] —— 条目 {command, group, when}。
struct CommandPaletteMenuItem
{
    QString command; // 指向 commands[].command
    QString group;   // "group@N"，排序归外壳
    QString when;    // 上下文表达式，只存串，求值归命令层
};

// contributes.menus 其余 place[]（§3.0.1 固定枚举）：
//   editor/context | view/title | view/item/context | menubar/<pageId>
// 条目 {command, group, when}；label/icon/order 为本仓呈现扩展（VSCode 用命令 title）。
// place 存原串；menubar/<pageId> 的 pageId 由外壳按 place 查页，不解析业务 id。
// manifest 贡献的菜单条目：对位基准 IExtensionContributions.menus 的值类型
// `IMenu`（extensions.ts:95，字段 command/alt/when/group）。本仓将基准
// `{ [context]: IMenu[] }` 的 context key 展平为 place 字段，另加呈现扩展 label/icon/order。
struct IMenu
{
    QString place;
    QString command;
    QString group;
    QString when;
    QString label;
    QString icon;
    int order = 0;
};

// contributes.viewsContainers[] —— VSCode 视图容器（activity bar 入口）。
// area 只认 sidebar/bottom/auxiliary（§3.0.12 中央区只接受编辑器）；
// 本仓 ribbon 页签也经此声明（area="ribbon"），因为它是容器不是内容。
struct IViewContainer
{
    QString id; // 全局唯一
    QString title;
    QString area; // sidebar | bottom | auxiliary | activitybar | ribbon
    QString icon;
    int order = 0;
    QString owner; // 声明者归属（parse 不填；ViewsRegistry::declare 时写）

    // Activity Bar 入口（area=activitybar）的归属字段；普通 sidebar/bottom/auxiliary/ribbon
    // 容器留空。此前挂在 ActivityItem 上，现由容器承载：ActivityItem 只描述入口外观，
    // 归属绑定归容器声明，工作台/装配期只消费不解析业务语义。
    QStringList panelTypes;          // 属于本 activity 的面板类型 id
    QString centralEditor;           // 点击后打开的中央编辑器 viewType（空=不动中央）
    IResourceEditorInput centralRef; // 中央编辑器资源引用（owner 构造，工作台只消费不解析）
    QString ribbonPage;              // 点击后切到的 ribbon 页 id
};

// contributes.views[] —— 视图（面板），container 指向 viewsContainers[].id。
struct IView
{
    QString id; // 全局唯一
    QString name;
    QString container; // 所属 viewsContainers[].id
    QString icon;      // 对位 ViewDescriptor.iconPath；纯名字，不带 `:/`、不带扩展名
    QString when;
    int order = 0;
    QString owner; // 声明者归属（parse 不填；ViewsRegistry::declare 时写）
};

// contributes.colors[] —— 语义色 token（原 IUiContext 主题 token 声明迁此）。
struct IColor
{
    QString id;    // 语义名，如 "plot.cursor"
    QString dark;  // #RRGGBB
    QString light; // #RRGGBB
};

// 状态栏项运行时槽位（非 manifest 声明点）——StatusbarService 内部存储，addEntry 登记后落此表。
// 定位元数据 id/alignment/priority 对位基准 addEntry(entry, id, alignment, priority) 的入参
// （statusbarPart.ts:59），内容与基准 IStatusbarEntry 同形。VSCode 无 contributes.statusbar：
// 状态栏项一律走运行时 createStatusBarItem/addEntry，故此结构不承载任何 manifest 字段。
struct ContributedStatus
{
    QString id;                                              // addEntry 的 id 参数
    StatusbarAlignment alignment = StatusbarAlignment::LEFT; // addEntry 的 alignment 参数
    int priority = 0;                                        // addEntry 的 priority 参数
    QString when;                                            // 可见性表达式（空=总是显示）
    QString icon;                                            // Qt 图标名（基准用 $(icon) 内联 text，形式差异）
    IStatusbarEntry entry;                                   // 基准内容契约
};

// contributes.languages[] —— VSCode 语言声明（languagesExtensionPoint.ts 的
// ILanguageExtensionPoint）。语义与基准逐项一致：**编辑器语言**（python/lua/json/...），
// 字段与基准逐项对位：id 唯一；extensions 带点（".py"）；filenames 精确文件名；
// filenamePatterns 为 glob；mimetypes 为 MIME 列表；firstLine 为正则串；aliases 为展示别名；
// configuration 为 language 配置文件路径；icon 为 {light, dark} 双主题图标。
//
// 数据格式声明（ulog/csv/mdf4/... 由哪个解析器提供）不占用本键，归
// `contributes.datatypes`（见 IExtensionContributions::datatypes 与 DatatypesRegistry）。
struct ILanguageContribution
{
    QString id;                   // 语言 id（如 "python" / "lua" / "json"）
    QStringList extensions;       // 文件后缀，带点（".py" ".lua"）
    QStringList filenames;        // 精确文件名（如 "Makefile" ".bashrc"）
    QStringList filenamePatterns; // glob 模式（如 "*.py" "**/.config/*"）
    QString firstLine;            // 首行正则串，内容嗅探用（空=不嗅探）
    QStringList aliases;          // 展示别名（如 "Python"）
    QStringList mimetypes;        // MIME 列表（空时按 "text/x-<id>" 派生）
    QString configuration;        // language 配置文件路径（本仓通常为空）
    QString iconLight;            // icon.light 主题图标 id（空=无）
    QString iconDark;             // icon.dark 主题图标 id（空=无）
    QString provider;             // 声明者归属（mount 时 stamp；卸载按 provider 整批撤）
};

// contributes.customEditors[] —— VSCode 自定义编辑器声明。
// viewType 全局唯一（先 parser 内去重、跨 owner 由 ExtensionRegistry mount 诊断）；
// selector 按 mime / filenamePattern / scheme 匹配资源，工作台据此选编辑器，不解释业务。
// selector 三路对位基准 `EditorSelector`（editorResolverService.ts）：
//   { filenamePattern } | { mime } | { scheme }，同一条只取一路。
struct ContributedEditorSelector
{
    QString mime;            // 如 "application/x-pschema"
    QString filenamePattern; // 如 "*.pschema"（简单 glob）
    QString scheme;          // 如 "file" / "settings"（资源 scheme，不看路径）
};

// 编辑器优先级，对位基准 `RegisteredEditorPriority`（editorResolverService.ts:144）：
// 五档 builtin / option / exclusive / default / explicit 全量落地，与基准枚举同名同序。
// 语义逐档对位基准：
// - exclusive = 命中即独占接管，候选列表为空（getEditors 返回空）、默认裁决短路；
// - default   = 命中 selector 即默认接管（基准 default=4）；
// - builtin   = 内置兜底，仅在没有更高优先级命中时生效（基准 builtin=3）；
// - option    = 不参与默认裁决，只在 `Reopen Editor With...` 候选里出现（基准 option=1）；
// - explicit  = 不进默认裁决，仅在 editorAssociations 命中或显式强开时生效（基准 explicit=0）。
enum class EditorPriority
{
    Builtin,
    Option,
    Exclusive,
    Default,
    Explicit,
};

// 优先级 → 排名，对位基准 `priorityToRank`（editorResolverService.ts:465）：
// exclusive 5 > default 4 > builtin 3 >（text editor 2，基准仅注释硬编码、无枚举档）> option 1 > explicit 0。
// 本仓 default 编辑器即文本编辑器本体（DEFAULT_EDITOR_ASSOCIATION.id），不单列 2 档，避免双身份。
constexpr int editorPriorityToRank(EditorPriority priority)
{
    switch (priority)
    {
        case EditorPriority::Exclusive: return 5;
        case EditorPriority::Default: return 4;
        case EditorPriority::Builtin: return 3;
        case EditorPriority::Option: return 1;
        case EditorPriority::Explicit: return 0;
    }
    return 1; // 对位基准 default 分支：return 1
}

// 扩展点字符串 ↔ 枚举（五档全覆盖，逐字对齐 RegisteredEditorPriority 的字符串值）。
// manifest 落点按基准 contributes.customEditors.priority schema（extensionPoint.ts:30-36）
// 只接受 default / option / explicit 三档；builtin（宿主内置）与 exclusive（宿主独占）
// 由宿主代码使用，manifest 声明处单独拒收，不在此转换函数里限制。未知值返回 false。
bool editorPriorityFromString(const QString &text, EditorPriority *out);
QString editorPriorityToString(EditorPriority priority);

struct IWebviewEditor
{
    QString viewType; // 全局唯一，registerEditorProvider 的对位键
    QString displayName;
    QList<ContributedEditorSelector> selector;
    EditorPriority priority = EditorPriority::Default; // 对位 contributes.customEditors.priority
    QString owner;                                     // 声明者归属（parse 不填；declare 时写）

    // 对位基准 RegisteredEditorOptions.canSupportResource（common/editorResolverService.ts:178）：
    // 声明该编辑器是否能打开给定资源；空表示"全部支持"（基准省略即 assume everything）。
    // 裁决阶段用它过滤候选（findMatchingEditors:676 / getDefaultEditorSelection:777,786 /
    // findEditor:806），与 provider 创建阶段的 canOpen 是两个不同环节。
    std::function<bool(const IResourceEditorInput &)> canSupportResource;
};

// IConfigurationPropertySchema / IConfigurationNode 已按 1:1 归位到基准
// platform/configuration/common/configurationRegistry.h，经顶部 include 暴露，语义/字段名不变。

// 一个 owner 解析后的 contributes 表（全文唯一名）。
struct IExtensionContributions
{
    QString owner;
    QList<ICommand> commands;
    QList<CommandPaletteMenuItem> commandPalette;

    // 视图/菜单/颜色声明（对位 VSCode contributes 同名键）。
    QList<IViewContainer> viewContainers;
    QList<IView> views;
    QList<IMenu> menuItems;
    QList<IColor> colors;

    // 编辑器声明（对位 VSCode contributes.customEditors）。
    QList<IWebviewEditor> customEditors;

    // 配置声明（对位 VSCode contributes.configuration）。
    QList<IConfigurationNode> configurations;

    // languages 声明（对位 VSCode contributes.languages）：编辑器语言（python/lua/...）。
    // 语言判定与 Lexer/高亮选择经 ILanguageService 消费，不再承载数据格式。
    QList<ILanguageContribution> languages;

    // datatypes 声明（仓内扩展点，基准 1.148.0 无此键、也无对位物：VSCode 里"某种字节用哪个
    // 解析器"是各扩展内部实现，不构成宿主契约。登记见 docs/design/vscode-alignment.md §3.1）。
    // 语义：**某数据格式由谁提供**——id + 后缀 + 首行特征 + 别名，宿主按后缀/首行发现
    // 解析器。contributes.languages 只承载编辑器语言，本键是解析器发现的唯一声明面，
    // DatatypesRegistry 消费本键；dataload 仍不 include 任何 toolbox、不 dlopen。
    QList<ILanguageContribution> datatypes;

    // 内置扩展（原模块）代码侧 UI 声明：ribbon 页/组/动作/活动/主题令牌/动态提供器。
    // 对位 menusExtensionPoint.ts（menus 的 place/group）与 actions.ts（MenuId/MenuItem.group）。
    // 状态栏项不在此声明面：VSCode 无 contributes.statusbar，一律走运行时
    // StatusbarService::addEntry（createStatusBarItem 对位），故无 statuses 字段。
    QList<RibbonPageDescriptor> ribbonPages;
    QList<RibbonGroupDescriptor> ribbonGroups;
    QList<UiAction> actions;
    QList<ActivityItem> activities;
    QList<ThemeTokenSpec> themeTokens;

    bool isEmpty() const
    {
        return commands.isEmpty() && commandPalette.isEmpty() && viewContainers.isEmpty() && views.isEmpty() &&
               menuItems.isEmpty() && colors.isEmpty() && customEditors.isEmpty() && configurations.isEmpty() &&
               languages.isEmpty() && datatypes.isEmpty() && ribbonPages.isEmpty() && ribbonGroups.isEmpty() &&
               actions.isEmpty() && activities.isEmpty() && themeTokens.isEmpty();
    }
};

// 数据格式注册表：汇总所有来源的 `contributes.datatypes`（manifest 声明 + 运行期投影），
// 按后缀/首行发现格式 id。纯数据、无业务依赖，宿主据此选解析器、
// dataload 据此发现"谁解析这种字节"，不再 include 任何 toolbox。
//
// 命名与对位：基准只有 `LanguagesRegistry`（收 `contributes.languages`），没有数据格式
// 注册表，本类是仓内扩展点（见 docs/design/vscode-alignment.md §3.1）。取 `datatypes` +
// `Registry` 的构词，与 `LanguagesRegistry` 平行但**不冒充**基准类型。
// 消费源是 datatypes 而非 languages：languages 只承载编辑器语言语义。
//
// 冲突口径：同 id 后声明者覆盖内容，声明顺序保留首次出现的位次（对位基准
// `LanguagesRegistry` 的 `registerLanguage` 覆盖语义 + 本仓 claimId 的"先占位"口径）。
class DatatypesRegistry
{
public:
    // 从一份 contributes 声明聚合（owner 由 contributes.owner 携带）。
    // 多扩展场景由调用方遍历 getExtensions() 逐份 declare（避免 contributes 头反向
    // 依赖 IExtensionDescription——后者定义于 extensionDescriptionRegistry.h 且 include 本头）。
    void declare(const IExtensionContributions &contributes);

    // 后缀 → 格式 id；带点/不带点等价，大小写不敏感；未登记返回空串。
    QString formatForSuffix(const QString &suffix) const;
    // 路径后缀 → 格式 id。
    QString formatForPath(const QString &path) const;
    // 首行字节嗅探 → 格式 id（按声明顺序逐条匹配 firstLine 子串；空=未命中）。
    QString sniffFormat(const QByteArray &firstLine) const;
    // 全部已声明格式 id。
    QStringList formats() const;
    // 已声明后缀（带点小写、去重）。
    QStringList suffixes() const;
    // 按 id 取声明（未找到返回 nullptr）。
    const ILanguageContribution *entry(const QString &id) const;
    void clear();

private:
    QHash<QString, ILanguageContribution> m_byId; // id → 声明
    QStringList m_order;                          // 声明顺序（嗅探优先级）
};

// 一条诊断：keyPath 如 "menus.view/title[2]" / "commands[1].command"。
struct ParseIssue
{
    QString keyPath;
    QString message;
};

struct ParseResult
{
    bool ok = true; // 无 issue 才为 true
    QList<ParseIssue> issues;
    IExtensionContributions doc;
};

// 单次解析、无副作用。contributes 为已取出的 contributes 对象，owner 为声明者 id。
ParseResult parseManifestContributes(const QJsonObject &contributes, const QString &owner);

} // namespace nextpilot::plotscope::workbench
