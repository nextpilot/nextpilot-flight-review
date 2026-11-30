#include "InstantiationService.h"

#include <QString>
#include <QStringList>

#include <iostream>

namespace {
int failures = 0;
void check(bool ok, const char *what)
{
    if (!ok)
    {
        std::cerr << "FAIL: " << what << "\n";
        ++failures;
    }
}
} // namespace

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

int main()
{
    InstantiationService s;
    FakeWorkspace ws;
    ws.x = 5;
    FakeWindow win;
    win.y = 6;
    int rogue = 9;

    // 注册 + 类型安全取用。
    s.registerSingleton("vscode.workspace", &ws, "assembly", 1, ServiceTypeTag<FakeWorkspace>::value());
    s.registerSingleton("vscode.window", &win, "assembly", 1, ServiceTypeTag<FakeWindow>::value());
    check(s.getService<FakeWorkspace>("vscode.workspace") == &ws, "typed get workspace");
    check(s.getService<FakeWindow>("vscode.window") == &win, "typed get window");
    check(s.getServiceUnchecked("vscode.workspace") == &ws, "unchecked get workspace");
    check(s.ids().size() == 2, "ids count");

    // typeTag 不符 → nullptr + 诊断（手填错误 tag 的条目）。
    s.registerSingleton("bad", &rogue, "assembly", 1, QStringLiteral("wrong.tag"));
    check(s.getService<FakeWorkspace>("bad") == nullptr, "typeTag mismatch -> nullptr");
    check(!s.diagnostics().isEmpty(), "mismatch diagnostic recorded");

    // 同 id 二次注册 → 拒绝、不覆盖、诊断。
    const int before = s.diagnostics().size();
    FakeWorkspace ws2;
    s.registerSingleton("vscode.workspace", &ws2, "intruder", 9, ServiceTypeTag<FakeWorkspace>::value());
    check(s.getService<FakeWorkspace>("vscode.workspace") == &ws, "duplicate did not overwrite");
    check(s.diagnostics().size() == before + 1, "duplicate diagnostic recorded");

    // 空 id / 空实例拒绝。
    const int before2 = s.diagnostics().size();
    s.registerSingleton(QString(), &rogue, "assembly", 1, "x");
    s.registerSingleton("nullinst", nullptr, "assembly", 1, "x");
    check(s.diagnostics().size() == before2 + 2, "empty id and null instance rejected");

    // 按 owner 倒序撤（后注册的先撤）。
    InstantiationService t;
    int a = 1, b = 2, c = 3;
    t.registerSingleton("a", &a, "owner1", 1, "x");
    t.registerSingleton("b", &b, "owner2", 1, "x");
    t.registerSingleton("c", &c, "owner1", 1, "x");
    t.unregisterOwner("owner1");
    check(t.getServiceUnchecked("a") == nullptr && t.getServiceUnchecked("c") == nullptr, "owner1 removed");
    check(t.getServiceUnchecked("b") == &b, "owner2 untouched");
    check(t.removedLog().size() == 2, "removed log count");
    check(t.removedLog().at(0) == QStringLiteral("c") && t.removedLog().at(1) == QStringLiteral("a"),
          "dependency reverse order (c before a)");

    // VSCode IInstantiationService：类型化 accessor、descriptor、child 覆盖与父回退。
    const ServiceIdentifier<FakeWorkspace> wsId("vscode.workspace");
    const ServiceIdentifier<FakeWindow> winId("vscode.window");
    check(s.accessor().get(wsId) == &ws, "accessor get workspace");
    check(s.invokeFunction([wsId](ServicesAccessor &a) { return a.get(wsId)->x; }) == 5,
          "invokeFunction passes typed accessor");

    ServiceCollection childCollection;
    FakeWorkspace childWs;
    childWs.x = 11;
    childCollection.set(wsId, &childWs);
    auto child = s.createChild(childCollection);
    check(child->accessor().get(wsId) == &childWs, "child overrides parent");
    check(child->accessor().get(winId) == &win, "child falls back to parent");

    // child 由 descriptor 造出的实例归 child 所有，child 析构时按真实类型释放。
    const ServiceIdentifier<FakeOwned> ownedId("test.owned");
    {
        ServiceCollection ownedCollection;
        ownedCollection.set(ownedId, SyncDescriptor<FakeOwned>([]() { return new FakeOwned; }));
        auto ownedChild = s.createChild(ownedCollection);
        check(FakeOwned::alive == 1, "child descriptor creates instance");
        check(ownedChild->accessor().get(ownedId) != nullptr, "child descriptor accessible");
    }
    check(FakeOwned::alive == 0, "child destroys descriptor instance");

    {
        ServiceCollection lazyCollection;
        lazyCollection.set(ownedId, SyncDescriptor<FakeOwned>([]() { return new FakeOwned; }, true));
        auto lazyChild = s.createChild(lazyCollection);
        check(FakeOwned::alive == 0, "delayed descriptor stays lazy");
        check(lazyChild->accessor().get(ownedId) != nullptr, "delayed descriptor materializes on first get");
        check(FakeOwned::alive == 1, "delayed descriptor created once");
    }
    check(FakeOwned::alive == 0, "lazy child destroys descriptor instance");

    SyncDescriptor<FakeWorkspace> descriptor([]() { return new FakeWorkspace{7}; });
    FakeWorkspace *made = nullptr;
    made = s.createInstance(descriptor);
    check(made != nullptr && made->x == 7, "createInstance from descriptor");
    delete made;

    if (failures)
    {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "ps_instantiation: all checks passed\n";
    return 0;
}
