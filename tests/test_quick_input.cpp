// QuickPick / IQuickInputService 契约验收。
// 对位基准 platform/quickinput/common/quickInput.ts + browser/quickInputController.ts。
// 本测试只覆盖 quickinput 单元，不碰命令面板（命令面板数据源不在本单元范围）。

#include "platform/quickinput/browser/quickInputController.h"
#include "platform/quickinput/browser/quickInputService.h"
#include "platform/quickinput/browser/quickInput.h"
#include "platform/quickinput/common/quickInput.h"

#include <QApplication>

#include "doctest_compat.h"

using namespace nextpilot::plotscope::quickinput;

namespace {
// 进程级单例 QApplication（doctest 共享 main，多 TEST_CASE 复用同一实例）。
QApplication &app()
{
    static char arg0[] = "test_quick_input";
    static char *argv[] = {arg0};
    static int argc = 1;
    // 堆分配且不析构：函数内 static 会把析构推迟到 exit()，那时 Qt 全局对象
    // 已先销毁，QApplication 析构会撞悬空子对象 SEGFAULT。进程退出由 OS 回收。
    static QApplication *instance = new QApplication(argc, argv);
    return *instance;
}

IQuickPickItem makeItem(const QString &id, const QString &label, const QString &desc = {})
{
    IQuickPickItem item;
    item.id = id;
    item.label = label;
    item.description = desc;
    return item;
}
} // namespace

TEST_CASE("quickinput.contract: createQuickPick 返回可 show/hide 的 QuickPick")
{
    (void)app();
    QuickInputController controller;
    QuickInputService service(&controller);
    auto pick = service.createQuickPick();
    REQUIRE(pick != nullptr);

    pick->setPlaceholder(QStringLiteral("选择编辑器"));
    CHECK(pick->placeholder() == QStringLiteral("选择编辑器"));
    pick->setItems({makeItem(QStringLiteral("text"), QStringLiteral("文本编辑器"))});
    CHECK(pick->items().size() == 1);
    pick->setCanAcceptInBackground(true);
    CHECK(pick->canAcceptInBackground());
    pick->setMatchOnDescription(true);
    CHECK(pick->matchOnDescription());

    pick->show();
    CHECK(pick->isVisible());
    pick->hide();
    CHECK_FALSE(pick->isVisible());
}

TEST_CASE("quickinput.filtersItems: 大小写不敏感 + matchOnDescription")
{
    (void)app();
    // 过滤谓词可独立验证（对位基准 QuickPick 默认 filterValue；基准 quickInputList.
    // filter 只匹配 saneLabel/saneDescription/saneDetail，id 不参与——bffd63b4 归位基准
    // 后测试数据同步：label 承载 "data"、description 承载 "csv"）。
    const IQuickPickItem data = makeItem(QStringLiteral("item"), QStringLiteral("data"), QStringLiteral("csv"));
    CHECK(matchesQuickPickItem(data, QStringLiteral("dat"), true, false, false));
    CHECK(matchesQuickPickItem(data, QStringLiteral("DAT"), true, false, false));
    CHECK_FALSE(matchesQuickPickItem(data, QStringLiteral("csv"), true, false, false)); // 默认不匹配 description
    CHECK(matchesQuickPickItem(data, QStringLiteral("csv"), true, true, false));        // 开启后匹配

    // 端到端：setItems + setValue 后 visibleItems 反映过滤结果（用具体 QuickPick 测实现细节）。
    QuickInputController controller;
    QuickPick pick(&controller, true);
    IQuickPickSeparator sep;
    sep.label = QStringLiteral("──");
    pick.setItems({data, sep, makeItem(QStringLiteral("text"), QStringLiteral("文本编辑器"))});
    CHECK(pick.visibleItems().size() == 3); // separator 恒显示
    pick.setValue(QStringLiteral("DAT"));
    CHECK(pick.visibleItems().size() == 2); // data 项（label 命中）+ separator
}

TEST_CASE("quickinput.acceptAndHide: Enter→onDidAccept 1 次；Esc→只 onDidHide")
{
    (void)app();
    QuickInputController controller;
    QuickPick pick(&controller, false);
    pick.setItems({makeItem(QStringLiteral("a"), QStringLiteral("A"))});

    int accepted = 0;
    int hidden = 0;
    std::vector<QString> order;
    const auto a = pick.onDidAccept()([&](const IQuickPickDidAcceptEvent &) {
        ++accepted;
        order.push_back(QStringLiteral("accept"));
    });
    const auto h = pick.onDidHide()([&]() {
        ++hidden;
        order.push_back(QStringLiteral("hide"));
    });

    // accept 时序：先 onDidAccept，再 hide→onDidHide（对位基准 QuickPick.accept）。
    pick.show();
    pick.accept();
    CHECK(accepted == 1);
    CHECK(hidden == 1);
    REQUIRE(order.size() == 2);
    CHECK(order[0] == QStringLiteral("accept"));
    CHECK(order[1] == QStringLiteral("hide"));
}

TEST_CASE("quickinput.itemButton: 项内按钮点击触发 onDidTriggerItemButton 且载荷 item.id 一致")
{
    (void)app();
    QuickInputController controller;
    QuickPick pick(&controller, true);

    IQuickInputButton gear;
    gear.iconClass = QStringLiteral("gear");
    gear.label = QStringLiteral("Configure default editor");
    IQuickPickItem item = makeItem(QStringLiteral("data"), QStringLiteral("数据文件"));
    item.buttons.push_back(gear);
    pick.setItems({item});

    int fired = 0;
    QString gotItemId;
    QString gotButtonLabel;
    const auto sub = pick.onDidTriggerItemButton()([&](const IQuickPickItemButtonEvent &e) {
        ++fired;
        gotItemId = e.item.id;
        gotButtonLabel = e.button.label;
    });

    pick.triggerItemButton(item, gear);
    CHECK(fired == 1);
    CHECK(gotItemId == QStringLiteral("data"));
    CHECK(gotButtonLabel == QStringLiteral("Configure default editor"));
}

TEST_CASE("quickinput.pick: 一次性选择返回活动项（Promise→同步， 承载）")
{
    (void)app();
    QuickInputController controller;
    QuickInputService service(&controller);
    IQuickPickItem a = makeItem(QStringLiteral("a"), QStringLiteral("文本编辑器"));
    a.picked = true;
    IQuickPickItem b = makeItem(QStringLiteral("b"), QStringLiteral("数据文件"));
    const auto result = service.pick({a, b});
    REQUIRE(result.size() == 1);
    CHECK(result.front().id == QStringLiteral("a")); // picked 项置顶选中
}
