#pragma once

// contributes 声明层契约（对位 VSCode platform/extensions/common/extensions.ts 的
// IExtensionContributions 家族）。路径与文件名 1:1 归位到 platform/extensions/common/extensions。
// namespace 沿用 workbench（C++ namespace vs TS module 的语言差异，对位 configurationRegistry
// 归位 platform 后保留原 namespace 的先例），以免破坏四十余处消费者语义。
// 头内三个产品自有承载字段（actions/activities/themeTokens）与 actions 的 UiAction 同在本文件，
// 都是纯数据，不依赖环境层；
// 由 ps_contributions（契约层）编译（platform 目录源文件由上层 target 编译有先例：
// ps_configuration 编译 workbench/services/preferences/preferencesValidation.cpp），无平台倒挂。
// 从 workbench/common/contributions.h 合并体拆出（该文件基准 contributions.ts 只留 Registry 骨架）。

#include "platform/configuration/common/configurationRegistry.h"
#include "platform/editor/common/editor.h"

#include <QByteArray>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include "base/common/uri.h"

#include <functional>
#include <optional>
#include <stdexcept>
#include <variant>
#include <QMap>
#include <QSet>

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
    QString provider; // 归属（mount 时 stamp；卸载按 provider 整批撤，沿用 UiAction/IViewContainer 同名）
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

// contributes.menus 其余 place[]（固定枚举）：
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
// area 只认 sidebar/bottom/auxiliary（中央区只接受编辑器）；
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
    // 容器留空。归属字段由容器承载：IViewContainer 只描述入口外观，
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

// === 五类声明数据（UiAction / IViewContainer / ViewTitleActionSpec / ItemContextSpec /
//     ThemeTokenSpec）：纯数据，解析器见 parseManifestContributes ===
// 与 IExtensionContributions 同处一个头，对位基准 extensions.ts 把 contributes 的各 interface
// 写在同一文件的做法；这些结构没有任何虚函数与容器逻辑，身份（id / provider）是字段。

// 一个 UI 入口：点一下发一个意图。真控件由外壳/模块按描述创建，本结构无指针。
struct UiAction
{
    QString id;    // 稳定标识，如 "ap.plot.attitude"
    QString label; // 显示文本，如 "姿态曲线"
    // 挂载点 id：对位 VSCode `IMenuItem` 的 `group`（menus.place 内的分组）。
    // 本仓 Ribbon 页/组（如 "ribbon.group.plot.series"）是该 group 的产品渲染形态，
    // `ribbon.*` 常量属应用布局，不是 VSCode 通用约定。
    QString slotId;
    QString commandId; // 点击后发射的意图 op（空=仅占位）；如 "plot.render"
    QString data;      // 附加数据（可选，如预置的 PlotSpec JSON）
    QString icon;      // 图标名（可选），如 "plot.refresh"；由外壳解析成 QIcon

    // 画廊（Gallery）呈现：空=普通按钮；非空=画廊项，值即分组名（如"曲线"/"文件格式"）。
    // 同一 area 下 galleryGroup 非空的动作会被外壳收进一个 SARibbonGallery 按组展示，
    // 而不是逐个按钮——这是"plot 类型 / parse 类型都能用图库选"的数据来源。
    // core 只存字符串，缩略图由 GUI 层按 icon id 解析，headless 仍可读声明。
    QString galleryGroup;
    // 快捷键（如 "Ctrl+O"）：空=不绑定。它是**动作的属性**，不是独立机制——
    // 由外壳建 QAction 时 setShortcut，于是快捷键与按钮/图库项触发同一个 action id、
    // 走同一条意图路径；headless 也能读到声明，随扩展包装卸一起消失。
    QString shortcut;
    // 组内排序权重（默认 0，越小越靠前）。比较时先比 order，再比 id 保证稳定。
    int order = 0;

    // 呈现尺寸：true=竖占两行的主入口大按钮（ribbon 里的"大按钮"）；
    // false=普通小按钮。由外壳决定具体像素，声明里只描述"重不重要"。
    bool large = false;
    // 切换型动作（网格/边框/图例/工具模式）：外壳建成可勾选的按钮。
    bool checkable = false;

