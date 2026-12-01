#include "WorkbenchActions.h"

#include "commands/CommandsRegistry.h"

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

    // 诊断入口的容器绑定由 shellContributes 直接追加（ActivitySpec 不再携带 Ribbon 页）。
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
        {"ribbon.group.view.appearance", "ribbon.page.view"},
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
                 QStringLiteral("Ctrl+Tab"), QStringLiteral("!editor.multiTab"));
    declareShell(QStringLiteral("editor.close"), QStringLiteral("关闭当前编辑器"), QStringLiteral("视图"),
                 QStringLiteral("Ctrl+W"), QStringLiteral("editor.closable"));
    declareShell(QStringLiteral("preferences.keybindings"), QStringLiteral("快捷键设置"), QStringLiteral("设置"),
                 QString(), QString());
    declareShell(QStringLiteral("file.exportSettings"), QStringLiteral("导出设置"), QStringLiteral("文件"), QString(),
                 QString());

    // 工作台 Ribbon 动作：命令元数据只在这里声明一次；shell 命中的用 app.shell，
    // 由工作台统一挂路由，其余归骨架 owner。
    auto add = [&menus, &commands, &pageOf, &owner](const QString &id, const QString &label, const QString &group,
                                                    const QString &op, const QString &icon, const QString &shortcut,
                                                    int order, const QString &provider) {
        const QString pageId = pageOf(group);
        if (pageId.isEmpty())
            return;
        commands::CommandMetadata metadata;
        metadata.id = op;
        metadata.title = label;
        metadata.category = QStringLiteral("工作台");
        metadata.icon = icon;
        metadata.shortcut = shortcut;
        metadata.provider = provider;
        (void)commands.addCommandMetadata(metadata);
        workbench::IMenuItem item{op, group, QString(), QVariant(), order, owner};
        item.actionId = id; // 呈现侧 id 与命令 id 分离，避免共享命令被菜单去重
        menus.appendMenuItem(workbench::MenuId::menubar(pageId), item);
    };

    // 文件页 · 文件组：导入布局(1) / 设置(2)。打开文件等业务动作由业务扩展贡献。
    add(QStringLiteral("file.importLayout"), QStringLiteral("导入布局"), QStringLiteral("ribbon.group.file.document"),
        QStringLiteral("layout.import"), QStringLiteral("import"), QString(), 1, QStringLiteral("app.shell"));
    add(QStringLiteral("file.settings"), QStringLiteral("设置"), QStringLiteral("ribbon.group.file.document"),
        QStringLiteral("preferences.open"), QStringLiteral("settings"), QStringLiteral("Ctrl+,"), 2, owner);

    // 视图页 · 外观组：切换主题(0)
    add(QStringLiteral("app.action.toggleTheme"), QStringLiteral("切换主题"),
        QStringLiteral("ribbon.group.view.appearance"), QStringLiteral("theme.toggle"), QStringLiteral("theme_toggle"),
        QStringLiteral("Ctrl+T"), 0, owner);

    // 文件页 · 导出组：保存布局(0)。导出设置/导出数据由业务扩展贡献。
    add(QStringLiteral("file.saveLayout"), QStringLiteral("保存布局"), QStringLiteral("ribbon.group.file.export"),
        QStringLiteral("layout.save"), QStringLiteral("export"), QStringLiteral("Ctrl+S"), 0,
        QStringLiteral("app.shell"));

    // 文件页 · 截图组：截图(0)
    add(QStringLiteral("file.screenshot"), QStringLiteral("截图"), QStringLiteral("ribbon.group.file.screenshot"),
        QStringLiteral("file.screenshot"), QStringLiteral("screenshot"), QString(), 0, QStringLiteral("app.shell"));

    // 文件页 · 帮助组：关于(0)
    add(QStringLiteral("help.about"), QStringLiteral("关于"), QStringLiteral("ribbon.group.file.help"),
        QStringLiteral("help.about"), QStringLiteral("settings"), QString(), 0, QStringLiteral("app.shell"));
}

workbench::ContributesDoc shellContributes()
{
    workbench::ContributesDoc doc;
    doc.owner = QStringLiteral("app.skeleton");
    applyWorkbenchContributions(
        [&doc](const QString &id, const QString &label, int order) {
            workbench::RibbonPageDecl pageDecl;
            pageDecl.id = id;
            pageDecl.label = label;
            pageDecl.order = order;
            doc.ribbonPages.append(pageDecl);
        },
        [&doc](const QString &id, const QString &label, const QString &parent, int order) {
            workbench::RibbonGroupDecl groupDecl;
            groupDecl.id = id;
            groupDecl.label = label;
            groupDecl.pageId = parent;
            groupDecl.order = order;
            doc.ribbonGroups.append(groupDecl);
        },
        [&doc](const workbench::ActivitySpec &spec) {
            workbench::ContributedViewContainer container;
            container.id = spec.id;
            container.title = spec.label;
            container.area = QStringLiteral("activitybar");
            container.icon = spec.icon;
            container.order = spec.order;
            doc.viewContainers.append(container);
        });

    // 诊断入口（Activity Bar）：Ribbon 页绑定归容器描述，不属于入口最小面。
    workbench::ContributedViewContainer diagnostics;
    diagnostics.id = QStringLiteral("diagnostics");
    diagnostics.title = QStringLiteral("诊断");
    diagnostics.area = QStringLiteral("activitybar");
    diagnostics.icon = QStringLiteral("diagnostics");
    diagnostics.order = 3;
    diagnostics.ribbonPage = QStringLiteral("ribbon.page.view");
    diagnostics.owner = doc.owner;
    doc.viewContainers.append(diagnostics);
    return doc;
}
} // namespace nextpilot::plotscope::workbench
