// 右键菜单链路验收：
//   menuId.opaque / menuService.filtersAndOrders / contextMenu.rendersItems / contextMenu.explorerPlace
// 对位基准 platform/actions/common/{actions,menuService}.ts + platform/contextview/browser/{contextView,contextMenuService}.ts。

#include "platform/actions/common/actions.h"
#include "platform/actions/common/menuService.h" // actions::MenuService（基准 home）
#include "workbench/services/actions/common/menusExtensionPoint.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/contextview/browser/contextMenuService.h"
#include "platform/contextview/browser/contextView.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/contrib/files/browser/fileActions.contribution.h"

#include <QApplication>
#include <QToolButton>
#include <QVBoxLayout>

#include "doctest_compat.h"

using namespace nextpilot::plotscope::workbench;
namespace ci = nextpilot::plotscope::commands;
namespace base = nextpilot::plotscope::base;
using namespace nextpilot::plotscope::workbench::actions;

namespace {
QApplication &app()
{
    static char arg0[] = "test_context_menu";
    static char *argv[] = {arg0};
    static int argc = 1;
    // 堆分配且不析构：函数内 static 会把析构推迟到 exit()，那时 Qt 全局对象
    // 已先销毁，QApplication 析构会撞悬空子对象 SEGFAULT。进程退出由 OS 回收。
    static QApplication *instance = new QApplication(argc, argv);
    return *instance;
}
} // namespace

TEST_CASE("menuId.opaque: MenuId 不透明 id + place→MenuId 单表")
{
    (void)app();
    // 对位基准 actions.ts:114/121/128/141/174 的 new MenuId('...') 不透明值。
    CHECK(MenuId::editorContext() == QStringLiteral("EditorContext"));
    CHECK(MenuId::editorTitle() == QStringLiteral("EditorTitle"));
    CHECK(MenuId::editorTitleContext() == QStringLiteral("EditorTitleContext"));
    CHECK(MenuId::editorTitle() != MenuId::editorTitleContext()); // U2：两个菜单必须不同
    CHECK(MenuId::explorerContext() == QStringLiteral("ExplorerContext"));
    CHECK(MenuId::openEditorsContext() == QStringLiteral("OpenEditorsContext"));
    // 对位基准 menusExtensionPoint.ts:82/88/93/66 的 place→MenuId 单表。
    CHECK(menuIdForPlace(QStringLiteral("explorer/context")) == MenuId::explorerContext());
    CHECK(menuIdForPlace(QStringLiteral("editor/title")) == MenuId::editorTitle());
    CHECK(menuIdForPlace(QStringLiteral("editor/title/context")) == MenuId::editorTitleContext());
    CHECK(menuIdForPlace(QStringLiteral("editor/context")) == MenuId::editorContext());
    CHECK(menuIdForPlace(QStringLiteral("bogus/place")).isEmpty());
    CHECK(isKnownMenuPlace(QStringLiteral("explorer/context")));
    CHECK_FALSE(isKnownMenuPlace(QStringLiteral("bogus/place")));
}

