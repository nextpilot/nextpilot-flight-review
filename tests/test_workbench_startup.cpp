// Workbench::startup 最小验收：组合根在 minimal 内，入口不再手工装配。
// 只链 minimal 目标，不碰任何 product/contrib 业务。

#include "platform/dialogs/common/dialogs.h"
#include "platform/environment/common/environment.h"
#include "platform/notification/common/notification.h"
#include "platform/telemetry/common/telemetry.h"
#include "platform/workspace/common/workspace.h"
#include "workbench.h"
#include "workbench/browser/editor.h"
#include "workbench/browser/layout.h"
#include "product.h"
#include "platform/instantiation/common/instantiationService.h"
#include "platform/storage/common/storage.h"
#include "workbench/services/statusbar/browser/statusbar.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "workbench/services/views/common/viewsService.h"
#include "workbench/services/extensions/common/extensions.h"
#include "workbench/common/views.h"
#include "workbench/services/extensions/common/extensionDescriptionRegistry.h"
#include "platform/configuration/common/configuration.h"
#include "platform/actions/common/actions.h"

#include <QApplication>
#include <QPointer>

#include <cstdio>
#include <cstdlib>
#include <type_traits>

#include "doctest_compat.h"

// 回归守卫：ADS 在 restoreState()/布局重建时 deleteLater() 整棵 area 树。
// lastArea() 缓存若用裸指针会悬垂，打开新 sidebar 视图时 qobject_cast 崩溃。
// 这里编译期锁定缓存值类型必须是 QPointer，防止有人改回裸指针。
static_assert(
    std::is_same<nextpilot::plotscope::workbench::Layout::AreaMap::value_type, QPointer<ads::CDockAreaWidget>>::value,
    "Layout::AreaMap must cache QPointer<CDockAreaWidget> to survive ADS layout rebuild");

