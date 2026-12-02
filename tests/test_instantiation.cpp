// ps_instantiation 独立验收（IKXUTD A1b §1.1）：注册/类型安全取用/同 id 拒绝/倒序撤。
//
// 本目标为 doctest 试点：只 include 头，main 由共享的 ps_test_main 提供，
// 这样后续可以把其它测试 TU 并进同一个 exe，而不必每个文件自带一份 main。
#include "doctest/doctest.h"

#include "InstantiationService.h"

#include <QString>
#include <QStringList>

using nextpilot::plotscope::instantiation::InstantiationService;
using nextpilot::plotscope::instantiation::ServiceCollection;
using nextpilot::plotscope::instantiation::ServiceIdentifier;
using nextpilot::plotscope::instantiation::ServicesAccessor;
using nextpilot::plotscope::instantiation::ServiceTypeTag;
using nextpilot::plotscope::instantiation::SyncDescriptor;

// 两个带稳定 typeTag 的假服务类型（注册侧与取用侧共用同一个 value()）。
struct FakeWorkspace
{
    int x = 0;
};
struct FakeWindow
{
    int y = 0;
};
struct FakeOwned
{
    static int alive;
    FakeOwned() { ++alive; }
    ~FakeOwned() { --alive; }
};
int FakeOwned::alive = 0;

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<FakeWorkspace>
{
    static QString value() { return QStringLiteral("vscode.workspace"); }
};
template <> struct ServiceTypeTag<FakeWindow>
{
    static QString value() { return QStringLiteral("vscode.window"); }
};
template <> struct ServiceTypeTag<FakeOwned>
{
    static QString value() { return QStringLiteral("test.owned"); }
};
} // namespace nextpilot::plotscope::instantiation

constexpr ServiceIdentifier<FakeWorkspace> kWorkspaceId{"vscode.workspace"};
constexpr ServiceIdentifier<FakeWindow> kWindowId{"vscode.window"};

TEST_CASE("注册与类型安全取用")
{
    InstantiationService s;
    FakeWorkspace ws;
    ws.x = 5;
    FakeWindow win;
    win.y = 6;

    s.registerSingleton("vscode.workspace", &ws, "assembly", 1, ServiceTypeTag<FakeWorkspace>::value());
    s.registerSingleton("vscode.window", &win, "assembly", 1, ServiceTypeTag<FakeWindow>::value());
    CHECK(s.accessor().get(kWorkspaceId) == &ws);
    CHECK(s.accessor().get(kWindowId) == &win);
    CHECK(s.ids().size() == 2);
}

TEST_CASE("类型标签不符、重复注册与非法输入")
{
    InstantiationService s;
    FakeWorkspace ws;
    ws.x = 5;
    int rogue = 9;
    s.registerSingleton("vscode.workspace", &ws, "assembly", 1, ServiceTypeTag<FakeWorkspace>::value());

    s.registerSingleton("bad", &rogue, "assembly", 1, QStringLiteral("wrong.tag"));
    const ServiceIdentifier<FakeWorkspace> badId{"bad"};
    CHECK(s.accessor().get(badId) == nullptr);
    CHECK(!s.diagnostics().isEmpty());

    const int before = s.diagnostics().size();
    FakeWorkspace ws2;
    s.registerSingleton("vscode.workspace", &ws2, "intruder", 9, ServiceTypeTag<FakeWorkspace>::value());
    CHECK(s.accessor().get(kWorkspaceId) == &ws);
    CHECK(s.diagnostics().size() == before + 1);

    const int before2 = s.diagnostics().size();
    s.registerSingleton(QString(), &rogue, "assembly", 1, "x");
    s.registerSingleton("nullinst", nullptr, "assembly", 1, "x");
    CHECK(s.diagnostics().size() == before2 + 2);
}

TEST_CASE("按 owner 倒序撤销")
{
    InstantiationService t;
    FakeWorkspace a, b, c;
    const ServiceIdentifier<FakeWorkspace> aId{"a"};
    const ServiceIdentifier<FakeWorkspace> bId{"b"};
    const ServiceIdentifier<FakeWorkspace> cId{"c"};
    const QString tag = ServiceTypeTag<FakeWorkspace>::value();
    t.registerSingleton("a", &a, "owner1", 1, tag);
    t.registerSingleton("b", &b, "owner2", 1, tag);
    t.registerSingleton("c", &c, "owner1", 1, tag);
    t.unregisterOwner("owner1");
    CHECK(t.accessor().get(aId) == nullptr);
    CHECK(t.accessor().get(cId) == nullptr);
    CHECK(t.accessor().get(bId) == &b);
    CHECK(t.removedLog().size() == 2);
    CHECK(t.removedLog().at(0) == QStringLiteral("c"));
    CHECK(t.removedLog().at(1) == QStringLiteral("a"));
}

TEST_CASE("accessor 与 child 覆盖/父回退")
{
    InstantiationService s;
    FakeWorkspace ws;
    ws.x = 5;
    FakeWindow win;
    win.y = 6;
    s.registerSingleton("vscode.workspace", &ws, "assembly", 1, ServiceTypeTag<FakeWorkspace>::value());
    s.registerSingleton("vscode.window", &win, "assembly", 1, ServiceTypeTag<FakeWindow>::value());

    const ServiceIdentifier<FakeWorkspace> wsId("vscode.workspace");
    const ServiceIdentifier<FakeWindow> winId("vscode.window");
    CHECK(s.accessor().get(wsId) == &ws);
    CHECK(s.invokeFunction([wsId](ServicesAccessor &a) { return a.get(wsId)->x; }) == 5);

    ServiceCollection childCollection;
    FakeWorkspace childWs;
    childWs.x = 11;
    childCollection.set(wsId, &childWs);
    auto child = s.createChild(childCollection);
    CHECK(child->accessor().get(wsId) == &childWs);
    CHECK(child->accessor().get(winId) == &win);
}

TEST_CASE("descriptor 所有权、延迟实例化与 createInstance")
{
    CHECK(FakeOwned::alive == 0);
    InstantiationService s;
    const ServiceIdentifier<FakeOwned> ownedId("test.owned");

    {
        ServiceCollection ownedCollection;
        ownedCollection.set(ownedId, SyncDescriptor<FakeOwned>([]() { return new FakeOwned; }));
        auto ownedChild = s.createChild(ownedCollection);
        CHECK(FakeOwned::alive == 1);
        CHECK(ownedChild->accessor().get(ownedId) != nullptr);
    }
    CHECK(FakeOwned::alive == 0);

    {
        ServiceCollection lazyCollection;
        lazyCollection.set(ownedId, SyncDescriptor<FakeOwned>([]() { return new FakeOwned; }, true));
        auto lazyChild = s.createChild(lazyCollection);
        CHECK(FakeOwned::alive == 0);
        CHECK(lazyChild->accessor().get(ownedId) != nullptr);
        CHECK(FakeOwned::alive == 1);
    }
    CHECK(FakeOwned::alive == 0);

    SyncDescriptor<FakeWorkspace> descriptor([]() { return new FakeWorkspace{7}; });
    FakeWorkspace *made = nullptr;
    made = s.createInstance(descriptor);
    CHECK(made != nullptr);
    CHECK(made->x == 7);
    delete made;
}