TEST_CASE("menuService.filtersAndOrders: when 过滤 + compareMenuItems 排序")
{
    (void)app();
    auto &reg = menuRegistry();
    const QString mid = QStringLiteral("__test.menu.filter__");

    // 三个不同 group（基准 compareMenuItems 先按 group localeCompare），各带 order/title。
    RibbonMenuItem a(QStringLiteral("cmd.a"), QStringLiteral("z"), QStringLiteral(""), QVariant(), 2,
                     QStringLiteral("test"));
    a.label = QStringLiteral("A");
    RibbonMenuItem b(QStringLiteral("cmd.b"), QStringLiteral("a"), QStringLiteral("show == true"), QVariant(), 1,
                     QStringLiteral("test"));
    b.label = QStringLiteral("B");
    RibbonMenuItem c(QStringLiteral("cmd.c"), QStringLiteral("a"), QStringLiteral("show == false"), QVariant(), 0,
                     QStringLiteral("test"));
    c.label = QStringLiteral("C");
    auto d1 = reg.appendMenuItem(mid, a);
    auto d2 = reg.appendMenuItem(mid, b);
    auto d3 = reg.appendMenuItem(mid, c);

    ci::ContextKeyService ctx;
    ctx.set(ci::ContextKeyScope::Global, QStringLiteral("show"), true);
    // getMenuActions 对位基准 menuService.ts:39，contextMenuService.ts:91 从 menuId 取菜单项的入口。
    MenuService svc;
    const auto actions = svc.getMenuActions(mid, &ctx);

    // when=false 的 C 不出现；group 'a' < 'z'，故 B 在 A 前。
    REQUIRE(actions.size() == 2);
    CHECK(actions[0].id == QStringLiteral("cmd.b"));
    CHECK(actions[1].id == QStringLiteral("cmd.a"));
}

TEST_CASE("contextMenu.rendersItems: getActions 两项 → ContextView 两项，点击首项 run 1 次")
{
    (void)app();
    int fired = 0;
    struct Delegate final : IContextMenuDelegate
    {
        int *fired;
        QRect getAnchor() const override { return QRect(10, 10, 1, 1); }
        std::vector<base::IAction> getActions() const override
        {
            base::IAction x;

            x.id = QStringLiteral("cmd.x");
            x.label = QStringLiteral("X");
            x.run = [this]() { ++(*fired); };
            base::IAction y;
            y.id = QStringLiteral("cmd.y");
            y.label = QStringLiteral("Y");
            return {x, y};
        }
    } delegate;
    delegate.fired = &fired;

    // 对位基准 ContextMenuHandler.render：ActionBar 渲染 delegate.getActions() 为视图项。
    const auto actions = delegate.getActions();
    ContextViewHandler view;
    view.render(actions, base::AnchorAlignment::LEFT);
    CHECK(view.actionCount() == 2);

    // 触发首项视图按钮（对位点击 → IAction.run）。
    const auto toolButtons = view.findChildren<QToolButton *>();
    REQUIRE(toolButtons.size() == 2);
    toolButtons.first()->click();
    CHECK(fired == 1);
}

TEST_CASE("contextMenu.explorerPlace: explorer/context 声明在 when 满足时可见")
{
    (void)app();
    auto &reg = menuRegistry();
    const QString mid = MenuId::explorerContext();
    RibbonMenuItem item(QStringLiteral("explorer.openWith"), QStringLiteral("navigation"),
                        QStringLiteral("available == true"), QVariant(), 20, QStringLiteral("test"));
    item.label = QStringLiteral("Open With...");
    auto d = reg.appendMenuItem(mid, item);

    ci::ContextKeyService ctx;
    MenuService svc;
    ctx.set(ci::ContextKeyScope::View, QStringLiteral("available"), true);
    auto visible = svc.getMenuActions(mid, &ctx);
    REQUIRE(visible.size() == 1);
    CHECK(visible.first().id == QStringLiteral("explorer.openWith"));
    CHECK(visible.first().label == QStringLiteral("Open With..."));

    ctx.set(ci::ContextKeyScope::View, QStringLiteral("available"), false);
    auto hidden = svc.getMenuActions(mid, &ctx);
    CHECK(hidden.size() == 0);

    // 编辑器页签右键（同一 menuId delegate 通道）：editor/title/context → EditorTitleContext，
    // 声明按 when 过滤出项，条目来自 editor/title/context。
    const QString editorMid = menuIdForPlace(QStringLiteral("editor/title/context"));
    CHECK(editorMid == MenuId::editorTitleContext());
    RibbonMenuItem reopen(QStringLiteral("workbench.action.reopenWithEditor"), QStringLiteral("navigation"),
                          QStringLiteral("activeEditor == true"), QVariant(), 10, QStringLiteral("test"));
    reopen.label = QStringLiteral("Reopen Editor With...");
    auto dr = reg.appendMenuItem(editorMid, reopen);
    ci::ContextKeyService editorCtx;
    editorCtx.set(ci::ContextKeyScope::View, QStringLiteral("activeEditor"), true);
    auto editorVisible = svc.getMenuActions(editorMid, &editorCtx);
    REQUIRE(editorVisible.size() == 1);
    CHECK(editorVisible.first().id == QStringLiteral("workbench.action.reopenWithEditor"));
    editorCtx.set(ci::ContextKeyScope::View, QStringLiteral("activeEditor"), false);
    CHECK(svc.getMenuActions(editorMid, &editorCtx).isEmpty());
}