TEST_CASE("test workbench startup")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static char _arg0[] = "workbench-startup-test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication qtApp(_argc, _argv);

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("startup-test");
    spec.displayName = QStringLiteral("Startup Test");
    spec.workspaceFolder = QStringLiteral("/tmp/ps-workspace-root");

    const QString kExtensionsRoot = QStringLiteral("/tmp/ps-extensions-root");
    nextpilot::plotscope::workbench::Workbench workbench(spec, QString(), kExtensionsRoot);
    workbench.startup();
    auto *window = &workbench;

    CHECK(window->windowTitle() == spec.displayName);
    CHECK(window->commandRegistry() != nullptr);
    CHECK(window->commandRegistry()->getCommands().size() > 0);
    CHECK(window->menuWidget() != nullptr);
    CHECK(window->services() != nullptr);
    CHECK(window->viewsService() != nullptr);
    CHECK(window->editorService() != nullptr);
    CHECK(window->viewProviderService()->provider(QStringLiteral("workbench.panel.output")) != nullptr);
    // W53-G：settings2 迁到 EditorPane 注册面，不再在 CustomTextEditorProvider 表。
    CHECK(nextpilot::plotscope::workbench::EditorPaneRegistry::instance().hasEditorPane(
        QStringLiteral("workbench.editor.settings2")));
    CHECK(window->editorResolver()->providerFor(QStringLiteral("workbench.editor.settings2")) == nullptr);
    // files 是标准内置 contribution：Activity Bar 有且只有 File Explorer 一个入口。
    CHECK(window->viewsService()->containersIn(QStringLiteral("activitybar")).size() == 1);
    // 壳视图声明：panel 一个容器、output/markers/repl 三个内置视图（对位 VSCode contrib）。
    CHECK(window->viewsRegistry()->containersOf(QStringLiteral("core.workbench")).size() == 1);
    CHECK(window->viewsRegistry()->viewsIn(QStringLiteral("workbench.panel")).size() == 3);
    CHECK(window->viewProviderService()->provider(QStringLiteral("workbench.panel.markers")) != nullptr);
    CHECK(window->viewProviderService()->provider(QStringLiteral("workbench.panel.repl")) != nullptr);
    // 壳 Ribbon：4 页；来自内置扩展 contributes，不是工作台硬编码。
    // 编辑页（Edit）对位基准 MenuId.MenubarEditMenu（menubar.contribution.ts:24-32）。
    const auto extensions = window->extensionService()->getExtensions();
    CHECK(nextpilot::plotscope::workbench::ribbonPagesOf(extensions).size() == 4);
    CHECK(nextpilot::plotscope::workbench::ribbonGroupsOf(extensions, QStringLiteral("ribbon.page.home")).size() == 1);
    CHECK(nextpilot::plotscope::workbench::ribbonGroupsOf(extensions, QStringLiteral("ribbon.page.file")).size() == 4);
    CHECK(nextpilot::plotscope::workbench::ribbonGroupsOf(extensions, QStringLiteral("ribbon.page.edit")).size() == 2);
    CHECK(nextpilot::plotscope::workbench::ribbonGroupsOf(extensions, QStringLiteral("ribbon.page.view")).size() == 4);
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::Extensions::ConfigurationService) !=
          nullptr);
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::Extensions::StatusbarService) != nullptr);
    // 组合根必须把五个 platform 服务注册到容器，且类型化取用成功。
    auto *workspace = window->services()->accessor().get(nextpilot::plotscope::workbench::Extensions::WorkspaceService);
    auto *environment =
        window->services()->accessor().get(nextpilot::plotscope::workbench::Extensions::EnvironmentService);
    CHECK(workspace != nullptr);
    CHECK(environment != nullptr);
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::Extensions::NotificationService) !=
          nullptr);
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::Extensions::DialogService) != nullptr);
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::Extensions::TelemetryService) != nullptr);
    // 消费端接线证据：入口注入的工作区/扩展目录真实流进服务，被消费方按同一份事实取用。
    CHECK(workspace->workspaceFolders() == QStringList{spec.workspaceFolder});
    CHECK(workspace->rootPath() == spec.workspaceFolder);
    CHECK(environment->extensionsDir() == kExtensionsRoot);

    QString commandError;
    const bool commandOk =
        window->invokeCommand(QStringLiteral("workbench.action.toggleLightDarkThemes"), &commandError);
    if (!commandOk)
        fprintf(stderr, "[FAIL] invokeCommand workbench.action.toggleLightDarkThemes: %s\n", qPrintable(commandError));
    CHECK(commandOk);

    // 阶段3（对位 VSCode 基准 Action2）：registerAction2 注册的命令 run(accessor) 经
    // accessor.get(LayoutService) 访问各 Part 显隐。执行它们验证 accessor provider 注入 +
    // LayoutService 注册 + run 全链路。三条动作分属基准 layoutActions.ts / panelActions.ts /
    // auxiliaryBarActions.ts，逐一验证。
    const QStringList layoutActions = {
        QStringLiteral("workbench.action.toggleSidebarVisibility"), // layoutActions.ts:343
        QStringLiteral("workbench.action.togglePanel"),             // panelActions.ts TogglePanelAction
        QStringLiteral("workbench.action.toggleAuxiliaryBar"),      // auxiliaryBarActions.ts ToggleAuxiliaryBarAction
    };
    for (const QString &actionId : layoutActions)
    {
        CHECK(window->commandRegistry()->hasHandler(actionId));
        QString actionError;
        const bool actionOk = window->invokeCommand(actionId, &actionError);
        if (!actionOk)
            fprintf(stderr, "[FAIL] Action2 %s: %s\n", qPrintable(actionId), qPrintable(actionError));
        CHECK(actionOk);
    }

    // 视图页「显示/隐藏辅助栏」的返回值必须等于真实状态变化：辅助栏还没有视图容器
    // （空壳）时显隐不会发生，命令不能"报已显示"，屏幕上却什么都没有。
    {
        const bool auxBefore = window->isVisible(nextpilot::plotscope::workbench::Parts::AuxiliaryBar);
        QString auxError;
        const QVariant auxResult = window->commandRegistry()->executeById(
            QStringLiteral("workbench.action.toggleAuxiliaryBar"), QVariantMap(), &auxError);
        if (!auxError.isEmpty())
            fprintf(stderr, "[FAIL] toggleAuxiliaryBar: %s\n", qPrintable(auxError));
        CHECK(auxError.isEmpty());
        CHECK(auxResult.isValid());
        const bool auxChanged = window->isVisible(nextpilot::plotscope::workbench::Parts::AuxiliaryBar) != auxBefore;
        if (auxResult.toBool() != auxChanged)
            fprintf(stderr, "[FAIL] toggleAuxiliaryBar 返回值与真实显隐不一致\n");
        CHECK(auxResult.toBool() == auxChanged);
    }

    // Ribbon 是 Command 背后 UI 的展示面：删掉旧 workbenchActions 的手工菜单项后，
    // 三条显隐动作仍须由各自 Action2 descriptor 经 MenuRegistry 挂进视图页面板组。
    auto *menus = &nextpilot::plotscope::workbench::menuRegistry();
    CHECK(menus != nullptr);
    if (menus)
    {
        const auto viewItems =
            menus->getMenuItems(nextpilot::plotscope::workbench::MenuId::menubar(QStringLiteral("ribbon.page.view")));
        for (const QString &actionId : layoutActions)
        {
            bool shown = false;
            for (const auto &item : viewItems)
                if (item.command == actionId && item.group == QStringLiteral("ribbon.group.view.panels"))
                    shown = true;
            if (!shown)
                fprintf(stderr, "[FAIL] Ribbon 视图页缺少命令展示项: %s\n", qPrintable(actionId));
            CHECK(shown);
        }

        // 视图开关（view.toggleDock.<viewId>，声明面动态生成）必须与区域显隐
        // （固定三条）分属不同组：混在一组时两边 order 都从 0 起递增，会撞号串行。
        bool mixed = false;
        for (const auto &item : viewItems)
            if (item.group == QStringLiteral("ribbon.group.view.panels") &&
                item.command.startsWith(QStringLiteral("view.toggleDock.")))
                mixed = true;
        if (mixed)
            fprintf(stderr, "[FAIL] view.toggleDock. 命令挂到了区域显隐组 ribbon.group.view.panels\n");
        CHECK(!mixed);

        // 编辑页（对位基准 MenuId.MenubarEditMenu）：6 条标准编辑命令须挂到可见 ribbon 页。
        // 这些命令的 handler 在 FileActionsContribution 注册，此前仅在 editorContext 右键菜单，
        // 现补到编辑页；断言命令 id 与组归属，防止挂到错误页面成为死按钮。
        const auto editItems =
            menus->getMenuItems(nextpilot::plotscope::workbench::MenuId::menubar(QStringLiteral("ribbon.page.edit")));
        const struct
        {
            const char *cmd;
            const char *group;
        } kEditEntries[] = {
            {"undo", "ribbon.group.edit.undo"},
            {"redo", "ribbon.group.edit.undo"},
            {"editor.action.clipboardCutAction", "ribbon.group.edit.clipboard"},
            {"editor.action.clipboardCopyAction", "ribbon.group.edit.clipboard"},
            {"editor.action.clipboardPasteAction", "ribbon.group.edit.clipboard"},
            {"editor.action.selectAll", "ribbon.group.edit.clipboard"},
        };
        for (const auto &entry : kEditEntries)
        {
            bool shown = false;
            for (const auto &item : editItems)
                if (item.command == QLatin1String(entry.cmd) && item.group == QLatin1String(entry.group))
                    shown = true;
            if (!shown)
                fprintf(stderr, "[FAIL] Ribbon 编辑页缺少命令展示项: %s\n", entry.cmd);
            CHECK(shown);
        }
    }

    fprintf(stdout, "[ok] Workbench::startup 命令层与部件就位\n");
}

