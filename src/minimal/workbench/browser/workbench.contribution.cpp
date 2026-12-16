#include "workbench/browser/workbench.contribution.h"

#include "platform/commands/common/commands.h"

#include "platform/actions/common/actions.h"
#include "platform/extensions/common/extensions.h"
#include "workbench/common/contributions.h"

namespace nextpilot::plotscope::workbench {

namespace {

// 声明清单的唯一事实源：页/组/活动栏入口都经同一组回调落 contributes 数据面。
template <typename PageFn, typename GroupFn, typename ActivityFn>
void applyWorkbenchContributions(PageFn page, GroupFn group, ActivityFn activity)
{
    // 声明者统一是 "app.skeleton"：它们不属于任何可卸载的模块或扩展包。
    const QString owner = QStringLiteral("app.skeleton");

    // --- 工作台级页面 ---
    // 开始页（order 0）：产品级聚合落地页，暂由工作台声明；等出现独立 home 模块再迁。
    // 边界：这里只给**容器**，页内具体业务条目仍由各模块贡献（如 DataModule 把
    // 打开/最近挂到 home.data 组），工作台不预置业务动作。
    page(QStringLiteral("ribbon.page.home"), QStringLiteral("开始"), 0);
    group(QStringLiteral("ribbon.group.home.data"), QStringLiteral("常用"), QStringLiteral("ribbon.page.home"), 0);

    // 文件页（order 1）：文件 / 导出 / 截图 / 帮助四组。
    page(QStringLiteral("ribbon.page.file"), QStringLiteral("文件"), 1);
    group(QStringLiteral("ribbon.group.file.document"), QStringLiteral("文件"), QStringLiteral("ribbon.page.file"), 0);
    group(QStringLiteral("ribbon.group.file.export"), QStringLiteral("导出"), QStringLiteral("ribbon.page.file"), 1);
    group(QStringLiteral("ribbon.group.file.screenshot"), QStringLiteral("截图"), QStringLiteral("ribbon.page.file"),
          2);
    group(QStringLiteral("ribbon.group.file.help"), QStringLiteral("帮助"), QStringLiteral("ribbon.page.file"), 3);

    // 编辑页（order 2）：对位基准 MenuId.MenubarEditMenu（menubar.contribution.ts:24-32）。
    // 撤销/重做/剪切/复制/粘贴/全选命令已在 FileActionsContribution 注册真实 handler，
    // 这里只把这些命令按基准分组挂到可见 ribbon 页（此前仅在 editorContext 右键菜单）。
    page(QStringLiteral("ribbon.page.edit"), QStringLiteral("编辑"), 2);
    group(QStringLiteral("ribbon.group.edit.undo"), QStringLiteral("撤销"), QStringLiteral("ribbon.page.edit"), 0);
    group(QStringLiteral("ribbon.group.edit.clipboard"), QStringLiteral("剪贴板"), QStringLiteral("ribbon.page.edit"),
          1);

    // 视图页（order 8）：区域显隐 + 面板视图开关 + 外观 + 编辑器。
    // 两类别混在一组会撞 order：区域开关（toggleSidebar/Panel/AuxiliaryBar）是固定
    // 三条，视图开关按 IViewsService 声明动态生成，故各占一组。
    page(QStringLiteral("ribbon.page.view"), QStringLiteral("视图"), 8);
    group(QStringLiteral("ribbon.group.view.panels"), QStringLiteral("面板"), QStringLiteral("ribbon.page.view"), 0);
    group(QStringLiteral("ribbon.group.view.views"), QStringLiteral("面板视图"), QStringLiteral("ribbon.page.view"), 1);
    group(QStringLiteral("ribbon.group.view.appearance"), QStringLiteral("外观"), QStringLiteral("ribbon.page.view"),
          2);
    group(QStringLiteral("ribbon.group.view.editor"), QStringLiteral("编辑器"), QStringLiteral("ribbon.page.view"), 3);

    // Problems 只挂底部 panel；Activity Bar 不再追加诊断容器。
}

} // namespace

void registerWorkbenchActions(workbench::MenuRegistry &menus, commands::CommandsRegistry &commands)
{
    // 组 → 页映射：与上方 applyWorkbenchContributions 声明同源。
    static const struct
    {
        const char *group;
        const char *page;
    } kGroupPage[] = {
        {"ribbon.group.file.document", "ribbon.page.file"},   {"ribbon.group.file.export", "ribbon.page.file"},
        {"ribbon.group.file.screenshot", "ribbon.page.file"}, {"ribbon.group.file.help", "ribbon.page.file"},
        {"ribbon.group.view.panels", "ribbon.page.view"},     {"ribbon.group.view.views", "ribbon.page.view"},
        {"ribbon.group.view.appearance", "ribbon.page.view"}, {"ribbon.group.view.editor", "ribbon.page.view"},
        {"ribbon.group.home.data", "ribbon.page.home"},       {"ribbon.group.edit.undo", "ribbon.page.edit"},
        {"ribbon.group.edit.clipboard", "ribbon.page.edit"},
    };
    auto pageOf = [](const QString &group) -> QString {
        for (const auto &entry : kGroupPage)
            if (QLatin1String(entry.group) == group)
                return QString::fromLatin1(entry.page);
        return {};
    };

    const QString owner = QStringLiteral("app.skeleton");

    // Ribbon 读取侧从 MenuRegistry 取页/组；这里用与 contributes 相同的声明源
    // 注册，避免两处清单漂移。
    applyWorkbenchContributions(
        [&menus, &owner](const QString &id, const QString &label, int order) {
            // RibbonMenu 存裸页 id：BrowserTitlebarPart 读取时再拼 menubar/<pageId>。
            menus.registerMenu(id, label, order, owner);
        },
        [&menus, &owner](const QString &id, const QString &label, const QString &parent, int order) {
            // 组读取侧按裸页 id 查（BrowserTitlebarPart::ribbonGroupsOf），与菜单项
            // 的 menubar/<pageId> 键不同。
            menus.registerMenuGroup(parent, id, label, order, owner);
        },
        [](const auto &) {});

    // shell UI 命令的声明面（VSCode 口径：命令先声明、handler 后挂）。
    // 这里只登记元数据；实现仍由工作台按 id 路由到既有 UI 动作。
    auto declareShell = [&commands, &menus, &owner](const QString &id, const QString &title, const QString &category,
                                                    const QString &shortcut, const QString &when) {
        commands::CommandPresentation metadata;
        metadata.id = id;
        metadata.title = title;
        metadata.category = category;
        metadata.shortcut = shortcut;
        metadata.when = when;
        metadata.provider = QStringLiteral("app.shell");
        (void)commands.addCommandPresentation(metadata);
        // 对位基准：内置命令显式贡献到 MenuId.CommandPalette（等价 registerAction2 f1），
        // 命令面板从该贡献点收集，新增命令无需改命令面板文件。
        (void)menus.appendMenuItem(MenuId::commandPalette(), RibbonMenuItem(id, QString(), when, QVariant(), 0, owner));
    };
    declareShell(QStringLiteral("workbench.action.showCommands"), QStringLiteral("命令面板"), QStringLiteral("视图"),
                 QStringLiteral("Ctrl+Shift+P"), QString());
    // 对位基准 workbench.action.quickOpen 的 title "Go to File..."（Ctrl+P 即按文件名搜工作区文件）。
    declareShell(QStringLiteral("workbench.action.quickOpen"), QStringLiteral("转到文件"), QStringLiteral("导航"),
                 QStringLiteral("Ctrl+P"), QString());
    // 通知中心开合：bell 的 command 按可见性在两者间切换（对位基准
    // vs/workbench/browser/parts/notifications/notificationsStatus.ts:90 与
    // notificationsCommands.ts:28-29 的 SHOW/HIDE_NOTIFICATIONS_CENTER）。
    declareShell(QStringLiteral("notifications.showList"), QStringLiteral("显示通知"), QStringLiteral("视图"),
                 QString(), QString());
    declareShell(QStringLiteral("notifications.hideList"), QStringLiteral("隐藏通知"), QStringLiteral("视图"),
                 QString(), QString());
    // 对位基准 notificationsCommands.ts:47 TOGGLE_DO_NOT_DISTURB_MODE（通知中心工具栏免打扰开关，U5）。
    declareShell(QStringLiteral("notifications.toggleDoNotDisturbMode"), QStringLiteral("切换免打扰模式"),
                 QStringLiteral("视图"), QString(), QString());
    // 状态栏编辑器项的点击命令（对位 vs/workbench/browser/parts/editor/editorStatus.ts /
    // vs/workbench/contrib/accessibility/browser/accessibilityStatus.ts）：
    // 点击 Ln/Col→转到行、缩进→缩进 picker、编码→编码 picker、EOL→行尾 picker、
    // 语言→语言模式 picker、屏幕阅读器项→重新弹出通知。全部由 runShellAction 路由到 quickInput。
    declareShell(QStringLiteral("workbench.action.gotoLine"), QStringLiteral("转到行/列"), QStringLiteral("导航"),
                 QStringLiteral("Ctrl+G"), QString());
    // 对位 GotoSymbolAction（gotoSymbolQuickAccess.ts）：Ctrl+Shift+O 打开 "@" 前缀，
    // 候选来自 IOutlineModelService（文档符号），与 gotoLine 共用同一面板。
    declareShell(QStringLiteral("workbench.action.gotoSymbol"), QStringLiteral("转到编辑器中的符号"),
                 QStringLiteral("导航"), QStringLiteral("Ctrl+Shift+O"), QString());
    declareShell(QStringLiteral("changeEditorIndentation"), QStringLiteral("选择缩进"), QStringLiteral("编辑器"),
                 QString(), QString());
    declareShell(QStringLiteral("workbench.action.editor.changeEncoding"), QStringLiteral("更改文件编码"),
                 QStringLiteral("编辑器"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.editor.changeEOL"), QStringLiteral("更改行结束符序列"),
                 QStringLiteral("编辑器"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.editor.changeLanguageMode"), QStringLiteral("更改语言模式"),
                 QStringLiteral("编辑器"), QStringLiteral("Ctrl+K M"), QString());
    declareShell(QStringLiteral("showEditorScreenReaderNotification"), QStringLiteral("屏幕阅读器优化通知"),
                 QStringLiteral("编辑器"), QString(), QString());
    // 打开文件（对位 VSCode workbench.action.files.openFile / Ctrl+O，fileCommands.ts）：
    // 命令层经 IFileDialogService.pickFileAndOpen 弹原生对话框，openFilesHandler 落地到编辑器。
    declareShell(QStringLiteral("workbench.action.files.openFile"), QStringLiteral("打开文件"), QStringLiteral("文件"),
                 QStringLiteral("Ctrl+O"), QString());
    // 保存当前聚焦编辑器（对位 VSCode workbench.action.files.save / fileCommands.ts）：
    // 命令层取 activeEditor，经 IEditorService.save 转发到 EditorInput.save（保存归输入，不是 provider）。
    // when 为空：基准 save 键位不挂 editorTextFocus（焦点在侧栏/绘图画布时照样保存活动编辑器）。
    declareShell(QStringLiteral("workbench.action.files.save"), QStringLiteral("保存"), QStringLiteral("文件"),
                 QStringLiteral("Ctrl+S"), QString());
    // 重新打开编辑器（对位 VSCode `workbench.action.reopenWithEditor`，editorCommands.ts:935-1010）：
    // 候选由 OpenWithEditorPicker（QuickPick）提供，选完当场切换、默认不改关联
    // when 对位 ActiveEditorAvailableEditorIdsContext。
    declareShell(QStringLiteral("workbench.action.reopenWithEditor"), QStringLiteral("重新打开编辑器..."),
                 QStringLiteral("视图"), QString(), QStringLiteral("activeEditorAvailableEditorIds == true"));
    // 另存为（对位 VSCode SAVE_FILE_AS_COMMAND_ID / Ctrl+Shift+S）：命令层取 activeEditor，
    // QFileDialog 取目标后经 IEditorService.saveAs 返回新资源身份的输入并替换（对位 fileCommands.ts）。
    declareShell(QStringLiteral("workbench.action.files.saveAs"), QStringLiteral("另存为"), QStringLiteral("文件"),
                 QStringLiteral("Ctrl+Shift+S"), QString());
    // 全部保存（对位 VSCode workbench.action.files.saveAll / IEditorService.saveAll）。
    declareShell(QStringLiteral("workbench.action.files.saveAll"), QStringLiteral("全部保存"), QStringLiteral("文件"),
                 QStringLiteral("Ctrl+K S"), QStringLiteral(""));
    // 阶段3：view.toggleSideBar/auxZone/Panel 三条已迁到 VSCode Action2
    // （workbench.action.toggleSidebarVisibility/toggleAuxiliaryBar/togglePanel，
    // 声明+菜单+handler 归 layoutActions/panelActions/auxiliaryBarActions），此处不再重复声明。
    declareShell(QStringLiteral("workbench.action.nextEditor"), QStringLiteral("下一个编辑器"), QStringLiteral("导航"),
                 QStringLiteral("Ctrl+Tab"), QStringLiteral("editor.multiTab"));
    // 对位基准 editorActions.ts:1467/1502/1539/1694 的编辑器导航命令。
    declareShell(QStringLiteral("workbench.action.navigateBack"), QStringLiteral("后退"), QStringLiteral("导航"),
                 QStringLiteral("Alt+Left"), QStringLiteral("editorIsOpen"));
    declareShell(QStringLiteral("workbench.action.navigateForward"), QStringLiteral("前进"), QStringLiteral("导航"),
                 QStringLiteral("Alt+Right"), QStringLiteral("editorIsOpen"));
    // 对位基准 NavigatePreviousAction（editorActions.ts:1537）：id 沿用 navigateLast，title 为 Go Previous。
    declareShell(QStringLiteral("workbench.action.navigateLast"), QStringLiteral("转到上一个"), QStringLiteral("导航"),
                 QString(), QStringLiteral("editorIsOpen"));
    declareShell(QStringLiteral("workbench.action.reopenClosedEditor"), QStringLiteral("重新打开关闭的编辑器"),
                 QStringLiteral("导航"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.closeActiveEditor"), QStringLiteral("关闭当前编辑器"),
                 QStringLiteral("视图"), QStringLiteral("Ctrl+W"), QStringLiteral("editor.closable"));
    // 批量关闭（对位基准 editorCommands.ts:55-62 的四个命令 id）：由页签右键
    // EditorTitleContext 菜单消费。本仓只关激活组，与基准 closeEditorsInGroup 同义；
    // closeUnmodifiedEditors 仅关非脏页签。菜单项的 when/precondition 见 fileActions.contribution。
    declareShell(QStringLiteral("workbench.action.closeOtherEditors"), QStringLiteral("关闭其他编辑器"),
                 QStringLiteral("视图"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.closeEditorsToTheRight"), QStringLiteral("关闭右侧编辑器"),
                 QStringLiteral("视图"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.closeUnmodifiedEditors"), QStringLiteral("关闭已保存的编辑器"),
                 QStringLiteral("视图"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.closeEditorsInGroup"), QStringLiteral("关闭组内所有编辑器"),
                 QStringLiteral("视图"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.splitEditor"), QStringLiteral("拆分编辑器组"), QStringLiteral("视图"),
                 QStringLiteral("Ctrl+\\"), QString());
    // 对位 VSCode layoutActions.ts CustomizeLayoutAction（标题栏布局图标点击）。
    // 对位基准 workbenchActions.ts toggleFullScreen（hostService 层，F11）。
    declareShell(QStringLiteral("workbench.action.toggleFullScreen"), QStringLiteral("切换全屏"),
                 QStringLiteral("视图"), QStringLiteral("F11"), QString());
    // 对位基准 layoutActions.ts：toggleZenMode（Zen Mode）、MoveSidebarLeft/RightAction、
    // alignQuickInputTop/Center。alignPanel* / toggleCenteredLayout 本仓 ADS 承载见 PR 差异记录。
    declareShell(QStringLiteral("workbench.action.toggleZenMode"), QStringLiteral("切换 Zen 模式"),
                 QStringLiteral("视图"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.moveSideBarLeft"), QStringLiteral("主侧栏移到左侧"),
                 QStringLiteral("视图"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.moveSideBarRight"), QStringLiteral("主侧栏移到右侧"),
                 QStringLiteral("视图"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.alignQuickInputTop"), QStringLiteral("快速输入置于顶部"),
                 QStringLiteral("视图"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.alignQuickInputCenter"), QStringLiteral("快速输入垂直居中"),
                 QStringLiteral("视图"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.customizeLayout"), QStringLiteral("自定义布局..."),
                 QStringLiteral("视图"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.openGlobalKeybindings"), QStringLiteral("快捷键设置"),
                 QStringLiteral("设置"), QString(), QString());
    declareShell(QStringLiteral("workbench.action.openSettings"), QStringLiteral("打开设置"), QStringLiteral("首选项"),
                 QStringLiteral("Ctrl+,"), QString());
    declareShell(QStringLiteral("file.exportSettings"), QStringLiteral("导出设置"), QStringLiteral("文件"), QString(),
                 QString());
    // 对位 VSCode markers.contribution.ts Markers.MARKER_SHOW_PANEL_ID
    // （workbench.actions.view.toggleProblems）：打开并聚焦 Problems 视图。
    // status.problems 状态栏项点击走此命令（F16）。
    declareShell(QStringLiteral("workbench.actions.view.toggleProblems"), QStringLiteral("显示问题"),
                 QStringLiteral("视图"), QString(), QString());

    // 工作台 Ribbon 动作：命令元数据只在这里声明一次；shell 命中的用 app.shell，
    // 由工作台统一挂路由，其余归骨架 owner。
    auto add = [&menus, &commands, &pageOf, &owner](const QString &id, const QString &label, const QString &group,
                                                    const QString &op, const QString &icon, const QString &shortcut,
                                                    int order, const QString &provider, bool large = false,
                                                    const QString &submenuLabel = QString()) {
        const QString pageId = pageOf(group);
        if (pageId.isEmpty())
            return;
        if (!commands.getCommandPresentation(op))
        {
            commands::CommandPresentation metadata;
            metadata.id = op;
            metadata.title = label;
            metadata.category = QStringLiteral("工作台");
            metadata.icon = icon;
            metadata.shortcut = shortcut;
            metadata.provider = provider;
            (void)commands.addCommandPresentation(metadata);
        }
        // 基准 IMenuItem 字段（command/group/when/order）+ Ribbon 扩展（owner/actionId/icon/large）。
        // actionId 与命令 id 分离，避免共享命令被菜单去重；icon/large 为 Ribbon 呈现面。
        workbench::RibbonMenuItem item(op, group, QString(), QVariant(), order, owner, QString(), icon, id, false,
                                       large, QString(), QString(), false, QString(), submenuLabel);
        (void)menus.appendMenuItem(workbench::MenuId::menubar(pageId), item);
        // 对位基准：操作命令显式贡献到 MenuId.CommandPalette，命令面板按贡献点收集。
        (void)menus.appendMenuItem(workbench::MenuId::commandPalette(),
                                   workbench::RibbonMenuItem(op, QString(), QString(), QVariant(), 0, owner));
    };

    // 文件页 · 文件组：恢复已保存布局(1) / 设置(2)。打开文件等业务动作由业务扩展贡献。
    // "恢复"= 重放 storage 里上次落盘的布局（saveState/restoreState），不是从外部文件导入。
    add(QStringLiteral("file.restoreLayout"), QStringLiteral("恢复已保存的布局"),
        QStringLiteral("ribbon.group.file.document"), QStringLiteral("layout.restore"), QStringLiteral("history"),
        QString(), 1, QStringLiteral("app.shell"), true);
    add(QStringLiteral("file.settings"), QStringLiteral("设置"), QStringLiteral("ribbon.group.file.document"),
        QStringLiteral("workbench.action.openSettings"), QStringLiteral("settings"), QStringLiteral("Ctrl+,"), 2, owner,
        true);

    // 开始页 · 常用：把只存在于命令面板的导航入口抬到可见页签。
    add(QStringLiteral("home.palette"), QStringLiteral("命令面板"), QStringLiteral("ribbon.group.home.data"),
        QStringLiteral("workbench.action.showCommands"), QStringLiteral("search"), QStringLiteral("Ctrl+Shift+P"), 0,
        QStringLiteral("app.shell"));
    add(QStringLiteral("home.quickSwitch"), QStringLiteral("快速切换"), QStringLiteral("ribbon.group.home.data"),
        QStringLiteral("workbench.action.quickOpen"), QStringLiteral("history"), QStringLiteral("Ctrl+P"), 1,
        QStringLiteral("app.shell"));
    add(QStringLiteral("home.keybindings"), QStringLiteral("快捷键设置"), QStringLiteral("ribbon.group.home.data"),
        QStringLiteral("workbench.action.openGlobalKeybindings"), QStringLiteral("settings"), QString(), 2,
        QStringLiteral("app.shell"));

    // 编辑页 · 撤销组：undo/redo（命令与 handler 在 FileActionsContribution 注册，
    // 对位基准 editorExtensions.ts:360-380 的 EditorAction 默认组）。
    add(QStringLiteral("edit.undo"), QStringLiteral("撤销"), QStringLiteral("ribbon.group.edit.undo"),
        QStringLiteral("undo"), QStringLiteral("undo"), QStringLiteral("Ctrl+Z"), 0, owner, true);
    add(QStringLiteral("edit.redo"), QStringLiteral("重做"), QStringLiteral("ribbon.group.edit.undo"),
        QStringLiteral("redo"), QStringLiteral("redo"), QStringLiteral("Ctrl+Y"), 1, owner, true);

    // 编辑页 · 剪贴板组：剪切/复制/粘贴/全选（对位 clipboard.ts:27 / editorExtensions.ts:703）。
    add(QStringLiteral("edit.cut"), QStringLiteral("剪切"), QStringLiteral("ribbon.group.edit.clipboard"),
        QStringLiteral("editor.action.clipboardCutAction"), QStringLiteral("scissors"), QStringLiteral("Ctrl+X"), 0,
        owner);
    add(QStringLiteral("edit.copy"), QStringLiteral("复制"), QStringLiteral("ribbon.group.edit.clipboard"),
        QStringLiteral("editor.action.clipboardCopyAction"), QStringLiteral("copy"), QStringLiteral("Ctrl+C"), 1,
        owner);
    add(QStringLiteral("edit.paste"), QStringLiteral("粘贴"), QStringLiteral("ribbon.group.edit.clipboard"),
        QStringLiteral("editor.action.clipboardPasteAction"), QStringLiteral("paste"), QStringLiteral("Ctrl+V"), 2,
        owner);
    add(QStringLiteral("edit.selectAll"), QStringLiteral("全选"), QStringLiteral("ribbon.group.edit.clipboard"),
        QStringLiteral("editor.action.selectAll"), QStringLiteral("select-all"), QStringLiteral("Ctrl+A"), 3, owner);

    // 视图页 · 面板组：左栏/辅助栏/底部面板显隐的菜单项由各 Action2 descriptor
    // （layoutActions/panelActions/auxiliaryBarActions）经 registerAction2 挂入，此处不再重复登记。

    // 视图页 · 编辑器组：页签切换/关闭（原先只有快捷键）。
    add(QStringLiteral("view.editorNext"), QStringLiteral("下一个编辑器"), QStringLiteral("ribbon.group.view.editor"),
        QStringLiteral("workbench.action.nextEditor"), QStringLiteral("step_fwd"), QStringLiteral("Ctrl+Tab"), 0,
        QStringLiteral("app.shell"));
    add(QStringLiteral("view.editorClose"), QStringLiteral("关闭当前编辑器"),
        QStringLiteral("ribbon.group.view.editor"), QStringLiteral("workbench.action.closeActiveEditor"),
        QStringLiteral("close"), QStringLiteral("Ctrl+W"), 1, QStringLiteral("app.shell"));

    // 视图页 · 外观组：切换主题(0)
    add(QStringLiteral("app.action.toggleTheme"), QStringLiteral("切换主题"),
        QStringLiteral("ribbon.group.view.appearance"), QStringLiteral("workbench.action.toggleLightDarkThemes"),
        QStringLiteral("theme_toggle"), QStringLiteral("Ctrl+T"), 0, owner);

    // 文件页 · 导出组：保存布局(0)。导出设置/导出数据由业务扩展贡献。
    // Ctrl+S 已归 workbench.action.files.save（保存当前编辑器）；布局保存只留 ribbon 入口。
    add(QStringLiteral("file.saveLayout"), QStringLiteral("保存布局"), QStringLiteral("ribbon.group.file.export"),
        QStringLiteral("layout.save"), QStringLiteral("layout_save"), QString(), 0, QStringLiteral("app.shell"));
    add(QStringLiteral("file.exportSettingsAction"), QStringLiteral("导出设置"),
        QStringLiteral("ribbon.group.file.export"), QStringLiteral("file.exportSettings"), QStringLiteral("export_cfg"),
        QString(), 1, QStringLiteral("app.shell"));

    // 文件页 · 截图组：截图(0)——按钮受宽度限制用短名，下拉首项写完整说法「整个窗口」；
    // 同组下拉项「当前画布」由绘图贡献声明。
    add(QStringLiteral("file.screenshot"), QStringLiteral("截图"), QStringLiteral("ribbon.group.file.screenshot"),
        QStringLiteral("file.screenshot"), QStringLiteral("screenshot"), QString(), 0, QStringLiteral("app.shell"),
        false, QStringLiteral("整个窗口"));

    // 文件页 · 帮助组：关于(0)
    add(QStringLiteral("workbench.action.showAboutDialog"), QStringLiteral("关于"),
        QStringLiteral("ribbon.group.file.help"), QStringLiteral("workbench.action.showAboutDialog"),
        QStringLiteral("info"), QString(), 0, QStringLiteral("app.shell"));
}

workbench::IExtensionContributions shellContributes()
{
    workbench::IExtensionContributions doc;
    doc.owner = QStringLiteral("app.skeleton");
    applyWorkbenchContributions(
        [&doc](const QString &id, const QString &label, int order) {
            workbench::RibbonPageDescriptor pageDecl;
            pageDecl.id = id;
            pageDecl.label = label;
            pageDecl.order = order;
            doc.ribbonPages.append(pageDecl);
        },
        [&doc](const QString &id, const QString &label, const QString &parent, int order) {
            workbench::RibbonGroupDescriptor groupDecl;
            groupDecl.id = id;
            groupDecl.label = label;
            groupDecl.pageId = parent;
            groupDecl.order = order;
            doc.ribbonGroups.append(groupDecl);
        },
        [&doc](const workbench::ActivityItem &spec) {
            workbench::IViewContainer container;
            container.id = spec.id;
            container.title = spec.label;
            container.area = QStringLiteral("activitybar");
            container.icon = spec.icon;
            container.order = spec.order;
            doc.viewContainers.append(container);
        });

    // workbench.editorAssociations：对位基准同键设置（glob → editorId，"default" 表示内置）。
    // 写入口是 `Reopen Editor With...`；设置页可直接编辑这一项。
    {
        workbench::IConfigurationPropertySchema schema;
        schema.key = QStringLiteral("workbench.editorAssociations");
        schema.type = QStringLiteral("object");
        schema.scope = QStringLiteral("resource");
        schema.description = QStringLiteral("把 glob 模式关联到编辑器（\"default\" 表示内置编辑器）。");
        workbench::IConfigurationNode node;
        node.id = QStringLiteral("workbench.editorAssociations");
        node.title = QStringLiteral("编辑器关联");
        node.properties.append(schema);
        doc.configurations.append(node);
    }

    // 诊断/问题面板只保留在底部 panel；VSCode 的 Problems 不在 Activity Bar。
    return doc;
}
} // namespace nextpilot::plotscope::workbench