TEST_CASE("contextMenu.explorerFullMenu: explorer/context 完整菜单项（对位 fileActions.contribution.ts）")
{
    (void)app();
    // 清理前序用例在同一 menuId 上以 "test" owner 注册的残留（appendMenuItem 按 actionId 去重，
    // 残留的 explorer.openWith 会让本用例的贡献注册被"先到者为准"丢弃）。
    menuRegistry().removeMenuItems(MenuId::explorerContext(), QStringLiteral("test"));
    menuRegistry().removeMenuItems(MenuId::editorTitleContext(), QStringLiteral("test"));
    // 构造 contribution 触发基准菜单项注册（默认 accessor → editor/dialog 服务空，不影响注册）。
    const nextpilot::plotscope::instantiation::ServicesAccessor accessor;
    files::FileActionsContribution contribution(accessor);

    ci::ContextKeyService ctx;
    // 全键打开：右键一个普通可写文件（非 root、非文件夹、可写、有编辑器）。
    ctx.set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceFocused"), QStringLiteral("/work/a.csv"));
    ctx.set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceIsFolder"), false);
    ctx.set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceIsRoot"), false);
    ctx.set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceReadonly"), false);
    ctx.set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceMoveableToTrash"), true);
    ctx.set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceAvailableEditorIds"), true);
    ctx.set(ci::ContextKeyScope::View, QStringLiteral("resourceSelectedForCompare"), QStringLiteral("/work/b.csv"));

    MenuService svc;
    const auto items = svc.getMenuActions(MenuId::explorerContext(), &ctx);
    // 对位基准 498-690：文件右键可见 8 项（New File/Folder 需文件夹故不出现；
    // 3_compare 组的"比较/选择以比较"不出现——diff 编辑器未实现，禁空壳）。
    REQUIRE(items.size() >= 8);

    // 逐项核对基准命令 id 都在（顺序按 group localeCompare + order）。
    QStringList ids;
    for (const auto &a : items)
        ids << a.id;
    CHECK(ids.contains(QStringLiteral("explorer.openToSide")));  // fileConstants.ts:11
    CHECK(ids.contains(QStringLiteral("explorer.openWith")));    // fileConstants.ts:12
    CHECK(!ids.contains(QStringLiteral("compareFiles")));        // fileConstants.ts:16
    CHECK(!ids.contains(QStringLiteral("selectForCompare")));    // fileConstants.ts:13
    CHECK(ids.contains(QStringLiteral("filesExplorer.cut")));    // :102
    CHECK(ids.contains(QStringLiteral("filesExplorer.copy")));   // :111
    CHECK(ids.contains(QStringLiteral("copyFilePath")));         // fileConstants.ts:18
    CHECK(ids.contains(QStringLiteral("copyRelativeFilePath"))); // fileConstants.ts:19
    CHECK(ids.contains(QStringLiteral("renameFile")));           // :54
    CHECK(ids.contains(QStringLiteral("moveFileToTrash")));      // :66

    // navigation 组（openToSide/openWith）按基准排在最前。
    CHECK(items.first().group == QStringLiteral("navigation"));

    // editor/title/context：Save / Save As 基准项可见（对位 fileActions.contribution.ts:182-183）。
    ci::ContextKeyService editorCtx;
    editorCtx.set(ci::ContextKeyScope::View, QStringLiteral("activeEditorAvailableEditorIds"), true);
    // 页签右键的 when 键：给足编辑器数与"非末页"，让 Close Others / Close to the Right 都显示。
    editorCtx.set(ci::ContextKeyScope::View, QStringLiteral("editorGroupEditorsCount"), 3);
    editorCtx.set(ci::ContextKeyScope::View, QStringLiteral("activeEditorLastInGroup"), false);
    const auto editorItems = svc.getMenuActions(MenuId::editorTitleContext(), &editorCtx);
    // 对位 editor.contribution.ts:421-430：关闭类 5 项 + Reopen + 本仓的 Save/SaveAs。
    REQUIRE(editorItems.size() >= 8);
    QStringList editorIds;
    for (const auto &a : editorItems)
        editorIds << a.id;
    CHECK(editorIds.contains(QStringLiteral("workbench.action.closeActiveEditor")));      // Close
    CHECK(editorIds.contains(QStringLiteral("workbench.action.closeOtherEditors")));      // Close Others
    CHECK(editorIds.contains(QStringLiteral("workbench.action.closeEditorsToTheRight"))); // Close to the Right
    CHECK(editorIds.contains(QStringLiteral("workbench.action.closeUnmodifiedEditors"))); // Close Saved
    CHECK(editorIds.contains(QStringLiteral("workbench.action.closeEditorsInGroup")));    // Close All
    // 组序：1_close < 1_open < 2_save，Close 排在最前。
    CHECK(editorItems.first().id == QStringLiteral("workbench.action.closeActiveEditor"));

    // menuPlaces：editor/title/context 的 Reopen Editor With...（对位 editor.contribution.ts:426）
    // group 1_open / order 10 / when activeEditorAvailableEditorIds。
    const actions::MenuItemAction *reopen = nullptr;
    for (const auto &a : editorItems)
        if (a.id == QStringLiteral("workbench.action.reopenWithEditor"))
            reopen = &a;
    REQUIRE(reopen != nullptr);
    CHECK(reopen->group == QStringLiteral("1_open"));
    CHECK(reopen->order == 10);

    // when 不满足时重开项不出现（issue 目标：无候选不可用）。
    ci::ContextKeyService noCandidatesCtx;
    noCandidatesCtx.set(ci::ContextKeyScope::View, QStringLiteral("activeEditorAvailableEditorIds"), false);
    const auto noReopen = svc.getMenuActions(MenuId::editorTitleContext(), &noCandidatesCtx);
    for (const auto &a : noReopen)
        CHECK(a.id != QStringLiteral("workbench.action.reopenWithEditor"));
}