    // 归属扩展 identifier，按扩展整批装卸的依据；minimal 构建内无写入方（UiAction 由 toolbox 旧包使用）。
    QString provider;

    // 可见条件（空=恒真）：与命令层同一套白名单语法；registry 只存串，求值归外壳。
    // 放在结构末尾：既有包按位置初始化（id, label, area, commandId, data…），
    // 新字段插在中间会让 when 吃掉 commandId、commandId 吃掉 data——c7 首编已验证过这个坑。
    QString when;
};

// === VS Code 对位的四个贡献点 ===
//
// 这四类都是"模块/包声明、工作台呈现"的纯数据；工作台只按描述建控件/求 when，
// 不解释业务语义。没有它们，模块想加一个刷新按钮就得改 gui，域化就漏了。

// 1) 视图标题栏动作（VS Code 的 `view/title`）：面板自己的刷新/固定/导出/关闭。
//    commandId 指向命令层，点一下走同一条意图路径（与 Ribbon 按钮无差别）。
struct ViewTitleActionSpec
{
    QString viewId;    // 哪个视图（contributes.views 声明的 id）
    QString commandId; // 命令 id
    QString when;      // 上下文表达式（空=恒真）
    int order = 0;     // 标题栏内排序
    QString group;     // 分组（navigation / export …），工作台按组排布，不逐条硬编码

    QString provider; // 归属字段，当前无写入方
};

// 2) 视图条目右键（VS Code 的 `view/item/context`）：菜单项绑定到"条目"而非视图。
//    when 里可用 item.* 键，但**只在 View 作用域解析**：
//    由持有该视图的模块在选中变化时写进 View 层，切视图即整层替换，跨域不可见。
struct ItemContextSpec
{
    QString viewId;    // 条目所属视图
    QString commandId; // 命令 id
    QString when;      // 可含 item.kind / item.id / item.multiSelect
    QString domain;    // 键空间归属域（data / plot / protocol …），跨层经 adapter 转
    int order = 0;

    QString provider; // 归属字段，当前无写入方；条目动作由声明方自行铺开
};

// 3) 主题语义色（VS Code 的 `colors`）：模块声明的语义色，工作台解析成实际画笔/调色板。
//    只给"语义名 + 兜底色"，具体色值由主题决定——模块不该硬编码 RGB。
struct ThemeTokenSpec
{
    QString id;          // 语义名，如 "plot.cursor" / "plot.abMeasure"
    QString fallback;    // 主题未定义时的兜底色（#RRGGBB）
    QString description; // 说明（设置页/诊断里显示）

    QString provider; // 归属由 registerExtensionTokens 的 owner 参数携带，本字段不参与
};

// 一个 owner 解析后的 contributes 表（全文唯一名）。
struct IExtensionContributions
{
    QString owner;
    QList<ICommand> commands;

    // 视图/菜单/颜色声明（对位 VSCode contributes 同名键）。
    // commandPalette 条目与基准一致：不做专用结构，统一落 menuItems（place = "commandPalette"）。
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
    // 解析器"是各扩展内部实现，不构成宿主契约。登记）。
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
    QList<ThemeTokenSpec> themeTokens;

    bool isEmpty() const
    {
        return commands.isEmpty() && viewContainers.isEmpty() && views.isEmpty() && menuItems.isEmpty() &&
               colors.isEmpty() && customEditors.isEmpty() && configurations.isEmpty() && languages.isEmpty() &&
               datatypes.isEmpty() && ribbonPages.isEmpty() && ribbonGroups.isEmpty() && actions.isEmpty() &&
               themeTokens.isEmpty();
    }
};

// 数据格式注册表：汇总所有来源的 `contributes.datatypes`（manifest 声明 + 运行期投影），
// 按后缀/首行发现格式 id。纯数据、无业务依赖，宿主据此选解析器、
// dataload 据此发现"谁解析这种字节"，不再 include 任何 toolbox。
//
// 命名与对位：基准只有 `LanguagesRegistry`（收 `contributes.languages`），没有数据格式
// 注册表，本类是仓内扩展点。取 `datatypes` +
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

