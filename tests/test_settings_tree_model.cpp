// W53 组3-F：设置行虚拟化账本纯逻辑验收（headless）。
// 对位 VSCode 1.148.0 WorkbenchObjectTree 的"数据行数随配置增长、行控件随可见行增长"。
#include "workbench/contrib/preferences/browser/settingsTreeModels.h"

#include "doctest_compat.h"

#include <QStringList>

using namespace nextpilot::plotscope::workbench;
using namespace nextpilot::plotscope::workbench::settings;

namespace {

IConfigurationNode makeNode(int count, const QString &category)
{
    IConfigurationNode node;
    node.id = QStringLiteral("v53.group");
    node.title = QStringLiteral("虚拟化组");
    for (int i = 0; i < count; ++i)
    {
        IConfigurationPropertySchema prop;
        prop.key = QStringLiteral("v53 item %1").arg(i);
        prop.type = QStringLiteral("string");
        prop.category = category;
        node.properties.append(prop);
    }
    return node;
}

} // namespace

TEST_CASE("settings.tree.virtualizedInstances")
{
    // 声明 300 个键：账本持有 300 条 Setting 数据 + 1 条分组标题，
    // 但账本不含任何 QWidget——实例化的行控件由视口窗口决定（见 qtest 侧断言）。
    const auto model = buildSettingsTreeModel({makeNode(300, QStringLiteral("类别"))});
    CHECK(model.rowCount() == 301);
    CHECK(model.visibleSettingCount() == 300);
    CHECK(model.indexOfKey(QStringLiteral("v53 item 0")) == 1); // 标题在 0
    CHECK(model.indexOfKey(QStringLiteral("v53 item 299")) == 300);
    CHECK(model.indexOfKey(QStringLiteral("不存在")) == -1);

    // 虚拟化窗口：视口高 400、行高 40 → 10 可见行 + 上下各 2 buffer = 14 行。
    // 行控件实例数被窗口大小限制，与总行数 300 无关。
    const auto win = model.visibleWindow(40, 400, 0, 2);
    CHECK(win.first == 0);
    CHECK(win.last == 13);
    const int instances = win.last - win.first + 1;
    CHECK(instances <= 16); // 可见 10 + 常数 6；远小于 300
}

TEST_CASE("settings.tree.groupHeaders")
{
    // 分组标题入模型：两个 category → 两条 GroupHeader（不可编辑分段行）。
    IConfigurationNode node;
    node.id = QStringLiteral("v53.multi");
    IConfigurationPropertySchema a;
    a.key = QStringLiteral("v53.a");
    a.category = QStringLiteral("Alpha");
    IConfigurationPropertySchema b;
    b.key = QStringLiteral("v53.b");
    b.category = QStringLiteral("Beta");
    IConfigurationPropertySchema c;
    c.key = QStringLiteral("v53.c");
    c.category = QStringLiteral("Alpha");
    node.properties = {a, b, c};

    const auto model = buildSettingsTreeModel({node});
    REQUIRE(model.rowCount() == 5); // 2 标题 + 3 设置
    CHECK(model.rowAt(0)->kind == SettingsTreeRowKind::GroupHeader);
    CHECK(model.rowAt(0)->category == QStringLiteral("Alpha"));
    CHECK(model.rowAt(0)->visible);
    CHECK(model.rowAt(1)->kind == SettingsTreeRowKind::Setting);
    CHECK(model.rowAt(1)->key == QStringLiteral("v53.a"));
    CHECK(model.rowAt(2)->key == QStringLiteral("v53.c")); // 同 category 连续
    CHECK(model.rowAt(3)->kind == SettingsTreeRowKind::GroupHeader);
    CHECK(model.rowAt(3)->category == QStringLiteral("Beta"));
    CHECK(model.rowAt(4)->key == QStringLiteral("v53.b"));
}

TEST_CASE("settings.tree.filterVisibilityAndWindow")
{
    // 过滤：只有 key 含 "keep" 的 Setting 可见；空组内标题自动隐藏。
    IConfigurationNode node;
    IConfigurationPropertySchema keep;
    keep.key = QStringLiteral("keep.one");
    keep.category = QStringLiteral("甲");
    IConfigurationPropertySchema drop;
    drop.key = QStringLiteral("drop.two");
    drop.category = QStringLiteral("乙");
    node.properties = {keep, drop};

    const auto model = buildSettingsTreeModel(
        {node}, [](const IConfigurationPropertySchema &p) { return p.key.contains(QStringLiteral("keep")); });
    CHECK(model.visibleSettingCount() == 1);
    const auto vis = model.visibleSettingIndices();
    REQUIRE(vis.size() == 1);
    CHECK(model.rowAt(vis.first())->key == QStringLiteral("keep.one"));
    // 「乙」组无可见 Setting → 其标题隐藏。
    for (int i = 0; i < model.rowCount(); ++i)
    {
        const auto *r = model.rowAt(i);
        if (r->kind == SettingsTreeRowKind::GroupHeader && r->category == QStringLiteral("乙"))
            CHECK_FALSE(r->visible);
        if (r->kind == SettingsTreeRowKind::GroupHeader && r->category == QStringLiteral("甲"))
            CHECK(r->visible);
    }
}

TEST_CASE("settings.tree.windowScrollAndBounds")
{
    const auto model = buildSettingsTreeModel({makeNode(300, QStringLiteral("类别"))});
    // 滚到第 100 行附近：窗口平移，实例数仍受控。
    const auto mid = model.visibleWindow(40, 400, 4000, 2); // scrollY=4000 → 第 100 行
    CHECK(mid.first >= 96);
    CHECK(mid.last <= 111);
    CHECK((mid.last - mid.first + 1) <= 16);

    // 滚到底：last 不超过 rowCount-1，不越界。
    const auto bottom = model.visibleWindow(40, 400, 100000, 2);
    CHECK(bottom.last == model.rowCount() - 1);
    CHECK(bottom.first <= bottom.last);

    // 退化输入不崩。
    const auto empty = SettingsTreeModel{}.visibleWindow(40, 400, 0, 2);
    CHECK(empty.first == 0);
    CHECK(empty.last == -1);
}
