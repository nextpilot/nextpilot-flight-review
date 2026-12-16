#include "platform/extensions/common/extensions.h"
#include "platform/actions/common/actions.h"
#include "platform/keybinding/common/keybindingsRegistry.h"
#include "base/browser/ui/actionbar/actionbar.h"

#include <QAction>
#include <QApplication>
#include <QKeySequence>
#include <QStringList>

#include <cstdio>

#include "doctest_compat.h"

/*
 * MenuId / MenuRegistry / ActionBar 验收（工作台模式，不依赖业务模块）
 *   - MenuId 值域固定：menubar/<pageId>、view/title、viewContainer/title、view/item/context
 *   - MenuRegistry 静态登记菜单项：同 menu 同 id 先到者为准，按 owner 整批撤销
 *   - onDidChangeMenu 只在目标菜单变化时回调
 *   - ActionBar 有状态容器（对位 actionbar.ts）：push/getAction/hasAction/pull/clear/dispose +
 *     willRun/didRun 事件；文本/勾选/快捷键/数据/触发生效，update 就地改，index 插入
 */

using nextpilot::plotscope::base::ActionBar;
using nextpilot::plotscope::base::ActionsOrientation;
using nextpilot::plotscope::base::IAction;
using nextpilot::plotscope::base::IActionBarOptions;
using nextpilot::plotscope::base::IActionOptions;
using nextpilot::plotscope::base::KeyCode;
using nextpilot::plotscope::base::prepareActions;
using nextpilot::plotscope::base::Separator;
using nextpilot::plotscope::workbench::Action2;
using nextpilot::plotscope::workbench::IAction2Options;
using nextpilot::plotscope::workbench::IMenuItem;
using nextpilot::plotscope::workbench::MenuId;
using nextpilot::plotscope::workbench::MenuRegistry;
using nextpilot::plotscope::workbench::registerAction2;
using nextpilot::plotscope::workbench::RibbonActionMenuItem;
using nextpilot::plotscope::workbench::RibbonMenuItem;