// ============================================================================
// 以下逐项对位 VSCode 1.148.0 platform/extensions/common/extensions.ts 的具名契约。
// 基准 ?: 字段用 std::optional 承载；联合类型用 std::variant/QVariant 承载；
// readonly 按值语义保留。IExtensionContributions/ICommand/IMenu/IColor/IView/
// IViewContainer/IWebviewEditor 已有上方简化承载，不重复定义。
// ============================================================================

// extensions.ts:61 IDebugger。
struct IDebugger
{
    std::optional<QString> label;
    QString type;
    std::optional<QString> runtime;
};

// extensions.ts:67 IGrammar。
struct IGrammar
{
    std::optional<QString> language;
};

// extensions.ts:71 IJSONValidation。fileMatch: string | string[]。
struct IJSONValidation
{
    std::variant<QString, QStringList> fileMatch;
    QString url;
};

// extensions.ts:76 IJSONValidationRegistry。
struct IJSONValidationRegistry
{
    QString url;
};

// extensions.ts:80 IKeyBinding。
struct IKeyBinding
{
    QString command;
    QString key;
    std::optional<QString> when;
    std::optional<QString> mac;
    std::optional<QString> linux;
    std::optional<QString> win;
};

// extensions.ts:89 ILanguage。
struct ILanguage
{
    QString id;
    QStringList extensions;
    QStringList aliases;
};

// extensions.ts:102 ISnippet。
struct ISnippet
{
    QString language;
};

// extensions.ts:106 ITheme。
struct ITheme
{
    QString label;
};

// extensions.ts:134 ICodeActionContributionAction。
struct ICodeActionContributionAction
{
    QString kind;
    QString title;
    std::optional<QString> description;
};

// extensions.ts:140 ICodeActionContribution。
struct ICodeActionContribution
{
    QStringList languages;
    QList<ICodeActionContributionAction> actions;
};

// extensions.ts:145 IAuthenticationContribution。
struct IAuthenticationContribution
{
    QString id;
    QString label;
    std::optional<QStringList> authorizationServerGlobs;
};

// extensions.ts:151 IWalkthroughStep。media 为 4 支联合，用 QVariant 承载。
struct IWalkthroughStep
{
    QString id;
    QString title;
    std::optional<QString> description;
    QVariant media;
    QStringList completionEvents;
    std::optional<QString> doneOn; // { command: string } 用 command 承载
    std::optional<QString> when;
};

// extensions.ts:166 IWalkthrough。
struct IWalkthrough
{
    QString id;
    QString title;
    std::optional<QString> icon;
    QString description;
    QList<IWalkthroughStep> steps;
    std::optional<QStringList> featuredFor;
    std::optional<QString> when;
};

// extensions.ts:176 IStartEntry。
struct IStartEntry
{
    QString title;
    QString description;
    QString command;
    std::optional<QString> when;
    QString category; // 'file' | 'folder' | 'notebook'
};

// extensions.ts:184 INotebookEntry。
struct INotebookEntry
{
    QString type;
    QString displayName;
};

// extensions.ts:189 INotebookRendererContribution。
struct INotebookRendererContribution
{
    QString id;
    QString displayName;
    QStringList mimeTypes;
};

// extensions.ts:195 IDebugVisualizationContribution。
struct IDebugVisualizationContribution
{
    QString id;
    QString when;
};

// extensions.ts:200 ITranslation。
struct ITranslation
{
    QString id;
    QString path;
};

// extensions.ts:205 ILocalizationContribution。
struct ILocalizationContribution
{
    QString languageId;
    std::optional<QString> languageName;
    std::optional<QString> localizedLanguageName;
    QList<ITranslation> translations;
    QVariant minimalTranslations; // { [key:string]: string }
};

// extensions.ts:213 IChatParticipantContribution。
struct IChatParticipantContribution
{
    QString id;
    QString name;
    QString fullName;
    std::optional<QString> description;
    std::optional<bool> isDefault;
    QVariant commands; // { name: string }[]
};

// extensions.ts:222 IToolContribution。
struct IToolContribution
{
    QString name;
    QString displayName;
    QString modelDescription;
    std::optional<QString> userDescription;
};

// extensions.ts:229 IToolSetContribution。
struct IToolSetContribution
{
    QString name;
    QString referenceName;
    QString description;
    std::optional<QString> icon;
    QStringList tools;
};