// 首帧显示口径（对位 VSCode 打开窗口那一刻）：没有几何快照的首次启动整窗最大化。
// 判断只由 Workbench::showWindow 一处给出，入口不再自己 show()。
// （"有快照沿用上次"这一支靠脚本实测：把窗口缩到 1100×700 后退出，再起进程仍在原位、非最大化。）
TEST_CASE("test workbench first show is maximized")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static char _arg0[] = "workbench-show-window-test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication qtApp(_argc, _argv);

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("show-window-test");
    spec.displayName = QStringLiteral("Show Window Test");
    spec.workspaceFolder = QStringLiteral("/tmp/ps-show-window-root");
    const QString kExtensionsRoot = QStringLiteral("/tmp/ps-show-window-extensions");

    nextpilot::plotscope::workbench::Workbench workbench(spec, QString(), kExtensionsRoot);
    workbench.startup();
    // 制造"首次启动"现场：清掉历史几何快照（否则上次留下的快照会让本用例失真）。
    auto *state = workbench.services()->accessor().get(nextpilot::plotscope::workbench::Extensions::StorageService);
    REQUIRE(state != nullptr);
    state->remove(QStringLiteral("windowsState"), nextpilot::plotscope::storage::StorageScope::Application);
    state->flush();

    workbench.showWindow();
    CHECK(workbench.isMaximized());

    fprintf(stdout, "[ok] 首次启动最大化\n");
}
