#pragma once

// 贡献数据契约：模块/扩展声明、工作台呈现用的纯数据结构。
//
// 真实模型（按本仓实现核对）：
//   - 扩展身份是 ExtensionDescription（workbench/services/extensions/common/
//     ExtensionDescription.h）：`identifier` + `contributes` 字段；
//   - `contributes` 由 ContributionParser 解析成 ContributesDoc（与 VSCode package.json
//     的 contributes 同形），本文件只定义其中的纯数据 struct；
//   - 挂载/撤销归 IExtensionService（activateByEvent / deactivateExtension），
//     按 identifier 整批撤；minimal 构建内没有单独的包清单，也没有挂载中转层。
//
// 本文件没有任何虚函数、没有任何容器逻辑——只有六个数据 struct。身份（id / provider）
// 是字段，不是虚函数；provider 由登记方按扩展 identifier 写入，各结构的写入方见字段注释。
//
// 扩展作者要做的事只有两件：
//   1. 声明 contributes（ContributesDoc 的 JSON 形状，见 ContributionParser.h）；
//   2. 经 IExtensionService / BuiltinExtensions 登记并激活；卸载走 deactivateExtension。
//
// 查询方读解析后的声明表（ViewRegistry / MenuRegistry / StatusbarService …）；
// ribbon 页签目前仍经 IExtensionService 聚合。

#include "workbench/common/views/ViewContainerLocation.h"

#include <QList>
#include <QString>

namespace nextpilot::plotscope::workbench {

// === 六类贡献数据（UiAction / ActivityItem / ViewTitleActionSpec / ItemContextSpec /
//     ThemeTokenSpec / StatusbarEntry）：纯数据，解析器见 ContributionParser ===

// 一个 UI 入口：点一下发一个意图。真控件由外壳/模块按描述创建，本结构无指针。
struct UiAction
{
    QString id;        // 稳定标识，如 "ap.plot.attitude"
    QString label;     // 显示文本，如 "姿态曲线"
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

// === VS Code 对位的四个贡献点（契约 §3.8）===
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
//    when 里可用 item.* 键，但**只在 View 作用域解析**（D19）：
//    由持有该视图的模块在选中变化时写进 View 层，切视图即整层替换，跨域不可见。
struct ItemContextSpec
{
    QString viewId;    // 条目所属视图
    QString commandId; // 命令 id
    QString when;      // 可含 item.kind / item.id / item.multiSelect
    QString domain;    // 键空间归属域（data / plot / protocol …），跨层经 adapter 转（D19）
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

// 状态栏项（VS Code 的 `statusbar`，D8 推模式）：模块声明一项，工作台按 side/priority 排布。
// 文本由模块经 IStatusbarService::updateEntry(id,text) 推送，工作台不轮询业务数据。
// provider 由 ExtensionService 写入，缺省 module；状态栏按它成批撤。
enum class StatusSide
{
    Left,
    Right
};

struct StatusbarEntry
{
    QString id; // 稳定标识，如 "data.source.count"
    StatusSide side = StatusSide::Left;
    int priority = 0; // 同侧内升序排布（小的靠边）
    QString when;     // 可见性表达式（空=总是显示）
    QString icon;
    QString tooltip;
    QString commandId; // 点击触发的命令 id（空=不可点击）
    QString provider;  // 所属扩展 identifier

    QString text; // 当前显示文本（updateStatus 更新，工作台只读）
};

// 一个 Activity Bar 入口：点击后切左栏 section 栈并同步 Ribbon 页。
// 纯数据，不持有 QWidget；实际控件由外壳按描述创建。
// VSCode `IViewContainerDescriptor` 的 activity 入口最小面：只描述“入口长什么样”，
// 不携带 Ribbon 页、面板栈或中央编辑器引用。这些归属绑定属于容器声明
// （ContributedViewContainer）与 owner 的显式打开动作，由装配期/消费方解析。
struct ActivityItem
{
    QString id;    // 稳定标识，如 "script"
    QString label; // 显示名，如 "脚本"
    QString icon;  // 图标名，如 "script"
    int order = 0; // Activity Bar 排序

    QString provider; // 装配时由 ActivitybarPart 从 owner 填入
};

} // namespace nextpilot::plotscope::workbench
