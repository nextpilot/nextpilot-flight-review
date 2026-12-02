#include "WorkbenchActions.h"

#include "platform/commands/common/CommandsRegistry.h"

#include "platform/actions/common/MenuId.h"
#include "platform/actions/common/MenuRegistry.h"
#include "workbench/common/contributions/Contribution.h"
#include "workbench/common/contributions/ContributionParser.h"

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

    // 视图页（order 8）：面板开关 + 外观。
    page(QStringLiteral("ribbon.page.view"), QStringLiteral("视图"), 8);
    group(QStringLiteral("ribbon.group.view.panels"), QStringLiteral("面板"), QStringLiteral("ribbon.page.view"), 0);
    group(QStringLiteral("ribbon.group.view.appearance"), QStringLiteral("外观"), QStringLiteral("ribbon.page.view"),
          1);
    group(QStringLiteral("ribbon.group.view.editor"), QStringLiteral("编辑器"), QStringLiteral("ribbon.page.view"), 2);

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
        {"ribbon.group.view.panels", "ribbon.page.view"},     {"ribbon.group.view.appearance", "ribbon.page.view"},
        {"ribbon.group.view.editor", "ribbon.page.view"},     {"ribbon.group.home.data", "ribbon.page.home"},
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
            // MenuSpec 存裸页 id：TitlebarPart 读取时再拼 menubar/<pageId>。
            menus.registerMenu(id, label, order, owner);
        },
        [&menus, &owner](const QString &id, const QString &label, const QString &parent, int order) {
            // 组读取侧按裸页 id 查（TitlebarPart::ribbonGroupsOf），与菜单项
            // 的 menubar/<pageId> 键不同。
            menus.registerMenuGroup(parent, id, label, order, owner);
        },
        [](const auto &) {});

    // shell UI 命令的声明面（VSCode 口径：命令先声明、handler 后挂）。
    // 这里只登记元数据；实现仍由工作台按 id 路由到既有 UI 动作。
    auto declareShell = [&commands](const QString &id, const QString &title, const QString &category,
                                    const QString &shortcut, const QString &when) {
        commands::CommandMetadata metadata;
        metadata.id = id;
        metadata.title = title;
        metadata.category = category;
        metadata.shortcut = shortcut;
        metadata.when = when;
        metadata.provider = QStringLiteral("app.shell");
        (void)commands.addCommandMetadata(metadata);
    };
    declareShell(QStringLiteral("palette.show"), QStringLiteral("命令面板"), QStringLiteral("视图"),
                 QStringLiteral("Ctrl+Shift+P"), QString());
    declareShell(QStringLiteral("quick.switch"), QStringLiteral("快速切换"), QStringLiteral("导航"),
                 QStringLiteral("Ctrl+P"), QString());
    declareShell(QStringLiteral("view.toggleSideBar"), QStringLiteral("显示/隐藏左栏"), QStringLiteral("视图"),
                 QStringLiteral("Ctrl+B"), QString());
    declareShell(QStringLiteral("view.toggleAuxZone"), QStringLiteral("显示/隐藏辅助栏"), QStringLiteral("视图"),
                 QStringLiteral("Ctrl+Alt+B"), QString());
    declareShell(QStringLiteral("view.togglePanel"), QStringLiteral("显示/隐藏底部面板"), QStringLiteral("视图"),
                 QStringLiteral("Ctrl+J"), QString());
    declareShell(QStringLiteral("editor.next"), QStringLiteral("下一个编辑器"), QStringLiteral("导航"),
                 QStringLiteral("Ctrl+Tab"), QStringLiteral("editor.multiTab"));
    declareShell(QStringLiteral("editor.close"), QStringLiteral("关闭当前编辑器"), QStringLiteral("视图"),
                 QStringLiteral("Ctrl+W"), QStringLiteral("editor.closable"));
    declareShell(QStringLiteral("editor.split"), QStringLiteral("拆分编辑器组"), QStringLiteral("视图"),
                 QStringLiteral("Ctrl+\\"), QString());
    declareShell(QStringLiteral("preferences.keybindings"), QStringLiteral("快捷键设置"), QStringLiteral("设置"),
                 QString(), QString());
    declareShell(QStringLiteral("file.exportSettings"), QStringLiteral("导出设置"), QStringLiteral("文件"), QString(),
                 QString());

    // 工作台 Ribbon 动作：命令元数据只在这里声明一次；shell 命中的用 app.shell，
    // 由工作台统一挂路由，其余归骨架 owner。
    auto add = [&menus, &commands, &pageOf, &owner](const QString &id, const QString &label, const QString &group,
                                                    const QString &op, const QString &icon, const QString &shortcut,
                                                    int order, const QString &provider, bool large = false) {
        const QString pageId = pageOf(group);
        if (pageId.isEmpty())
            return;
        if (!commands.getCommandMetadata(op))
        {
            commands::CommandMetadata metadata;
            metadata.id = op;
            metadata.title = label;
            metadata.category = QStringLiteral("工作台");
            metadata.icon = icon;
            metadata.shortcut = shortcut;
            metadata.provider = provider;
            (void)commands.addCommandMetadata(metadata);
        }
        workbench::IMenuItem item{op, group, QString(), QVariant(), order, owner};
        item.actionId = id; // 呈现侧 id 与命令 id 分离，避免共享命令被菜单去重
        item.icon = icon;   // 显式图标优先，已有命令不依赖二次元数据覆盖
        item.large = large; // “设置”等文件页主入口也走大图标，不再缩成小按钮
        menus.appendMenuItem(workbench::MenuId::menubar(pageId), item);
    };

    // 文件页 · 文件组：恢复已保存布局(1) / 设置(2)。打开文件等业务动作由业务扩展贡献。
    // "恢复"= 重放 storage 里上次落盘的布局（saveState/restoreState），不是从外部文件导入。
    add(QStringLiteral("file.restoreLayout"), QStringLiteral("恢复已保存的布局"),
        QStringLiteral("ribbon.group.file.document"), QStringLiteral("layout.restore"), QStringLiteral("history"),
        QString(), 1, QStringLiteral("app.shell"), true);
    add(QStringLiteral("file.settings"), QStringLiteral("设置"), QStringLiteral("ribbon.group.file.document"),
        QStringLiteral("preferences.open"), QStringLiteral("settings"), QStringLiteral("Ctrl+,"), 2, owner, true);

    // 开始页 · 常用：把只存在于命令面板的导航入口抬到可见页签。
    add(QStringLiteral("home.palette"), QStringLiteral("命令面板"), QStringLiteral("ribbon.group.home.data"),
        QStringLiteral("palette.show"), QStringLiteral("search"), QStringLiteral("Ctrl+Shift+P"), 0,
        QStringLiteral("app.shell"));
    add(QStringLiteral("home.quickSwitch"), QStringLiteral("快速切换"), QStringLiteral("ribbon.group.home.data"),
        QStringLiteral("quick.switch"), QStringLiteral("history"), QStringLiteral("Ctrl+P"), 1,
        QStringLiteral("app.shell"));
    add(QStringLiteral("home.keybindings"), QStringLiteral("快捷键设置"), QStringLiteral("ribbon.group.home.data"),
        QStringLiteral("preferences.keybindings"), QStringLiteral("settings"), QString(), 2,
        QStringLiteral("app.shell"));

    // 视图页 · 面板组：左栏/辅助栏/底部面板显隐（原先只有快捷键）。
    add(QStringLiteral("view.sideBarAction"), QStringLiteral("显示/隐藏左栏"),
        QStringLiteral("ribbon.group.view.panels"), QStringLiteral("view.toggleSideBar"), QStringLiteral("view_panel"),
        QStringLiteral("Ctrl+B"), 0, QStringLiteral("app.shell"));
    add(QStringLiteral("view.auxZoneAction"), QStringLiteral("显示/隐藏辅助栏"),
        QStringLiteral("ribbon.group.view.panels"), QStringLiteral("view.toggleAuxZone"), QStringLiteral("panel"),
        QStringLiteral("Ctrl+Alt+B"), 1, QStringLiteral("app.shell"));
    add(QStringLiteral("view.panelAction"), QStringLiteral("显示/隐藏底部面板"),
        QStringLiteral("ribbon.group.view.panels"), QStringLiteral("view.togglePanel"), QStringLiteral("panel"),
        QStringLiteral("Ctrl+J"), 2, QStringLiteral("app.shell"));

    // 视图页 · 编辑器组：页签切换/关闭（原先只有快捷键）。
    add(QStringLiteral("view.editorNext"), QStringLiteral("下一个编辑器"), QStringLiteral("ribbon.group.view.editor"),
        QStringLiteral("editor.next"), QStringLiteral("step_fwd"), QStringLiteral("Ctrl+Tab"), 0,
        QStringLiteral("app.shell"));
    add(QStringLiteral("view.editorClose"), QStringLiteral("关闭当前编辑器"),
        QStringLiteral("ribbon.group.view.editor"), QStringLiteral("editor.close"), QStringLiteral("close"),
        QStringLiteral("Ctrl+W"), 1, QStringLiteral("app.shell"));

    // 视图页 · 外观组：切换主题(0)
    add(QStringLiteral("app.action.toggleTheme"), QStringLiteral("切换主题"),
        QStringLiteral("ribbon.group.view.appearance"), QStringLiteral("theme.toggle"), QStringLiteral("theme_toggle"),
        QStringLiteral("Ctrl+T"), 0, owner);

    // 文件页 · 导出组：保存布局(0)。导出设置/导出数据由业务扩展贡献。
    add(QStringLiteral("file.saveLayout"), QStringLiteral("保存布局"), QStringLiteral("ribbon.group.file.export"),
        QStringLiteral("layout.save"), QStringLiteral("export"), QStringLiteral("Ctrl+S"), 0,
        QStringLiteral("app.shell"));
    add(QStringLiteral("file.exportSettingsAction"), QStringLiteral("导出设置"),
        QStringLiteral("ribbon.group.file.export"), QStringLiteral("file.exportSettings"), QStringLiteral("export_cfg"),
        QString(), 1, QStringLiteral("app.shell"));

    // 文件页 · 截图组：截图(0)
    add(QStringLiteral("file.screenshot"), QStringLiteral("截图"), QStringLiteral("ribbon.group.file.screenshot"),
        QStringLiteral("file.screenshot"), QStringLiteral("screenshot"), QString(), 0, QStringLiteral("app.shell"));

    // 文件页 · 帮助组：关于(0)
    add(QStringLiteral("help.about"), QStringLiteral("关于"), QStringLiteral("ribbon.group.file.help"),
        QStringLiteral("help.about"), QStringLiteral("info"), QString(), 0, QStringLiteral("app.shell"));
}

workbench::ContributesDoc shellContributes()
{
    workbench::ContributesDoc doc;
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
            workbench::ContributedViewContainer container;
            container.id = spec.id;
            container.title = spec.label;
            container.area = QStringLiteral("activitybar");
            container.icon = spec.icon;
            container.order = spec.order;
            doc.viewContainers.append(container);
        });

    // 诊断/问题面板只保留在底部 panel；VSCode 的 Problems 不在 Activity Bar。
    return doc;
}
} // namespace nextpilot::plotscope::workbench
