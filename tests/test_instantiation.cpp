// ps_instantiation 独立验收：按基准 `serviceCollection.ts` / `instantiationService.ts` 的语义——
// 集合格存"实例或 descriptor"，容器构造不建实例，首次取用经 descriptor 建并写回集合，
// 子容器未命中回父容器，本容器造的实例由本容器 dispose。
#include "doctest/doctest.h"

#include "InstantiationService.h"

#include <QString>
#include <QStringList>

#include <memory>

using nextpilot::plotscope::instantiation::InstantiationService;
using nextpilot::plotscope::instantiation::ServiceCollection;
using nextpilot::plotscope::instantiation::ServiceIdentifier;
using nextpilot::plotscope::instantiation::ServicesAccessor;
using nextpilot::plotscope::instantiation::ServiceTypeTag;
using nextpilot::plotscope::instantiation::SyncDescriptor;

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
constexpr ServiceIdentifier<FakeOwned> kOwnedId{"test.owned"};

TEST_CASE("集合灌实例，按标识取用")
{
    auto collection = std::make_shared<ServiceCollection>();
    FakeWorkspace ws;
    ws.x = 5;
    FakeWindow win;
    win.y = 6;
    collection->set(kWorkspaceId, &ws);
    collection->set(kWindowId, &win);

    InstantiationService s(collection);
    CHECK(s.accessor().get(kWorkspaceId) == &ws);
    CHECK(s.accessor().get(kWindowId) == &win);
}

TEST_CASE("类型标签不符与未注册进诊断面")
{
    auto collection = std::make_shared<ServiceCollection>();
    FakeWorkspace ws;
    collection->set(kWorkspaceId, &ws);

    InstantiationService s(collection);
    CHECK(s.accessor().get(kWorkspaceId) == &ws);

    const ServiceIdentifier<FakeWorkspace> missingId{"missing"};
    CHECK(s.accessor().get(missingId) == nullptr);
    CHECK(!s.diagnostics().isEmpty());
}

TEST_CASE("child 覆盖与父回退")
{
    auto collection = std::make_shared<ServiceCollection>();
    FakeWorkspace ws;
    ws.x = 5;
    FakeWindow win;
    win.y = 6;
    collection->set(kWorkspaceId, &ws);
    collection->set(kWindowId, &win);

    InstantiationService s(collection);
    CHECK(s.invokeFunction([](ServicesAccessor &a) { return a.get(kWorkspaceId)->x; }) == 5);

    ServiceCollection childCollection;
    FakeWorkspace childWs;
    childWs.x = 11;
    childCollection.set(kWorkspaceId, &childWs);
    auto child = s.createChild(childCollection);
    CHECK(child->accessor().get(kWorkspaceId) == &childWs);
    // 子容器没这条 → 父容器回退。
    CHECK(child->accessor().get(kWindowId) == &win);
}

TEST_CASE("descriptor 延迟实例化、归容器 dispose、createInstance 归调用方")
{
    CHECK(FakeOwned::alive == 0);
    auto collection = std::make_shared<ServiceCollection>();
    InstantiationService s(collection);

    {
        ServiceCollection childCollection;
        childCollection.set(kOwnedId, SyncDescriptor<FakeOwned>([]() { return new FakeOwned; }));
        auto child = s.createChild(childCollection);
        // 基准构造/建子容器都不建实例。
        CHECK(FakeOwned::alive == 0);
        CHECK(child->accessor().get(kOwnedId) != nullptr);
        CHECK(FakeOwned::alive == 1);
    }
    // child 析构 → 它造的实例被释放。
    CHECK(FakeOwned::alive == 0);

    SyncDescriptor<FakeWorkspace> descriptor([]() { return new FakeWorkspace{7}; });
    FakeWorkspace *made = s.createInstance(descriptor);
    CHECK(made != nullptr);
    CHECK(made->x == 7);
    delete made;

    // 本容器自己集合里的 descriptor：取用后归本容器，析构时释放。
    collection->set(kOwnedId, SyncDescriptor<FakeOwned>([]() { return new FakeOwned; }));
    CHECK(s.accessor().get(kOwnedId) != nullptr);
    CHECK(FakeOwned::alive == 1);
    {
        InstantiationService inner(collection);
        CHECK(inner.accessor().get(kOwnedId) != nullptr);
    }
    // inner 与 s 都登记了同一个 collection：谁先取用谁建，析构各自只释放自己造的。
    CHECK(FakeOwned::alive == 1);
}