TEST_CASE("contextMenu.editorContextFullMenu: 编辑区右键完整菜单（对位 clipboard.ts / editorExtensions.ts）")
{
    (void)app();
    menuRegistry().removeMenuItems(MenuId::editorContext(), QStringLiteral("test"));
    menuRegistry().removeMenuItems(MenuId::editorContext(), QStringLiteral("core.workbench.files"));
    const nextpilot::plotscope::instantiation::ServicesAccessor accessor;
    files::FileActionsContribution contribution(accessor);

    ci::ContextKeyService ctx;
    ctx.set(ci::ContextKeyScope::View, QStringLiteral("editorWritable"), true);
    MenuService svc;
    const auto items = svc.getMenuActions(MenuId::editorContext(), &ctx);

    // 对位 clipboard.ts:42/79/119 + editorExtensions.ts:703 + EditorAction 撤销/重做。
    REQUIRE(items.size() == 6);
    QStringList ids;
    for (const auto &a : items)
        ids << a.id;
    CHECK(ids.contains(QStringLiteral("undo")));
    CHECK(ids.contains(QStringLiteral("redo")));
    CHECK(ids.contains(QStringLiteral("editor.action.clipboardCutAction")));
    CHECK(ids.contains(QStringLiteral("editor.action.clipboardCopyAction")));
    CHECK(ids.contains(QStringLiteral("editor.action.clipboardPasteAction")));
    CHECK(ids.contains(QStringLiteral("editor.action.selectAll")));
    // 9_cutcopypaste 组居中；undo 组（1_undo）排最前（localeCompare '1_' < '9_'）。
    CHECK(items.first().group == QStringLiteral("1_undo"));
}