// extensions.ts:237 IMcpCollectionContribution。
struct IMcpCollectionContribution
{
    QString id;
    QString label;
    std::optional<QString> when;
};

// extensions.ts:243 IChatFileContribution。
struct IChatFileContribution
{
    QString path;
    std::optional<QString> name;
    std::optional<QString> description;
    std::optional<QString> when;
    std::optional<QStringList> sessionTypes;
};

// extensions.ts:324-329 workspace support 类型族。
struct LimitedWorkspaceSupportType
{
    QString value = QStringLiteral("limited");
};
using ExtensionUntrustedWorkspaceSupportType = std::variant<bool, QString>;
struct ExtensionUntrustedWorkspaceSupport
{
    bool supported = false;
    QString description;
    std::optional<QStringList> restrictedConfigurations;
};
using ExtensionVirtualWorkspaceSupportType = std::variant<bool, QString>;
struct ExtensionVirtualWorkspaceSupport
{
    bool supported = false;
    QString description;
};

// extensions.ts:289 IExtensionCapabilities。
struct IExtensionCapabilities
{
    std::optional<ExtensionVirtualWorkspaceSupport> virtualWorkspaces;
    std::optional<ExtensionUntrustedWorkspaceSupport> untrustedWorkspaces;
    struct AgentsWindow
    {
        bool supported = false;
    };
    std::optional<AgentsWindow> agentsWindow;
};

// extensions.ts:341 IExtensionIdentifier。
struct IExtensionIdentifier
{
    QString id;
    std::optional<QString> uuid;
};

// extensions.ts:403 ExtensionType / :408 TargetPlatform（const enum → enum class）。
enum class ExtensionType
{
    System,
    User
};
enum class TargetPlatform
{
    WIN32_X64,
    WIN32_ARM64,
    LINUX_X64,
    LINUX_ARM64,
    LINUX_ARMHF,
    ALPINE_X64,
    ALPINE_ARM64,
    DARWIN_X64,
    DARWIN_ARM64,
    WEB,
    UNIVERSAL,
    UNKNOWN,
    UNDEFINED
};

// extensions.ts:369 IRelaxedExtensionManifest（本仓 contributes 用现有 IExtensionContributions）。
struct IRelaxedExtensionManifest
{
    QString name;
    std::optional<QString> displayName;
    QString publisher;
    QString version;
    struct Engines
    {
        QString vscode;
    } engines;
    std::optional<QString> description;
    std::optional<QString> main;
    std::optional<QString> type;
    std::optional<QString> browser;
    std::optional<bool> preview;
    std::optional<QString> l10n;
    std::optional<QString> icon;
    std::optional<QStringList> categories;
    std::optional<QStringList> keywords;
    std::optional<QStringList> activationEvents;
    std::optional<QStringList> extensionDependencies;
    std::optional<QStringList> extensionAffinity;
    std::optional<QStringList> extensionPack;
    QVariant extensionKind; // ExtensionKind | ExtensionKind[]
    std::optional<IExtensionContributions> contributes;
    std::optional<QString> repository; // { url }
    std::optional<QString> bugs;       // { url }
    std::optional<QStringList> originalEnabledApiProposals;
    std::optional<QStringList> enabledApiProposals;
    std::optional<QString> api;
    QVariant scripts; // { [key:string]: string }
    std::optional<IExtensionCapabilities> capabilities;
};
using IExtensionManifest = IRelaxedExtensionManifest; // 基准 Readonly<IRelaxedExtensionManifest>

// extensions.ts:429 IExtension。
struct IExtension
{
    ExtensionType type = ExtensionType::User;
    bool isBuiltin = false;
    IExtensionIdentifier identifier;
    IRelaxedExtensionManifest manifest;
    foundation::URI location;
    TargetPlatform targetPlatform = TargetPlatform::UNKNOWN;
    std::optional<QString> publisherDisplayName;
    std::optional<foundation::URI> readmeUrl;
    std::optional<foundation::URI> changelogUrl;
    bool isValid = false;
    QVariant validations; // [Severity, string][]
    bool preRelease = false;
};

// extensions.ts:460 ExtensionIdentifier（大小写不敏感 id，保留原始大小写）。
class ExtensionIdentifier
{
public:
    explicit ExtensionIdentifier(QString value) : value(std::move(value)), lower(this->value.toLower()) {}
    QString value;
    QString lower; // _lower：toKey 用