TEST_CASE("test actions")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    // MenuId 值域
    OK(MenuId::menubar(QStringLiteral("plot")) == QStringLiteral("menubar/plot"), "menubar/<pageId> 形态");
    OK(MenuId::viewTitle() == QStringLiteral("view/title"), "view/title");
    OK(MenuId::viewContainerTitle() == QStringLiteral("viewContainer/title"), "viewContainer/title");
    OK(MenuId::viewItemContext() == QStringLiteral("view/item/context"), "view/item/context");
    OK(MenuId::commandPalette() == QStringLiteral("CommandPalette"), "MenuId.CommandPalette（贡献点菜单）");

    // MenuRegistry：静态登记（appendMenuItem）+ 去重 + 卸载撤销 + 变更回调
    {
        MenuRegistry registry;
        const QString menu = MenuId::menubar(QStringLiteral("plot"));
        registry.appendMenuItem(menu,
                                RibbonMenuItem{QStringLiteral("ap.plot.pitch"), QStringLiteral("ribbon.group.plot"),
                                               QString(), QVariant(), 0, QStringLiteral("p1")});
        registry.appendMenuItem(menu,
                                RibbonMenuItem{QStringLiteral("ap.plot.roll"), QStringLiteral("ribbon.group.plot"),
                                               QString(), QVariant(), 1, QStringLiteral("p1")});
        registry.appendMenuItem(menu,
                                RibbonMenuItem{QStringLiteral("ap.plot.pitch"), QStringLiteral("ribbon.group.plot"),
                                               QString(), QVariant(), 2, QStringLiteral("p2")});
        OK(registry.getMenuItems(menu).size() == 2, "同 menu 同 id 只出第一条");
        OK(registry.getMenuItems(menu).at(0).command == QStringLiteral("ap.plot.pitch"), "先到者为准");

        int calls = 0;
        (void)registry.onDidChangeMenu([&calls, menu](const MenuRegistry::MenuRegistryChangeEvent &event) {
            if (event.has(menu))
                ++calls;
        });
        registry.appendMenuItem(menu,
                                RibbonMenuItem{QStringLiteral("ap.data.open"), QStringLiteral("ribbon.group.data"),
                                               QString(), QVariant(), 3, QStringLiteral("p2")});
        OK(calls == 1, "目标 menu 变更触发回调");
        registry.appendMenuItem(MenuId::viewTitle(), RibbonMenuItem{QStringLiteral("x"), QString(), QString(),
                                                                    QVariant(), 0, QStringLiteral("p1")});
        OK(calls == 1, "非目标 menu 变更不触发");

        OK(registry.removeMenuItems(menu, QStringLiteral("p2")) == 1, "按 owner 撤销");
        OK(registry.getMenuItems(menu).size() == 2, "撤销后剩 p1 两条");

        // VSCode IMenuItem.group：同一菜单内的分组字段，原样登记。
        registry.appendMenuItem(menu, RibbonMenuItem{QStringLiteral("grp.plot"), QStringLiteral("ribbon.group.plot"),
                                                     QString(), QVariant(), 4, QStringLiteral("p1")});
        OK(registry.getMenuItems(menu).last().group == QStringLiteral("ribbon.group.plot"), "group 原样登记");
    }

    // 基准 IMenuItem 契约 vs Ribbon 扩展：基类名只承载基准字段，扩展自成派生类（用户裁定）。
    {
        RibbonMenuItem item(QStringLiteral("cmd.id"), QStringLiteral("nav"), QStringLiteral("cond"), QVariant(7), 3,
                            QStringLiteral("owner"), QStringLiteral("标题"), QStringLiteral("icon"),
                            QStringLiteral("action"), true, true, QStringLiteral("gallery"));
        item.alt = QStringLiteral("cmd.alt");
        item.isHiddenByDefault = true;
        item.submenuHost = QStringLiteral("host.id");
        item.submenuLabel = QStringLiteral("菜单文案");
        const IMenuItem &asBase = item; // 向上转型：基类即基准契约面
        OK(asBase.command == QStringLiteral("cmd.id") && asBase.alt == QStringLiteral("cmd.alt") &&
               asBase.when == QStringLiteral("cond") && asBase.group == QStringLiteral("nav") && asBase.order == 3 &&
               asBase.isHiddenByDefault,
           "IMenuItem 基类字段=基准契约(command/alt/when/group/order/isHiddenByDefault)");
        OK(item.value.toInt() == 7 && item.owner == QStringLiteral("owner") && item.label == QStringLiteral("标题") &&
               item.icon == QStringLiteral("icon") && item.actionId == QStringLiteral("action") && item.checkable &&
               item.large && item.galleryGroup == QStringLiteral("gallery") &&
               item.submenuHost == QStringLiteral("host.id") && item.submenuLabel == QStringLiteral("菜单文案"),
           "RibbonMenuItem 派生字段=Ribbon 扩展(value/owner/label/icon/actionId/checkable/large/galleryGroup/"
           "submenuHost/submenuLabel)");
    }

    // ActionBar（有状态容器，对位 actionbar.ts:67）：push/getAction/hasAction/pull/clear/dispose
    // + 字段生效/触发/就地更新 + willRun/didRun 事件
    {
        IAction item;
        item.id = QStringLiteral("ap.test");
        item.label = QStringLiteral("测试");
        item.checked = true;
        item.shortcut = QStringLiteral("Ctrl+T");
        int fired = 0;
        int willRuns = 0;
        int didRuns = 0;
        item.run = [&fired]() { ++fired; };

        ActionBar bar; // 无宿主：QAction parent = bar，dispose 统一销毁
        QAction *action = bar.push(item);
        OK(action != nullptr && bar.count() == 1 && !bar.isEmpty(), "push 登记一个视图项");
        OK(bar.getAction(0) == action && bar.hasAction(QStringLiteral("ap.test")), "getAction/hasAction=基准账本");
        OK(bar.getAction(1) == nullptr, "越界 getAction 返回空");
        QObject::connect(&bar, &ActionBar::willRun, [&willRuns](QAction *) { ++willRuns; });
        QObject::connect(&bar, &ActionBar::didRun, [&didRuns](QAction *) { ++didRuns; });
        OK(action->text() == QStringLiteral("测试"), "文本生效");
        OK(action->isCheckable(), "勾选态生效");
        OK(action->shortcut() == QKeySequence(QStringLiteral("Ctrl+T")), "快捷键生效");
        OK(action->data().toString() == QStringLiteral("ap.test"), "action id 生效");
        action->trigger();
        OK(fired == 1, "触发回调生效");
        OK(willRuns == 1 && didRuns == 1, "willRun/didRun 事件按序各发一次");

        item.label = QStringLiteral("改名");
        item.checked = false;
        ActionBar::update(action, item);
        OK(action->text() == QStringLiteral("改名"), "就地更新文本");
        OK(action->isCheckable() && !action->isChecked(), "checked=false 即可勾选且未勾选（基准 boolean）");
        item.checked = std::nullopt;
        ActionBar::update(action, item);
        OK(!action->isCheckable(), "checked=undefined 即不可勾选（基准 undefined）");

        // 批量 push + index 插入（对位 push(ReadonlyArray<IAction>, options.index)）
        IAction second;
        second.id = QStringLiteral("ap.second");
        second.label = QStringLiteral("第二");
        IActionOptions atHead;
        atHead.index = 0;
        QAction *head = bar.push(second, atHead);
        OK(bar.getAction(0) == head && bar.getAction(1) == action, "index=0 插入到头部");

        bar.pull(0);
        OK(bar.count() == 1 && bar.getAction(0) == action, "pull 移除指定视图项");
        bar.dispose();
        OK(bar.isEmpty(), "dispose 清空账本（幂等）");
    }

    // registerAction2（对位 vs/platform/actions/common/actions.ts:821-874）：
    // 一个 descriptor 拆成命令 handler + 元数据 + 菜单项 + 键位规则四处登记；run 收到 accessor；
    // dispose 整批撤销。用基准语义跑一遍验证地基可用。
    {
        using namespace nextpilot::plotscope;
        commands::CommandsRegistry commands;
        MenuRegistry menus;
        commands::KeybindingsRegistry keybindings;

        int accessorSeen = 0;
        struct TestAction final : Action2
        {
            IAction2Options d;
            int *seen;
            const IAction2Options &descriptor() const override { return d; }
            QVariant run(const instantiation::ServicesAccessor &accessor, const QVariantMap &) override
            {
                if (accessor.get(instantiation::ServiceIdentifier<void>{"probe"}) == nullptr)
                    ++*seen; // accessor 可用（lookup 缺省返回空，但对象本身的 get 可调）
                return QVariant(42);
            }
        } action;
        action.d.id = QStringLiteral("test.action2");
        action.d.title = QStringLiteral("测试动作2");
        action.d.category = QStringLiteral("测试");
        action.d.icon = QStringLiteral("gear");
        action.d.shortcut = QStringLiteral("Ctrl+2");
        action.d.f1 = true; // 对位基准 opts.f1：命令贡献到 MenuId.CommandPalette
        action.seen = &accessorSeen;
        RibbonActionMenuItem mi;
        mi.menuId = MenuId::menubar(QStringLiteral("test"));
        mi.group = QStringLiteral("group.a");
        action.d.menu.append(mi);

        base::IDisposable *reg = registerAction2(&action, commands, menus, keybindings);
        OK(reg != nullptr, "registerAction2 返回 disposable");
        OK(commands.hasHandler(QStringLiteral("test.action2")), "Action2 注册命令 handler");
        OK(commands.getCommandPresentation(QStringLiteral("test.action2")) != nullptr, "Action2 注册命令元数据");
        OK(menus.getMenuItems(mi.menuId).size() == 1, "Action2 登记菜单项");
        OK(menus.getMenuItems(mi.menuId).first().command == QStringLiteral("test.action2"), "菜单项指向命令 id");
        // f1 贡献点（对位基准 if(f1) appendMenuItem(MenuId.CommandPalette, ...)）：
        // 命令自动进命令面板贡献点，新增命令无需改面板数据源代码。
        OK(menus.getMenuItems(MenuId::commandPalette()).size() == 1, "f1 命令贡献到 MenuId.CommandPalette");
        OK(menus.getMenuItems(MenuId::commandPalette()).first().command == QStringLiteral("test.action2"),
           "命令面板贡献点项指向命令 id");
        OK(keybindings.sequenceFor(QStringLiteral("test.action2")) == QStringLiteral("Ctrl+2"),
           "Action2 注册键位规则（对位 registerKeybindingRule）");

        const QVariant out = commands.executeById(QStringLiteral("test.action2"), {});
        OK(out.isValid() && out.toInt() == 42, "Action2 命令可执行且 run 结果回传");
        OK(accessorSeen == 1, "Action2 run 收到可用 accessor");

        // 重名保护（对位基准 if (getCommand(id)) throw）：同 id 再注册应被拒。
        OK(registerAction2(&action, commands, menus, keybindings) == nullptr, "重复 id 注册被拒（重名保护）");

        reg->dispose();
        OK(!commands.hasHandler(QStringLiteral("test.action2")), "dispose 撤销命令 handler");
        OK(commands.getCommandPresentation(QStringLiteral("test.action2")) == nullptr, "dispose 撤销元数据");
        OK(menus.getMenuItems(mi.menuId).isEmpty(), "dispose 撤销菜单项");
        OK(menus.getMenuItems(MenuId::commandPalette()).isEmpty(), "dispose 撤销命令面板贡献点项");
        OK(keybindings.sequenceFor(QStringLiteral("test.action2")).isEmpty(), "dispose 撤销键位规则");
        delete reg;
    }

    // 对位 actionbar.ts:626 prepareActions：去首尾分隔条目 + 压缩连续分隔条目。
    SUBCASE("prepareActions 去首尾分隔与压缩连续分隔")
    {
        auto item = [](const QString &id) {
            IAction a;
            a.id = id;
            a.label = id;
            return a;
        };
        const IAction sep = Separator();

        const QList<IAction> dirty{sep, item(QStringLiteral("a")), sep, sep, item(QStringLiteral("b")), sep};
        const QList<IAction> cleaned = prepareActions(dirty);
        OK(cleaned.size() == 3, "首尾分隔被去掉、连续分隔压成一条");
        OK(cleaned.at(0).id == QStringLiteral("a") && cleaned.at(1).id == Separator::ID() &&
               cleaned.at(2).id == QStringLiteral("b"),
           "结果顺序为 a / 分隔 / b");

        OK(prepareActions({}).isEmpty(), "空列表原样返回");
        OK(prepareActions({sep, sep}).isEmpty(), "全部分隔条目时返回空列表");

        // 对位 actionbar.ts:43 IActionBarOptions 默认值（:117 / :118-121）。
        const IActionBarOptions defaults;
        OK(defaults.orientation == ActionsOrientation::HORIZONTAL, "orientation 默认 HORIZONTAL");
        OK(defaults.triggerKeys.keys.size() == 2 && defaults.triggerKeys.keys.at(0) == KeyCode::Enter &&
               defaults.triggerKeys.keys.at(1) == KeyCode::Space,
           "triggerKeys 默认 Enter / Space");
        OK(!defaults.triggerKeys.keyDown, "triggerKeys.keyDown 默认 false");
    }
}