TEST_CASE(
    "contextMenu.submenuContract: SubmenuAction 契约递归展开（对位 actions.ts:31/79/642 + menuService.ts:199-224）")
{
    (void)app();
    const QString parentMenu = QStringLiteral("test/submenu/parent");
    const QString childMenu = QStringLiteral("test/submenu/child");
    const QString grandMenu = QStringLiteral("test/submenu/grand");

    // 清理上一用例残留。
    menuRegistry().removeMenuItems(parentMenu, QStringLiteral("test"));
    menuRegistry().removeMenuItems(childMenu, QStringLiteral("test"));
    menuRegistry().removeMenuItems(grandMenu, QStringLiteral("test"));

    // 三层：parent 下有一个 submenu(child) 项 + 一个普通项；child 下有 submenu(grand) + 普通项。
    auto dGrand = menuRegistry().appendMenuItem(
        grandMenu, RibbonMenuItem(QStringLiteral("cmd.grand"), QStringLiteral("1_x"), QString(), QVariant(), 0,
                                  QStringLiteral("test"), QStringLiteral("孙项")));
    ISubmenuItem childSub;
    childSub.title = QStringLiteral("孙菜单");
    childSub.submenu = grandMenu;
    childSub.group = QStringLiteral("2_sub");
    auto dChildSub = menuRegistry().appendMenuItem(childMenu, childSub);
    auto dChild = menuRegistry().appendMenuItem(
        childMenu, RibbonMenuItem(QStringLiteral("cmd.child"), QStringLiteral("1_x"), QString(), QVariant(), 0,
                                  QStringLiteral("test"), QStringLiteral("子项")));
    ISubmenuItem parentSub;
    parentSub.title = QStringLiteral("子菜单");
    parentSub.submenu = childMenu;
    parentSub.group = QStringLiteral("2_sub");
    auto dParentSub = menuRegistry().appendMenuItem(parentMenu, parentSub);
    auto dParent = menuRegistry().appendMenuItem(
        parentMenu, RibbonMenuItem(QStringLiteral("cmd.parent"), QStringLiteral("1_x"), QString(), QVariant(), 0,
                                   QStringLiteral("test"), QStringLiteral("父项")));

    ci::ContextKeyService ctx;
    MenuService svc;
    const auto items = svc.getMenuActions(parentMenu, &ctx);

    // 2 个顶层项：普通项 + submenu 项。
    REQUIRE(items.size() == 2);
    const MenuItemAction *subItem = nullptr;
    for (const auto &a : items)
        if (!a.actions.isEmpty())
            subItem = &a;
    REQUIRE(subItem != nullptr);
    CHECK(subItem->label == QStringLiteral("子菜单"));

    // 递归第一层：child 有普通项 + submenu(grand) 项。
    REQUIRE(subItem->actions.size() == 2);
    const MenuItemAction *grandItem = nullptr;
    for (const auto &a : subItem->actions)
        if (!a.actions.isEmpty())
            grandItem = &a;
    REQUIRE(grandItem != nullptr);
    // 递归第二层：grand 有 1 个普通项（三层嵌套成立）。
    REQUIRE(grandItem->actions.size() == 1);
    CHECK(grandItem->actions.first().id == QStringLiteral("cmd.grand"));
}