    static bool equals(const QString &a, const QString &b) { return a.toLower() == b.toLower(); }
    static QString toKey(const QString &id) { return id.toLower(); }
};

// extensions.ts:504 ExtensionIdentifierSet（大小写不敏感集合）。
class ExtensionIdentifierSet
{
public:
    void add(const QString &id) { m_set.insert(ExtensionIdentifier::toKey(id)); }
    bool remove(const QString &id) { return m_set.remove(ExtensionIdentifier::toKey(id)) > 0; }
    bool has(const QString &id) const { return m_set.contains(ExtensionIdentifier::toKey(id)); }
    int size() const { return m_set.size(); }

private:
    QSet<QString> m_set;
};

// extensions.ts:533 ExtensionIdentifierMap<T>（大小写不敏感映射）。
// clang-format off
template <typename T>
class ExtensionIdentifierMap
// clang-format on
{
public:
    void clear() { m_map.clear(); }
    void remove(const QString &id) { m_map.remove(ExtensionIdentifier::toKey(id)); }
    std::optional<T> get(const QString &id) const
    {
        auto it = m_map.constFind(ExtensionIdentifier::toKey(id));
        if (it == m_map.constEnd())
            return std::nullopt;
        return it.value();
    }
    bool has(const QString &id) const { return m_map.contains(ExtensionIdentifier::toKey(id)); }
    void set(const QString &id, const T &value) { m_map.insert(ExtensionIdentifier::toKey(id), value); }

private:
    QMap<QString, T> m_map;
};

// extensions.ts:573 ExtensionError extends Error（本仓以 std::runtime_error 承载）。
class ExtensionError : public std::runtime_error
{
public:
    ExtensionError(const ExtensionIdentifier &extension, const QString &message)
        : std::runtime_error(message.toStdString()), extension(extension)
    {
    }
    ExtensionIdentifier extension;
};

// extensions.ts:591 IRelaxedExtensionDescription extends IRelaxedExtensionManifest。
struct IRelaxedExtensionDescription : IRelaxedExtensionManifest
{
    std::optional<QString> id;
    ExtensionIdentifier identifier{QString{}};
    std::optional<QString> uuid;
    std::optional<QString> publisherDisplayName;
    TargetPlatform targetPlatform = TargetPlatform::UNKNOWN;
    bool isBuiltin = false;
    bool isUserBuiltin = false;
    bool isUnderDevelopment = false;
    foundation::URI extensionLocation;
    bool preRelease = false;
};
// 基准 IExtensionDescription = Readonly<IRelaxedExtensionDescription>：C++ 无 Readonly 泛型，
// 以独立 struct 承载只读视图字段（identifier 唯一主键 + contributes 一份 UI 声明），
// 按基准同文件归位本文件；workbench 侧只经 include 消费，不再另立同名结构。
//
//   identifier      ↔ IExtensionDescription.identifier
//   name            ↔ IExtensionDescription.displayName
//   version         ↔ IExtensionDescription.version
//   dependencies    ↔ IExtensionDescription.extensionDependencies（依赖的 identifier）
//   activationEvents ↔ IExtensionDescription.activationEvents（"*" / "onStartupFinished" /
//                     "onCommand:<id>"）
//   contributes     ↔ package.json 的 contributes 字段（IExtensionContributions 纯数据）
struct IExtensionDescription
{
    QString identifier; // 唯一主键（原模块 id，如 "mod.data"）
    QString name;       // 显示名
    QString version;
    bool isBuiltin = true;
    QStringList dependencies;            // 依赖的 identifier（取代旧 provides/requires 能力名）
    QStringList activationEvents;        // "*" / "onStartupFinished" / "onCommand:<id>"
    IExtensionContributions contributes; // 唯一一份 UI 声明；owner 即 identifier
};

// extensions.ts:631 IBuiltinExtensionsScannerService。
struct IBuiltinExtensionsScannerService
{
    virtual ~IBuiltinExtensionsScannerService() = default;
    using ScanDone = std::function<void(QList<IExtension>)>;
    virtual void scanBuiltinExtensions(ScanDone done) = 0;
};

} // namespace nextpilot::plotscope::workbench