TEST_CASE("contextMenu.submenuRenders: submenu 渲染为可展开项（对位 menuEntryActionViewItem.ts:392/669）")
{
    (void)app();
    // base::SubmenuAction 判别（对位 instanceof SubmenuAction）。
    std::vector<base::IAction> children;
    base::IAction leaf;
    leaf.id = QStringLiteral("cmd.leaf");
    leaf.label = QStringLiteral("叶项");
    children.push_back(leaf);
    base::SubmenuAction sub(QStringLiteral("submenuitem.x"), QStringLiteral("展开菜单"), children);
    CHECK(base::isSubmenuAction(sub));
    CHECK_FALSE(base::isSubmenuAction(leaf));
    REQUIRE(static_cast<bool>(sub.actions));
    CHECK(sub.actions->size() == 1);

    // ContextViewHandler 渲染 submenu 项：actionCount 仍是项数（submenu 自身算 1 项）。
    std::vector<base::IAction> actions;
    actions.push_back(sub);
    actions.push_back(leaf);
    ContextViewHandler view;
    view.render(actions, base::AnchorAlignment::LEFT);
    CHECK(view.actionCount() == 2);
}

// ---- ：菜单弹出位置收敛（对位 VSCode base/common/layout.ts:layout2d）----
// 纯几何测试，不依赖真桌面。锚点为全局矩形；screenAvailable 为屏幕可视区。
TEST_CASE("contextMenu.layoutInScreen: 锚点贴右缘→菜单翻到左侧（最大化 ⋮ 出屏）")
{
    (void)app();
    const QRect screen(0, 0, 1024, 768);
    const QSize menu(200, 300);
    // ⋮ 按钮在屏幕右缘：锚点 x=1003（1px 宽点锚），y=24（页签栏高度）。
    const QRect anchor(1003, 24, 1, 22);

    const MenuLayoutResult r = layoutMenuInScreen(anchor, menu, screen, base::AnchorAlignment::LEFT);

    // 向左翻：菜单右缘贴锚点右缘（锚点 x=1003 宽 1 → 右缘 1004）→ x = 1004 - 200 = 804，
    // 必须完整落在屏幕内。（对位 layout2d 的 Align 模式，翻转右对齐到锚点右缘。）
    CHECK(r.flippedHorizontally);
    CHECK_FALSE(r.flippedVertically);
    CHECK(r.topLeft.x() == 804);
    CHECK(r.topLeft.x() >= screen.left());
    CHECK(r.topLeft.x() + menu.width() <= screen.right());
    // Y 向下展开：上缘贴锚点下缘 = 24+22 = 46。
    CHECK(r.topLeft.y() == 46);
}

TEST_CASE("contextMenu.layoutInScreen: 锚点居中且空间充足→不翻转，原位向下展开")
{
    (void)app();
    const QRect screen(0, 0, 1024, 768);
    const QSize menu(200, 300);
    const QRect anchor(300, 100, 1, 22);

    const MenuLayoutResult r = layoutMenuInScreen(anchor, menu, screen, base::AnchorAlignment::LEFT);

    CHECK_FALSE(r.flippedHorizontally);
    CHECK_FALSE(r.flippedVertically);
    CHECK(r.topLeft.x() == 300);
    CHECK(r.topLeft.y() == 122);
}

TEST_CASE("contextMenu.layoutInScreen: 锚点贴底→菜单翻到锚点上方（对位 layout2d 垂直 flip）")
{
    (void)app();
    const QRect screen(0, 0, 1024, 768);
    const QSize menu(200, 300);
    // 锚点在屏幕底部：向下 300 会越界 → 翻到上方。
    const QRect anchor(300, 700, 1, 22);

    const MenuLayoutResult r = layoutMenuInScreen(anchor, menu, screen, base::AnchorAlignment::LEFT);

    CHECK_FALSE(r.flippedHorizontally);
    CHECK(r.flippedVertically);
    // 翻到上方：菜单下缘贴锚点上缘 → y = 700 - 300 = 400。
    CHECK(r.topLeft.y() == 400);
    CHECK(r.topLeft.y() >= screen.top());
    CHECK(r.topLeft.y() + menu.height() <= screen.bottom());
}

TEST_CASE("contextMenu.layoutInScreen: RIGHT 对齐贴左缘→翻到右侧")
{
    (void)app();
    const QRect screen(0, 0, 1024, 768);
    const QSize menu(200, 300);
    // RIGHT 对齐期望菜单右缘贴锚点右缘、向左展开；锚点贴左缘→左侧空间不够→翻到右侧。
    const QRect anchor(10, 100, 1, 22);

    const MenuLayoutResult r = layoutMenuInScreen(anchor, menu, screen, base::AnchorAlignment::RIGHT);

    CHECK(r.flippedHorizontally);
    CHECK(r.topLeft.x() == 10); // 翻到锚点右缘向右展开
    CHECK(r.topLeft.x() >= screen.left());
    CHECK(r.topLeft.x() + menu.width() <= screen.right());
}

TEST_CASE("contextMenu.layoutInScreen: 菜单比可视区还大→夹到可视区起点，不越界")
{
    (void)app();
    const QRect screen(0, 0, 1024, 768);
    const QSize menu(2000, 2000); // 比屏幕还大
    const QRect anchor(900, 700, 1, 22);

    const MenuLayoutResult r = layoutMenuInScreen(anchor, menu, screen, base::AnchorAlignment::LEFT);

    // 两向都放不下：夹到可视区左上角（left/top = 0），起点不越界。
    CHECK(r.topLeft.x() >= screen.left());
    CHECK(r.topLeft.y() >= screen.top());
}

TEST_CASE("contextMenu.layoutInScreen: 多显示器——锚点所在屏非主屏时用该屏可视区")
{
    (void)app();
    // 副屏在 x=-1920（主屏左侧），可视区 [-1920,-1]x[0,1080]。
    const QRect screen(-1920, 0, 1920, 1080);
    const QSize menu(200, 300);
    const QRect anchor(-50, 100, 1, 22); // 副屏右缘附近

    const MenuLayoutResult r = layoutMenuInScreen(anchor, menu, screen, base::AnchorAlignment::LEFT);

    // 贴副屏右缘 → 向左翻，结果落在副屏可视区内（x 为负但 >= -1920）。
    CHECK(r.flippedHorizontally);
    CHECK(r.topLeft.x() >= screen.left());
    CHECK(r.topLeft.x() + menu.width() <= screen.right());
}

TEST_CASE("contextMenu.showAtIntegrates: showAt 贴右缘锚点→菜单实际 geometry 落在屏幕内（集成）")
{
    auto &a = app();
    (void)a;
    QScreen *screen = QGuiApplication::primaryScreen();
    REQUIRE(screen != nullptr);
    const QRect avail = screen->availableGeometry();

    std::vector<base::IAction> actions;
    base::IAction item;
    item.id = QStringLiteral("cmd.integ");
    item.label = QStringLiteral("集成项");
    actions.push_back(item);

    ContextViewHandler view;
    view.render(actions, base::AnchorAlignment::LEFT);
    // 锚点贴屏幕右缘（即便 offscreen 也有 primaryScreen 几何），菜单必然向右放不下。
    const QRect anchor(avail.right() - 2, avail.top() + 40, 1, 22);
    view.showAt(anchor);

    const QRect g = view.geometry();
    CHECK(g.left() >= avail.left());
    CHECK(g.right() <= avail.right());
    CHECK(g.top() >= avail.top());
    // 贴右缘锚点应触发水平翻转：菜单右缘靠锚点左侧，而非从锚点向右溢出。
    CHECK(g.right() <= anchor.left() + 1);
}
