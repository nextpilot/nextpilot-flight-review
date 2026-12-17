// VSCode 1:1 契约验收：Event/Emitter、IReference/ReferenceCollection、
// CancellationToken、URI/IExtUri/IUriIdentityService、ITextModel 接口形状、
// IProgressService、IFileService、IOutputService。纯契约测试，无业务依赖，工作台模式也建。
#include "doctest/doctest.h"

#include "base/common/lifecycle.h"
#include "base/common/cancellation.h"
#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "base/common/resources.h"
#include "base/common/uri.h"
#include "editor/common/model.h"
#include "platform/editor/common/editor.h"
#include "platform/files/common/files.h"
#include "platform/files/common/fileService.h"
#include "platform/progress/common/progress.h"
#include "platform/uriIdentity/common/uriIdentity.h"
#include "workbench/services/output/common/output.h"
#include "workbench/contrib/output/browser/outputServices.h"
#include "workbench/contrib/debug/common/replModel.h"

#include <QHash>
#include <QApplication>
#include <QDir>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QThread>
#include <QTime>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

using namespace nextpilot::plotscope;

namespace {

struct Foo
{
    int v = 0;
};

struct CountingCollection final : base::ReferenceCollection<Foo>
{
    int created = 0;
    int destroyed = 0;
    std::shared_ptr<Foo> createReferencedObject(const std::string &) override
    {
        ++created;
        return std::make_shared<Foo>();
    }
    void destroyReferencedObject(const std::string &, Foo &) override { ++destroyed; }
};

struct DummyTextModel final : editor::ITextModel
{
    foundation::URI m_uri = foundation::URI::parse(QStringLiteral("dataset:/0/t/c"));
    int m_version = 0;
    foundation::Emitter<void> m_change;
    foundation::Emitter<void> m_willDispose;

    const foundation::URI &uri() const override { return m_uri; }
    int getVersionId() const override { return m_version; }
    QString getValue() const override { return QStringLiteral("0,1\n1,2"); }
    std::unique_ptr<editor::ITextSnapshot> createSnapshot() const override { return nullptr; }
    int getLineCount() const override { return 2; }
    QString getLineContent(int line) const override
    {
        return line == 1 ? QStringLiteral("0,1") : QStringLiteral("1,2");
    }
    bool isReadonly() const override { return true; }
    foundation::Event<void> onDidChangeContent() const override { return m_change.event(); }
    foundation::Event<void> onWillDispose() const override { return m_willDispose.event(); }
    void dispose() override { m_willDispose.fire(); }
};

} // namespace

TEST_CASE("contracts: Event subscribe/unsubscribe/dispose")
{
    foundation::Emitter<int> em;
    int seen = 0;
    auto sub = em.event()([&](const int &x) { seen += x; });
    em.fire(5);
    CHECK(seen == 5);
    sub->dispose();
    em.fire(99);
    CHECK(seen == 5); // 退订后不再收到

    auto sub2 = em.event()([&](const int &x) { seen += x; });
    em.dispose();
    em.fire(1);
    CHECK(seen == 5); // dispose 后无通知
    sub2->dispose();
}

TEST_CASE("contracts: Event 算子 map/filter/once/forEach/signal/reduce/any")
{
    using namespace nextpilot::plotscope::foundation;
    Emitter<int> em;

    // map: 负载 ×2
    std::vector<int> mapped;
    auto mapSub =
        mapEvent<int, int>(em.event(), [](const int &x) { return x * 2; })([&](const int &x) { mapped.push_back(x); });
    em.fire(3);
    CHECK(mapped == std::vector<int>{6});
    mapSub->dispose();

    // filter: 只放行偶数
    std::vector<int> filtered;
    auto filterSub = filterEvent<int>(em.event(), [](const int &x) { return x % 2 == 0; })(
        [&](const int &x) { filtered.push_back(x); });
    em.fire(3);
    em.fire(4);
    CHECK(filtered == std::vector<int>{4});
    filterSub->dispose();

    // once: 只发一次
    int onceCount = 0;
    auto onceSub = onceEvent<int>(em.event())([&](const int &) { ++onceCount; });
    em.fire(1);
    em.fire(2);
    CHECK(onceCount == 1);
    onceSub->dispose();

    // forEach: 副作用先跑，再透传
    int sideEffect = 0;
    int passed = 0;
    auto forEachSub =
        forEachEvent<int>(em.event(), [&](const int &x) { sideEffect += x; })([&](const int &x) { passed += x; });
    em.fire(5);
    CHECK(sideEffect == 5);
    CHECK(passed == 5);
    forEachSub->dispose();

    // signal: 丢弃负载
    int signalCount = 0;
    auto signalSub = signalEvent<int>(em.event())([&]() { ++signalCount; });
    em.fire(100);
    CHECK(signalCount == 1);
    signalSub->dispose();

    // reduce: 累积求和
    std::vector<int> reduced;
    auto reduceSub = reduceEvent<int, int>(
        em.event(), [](const int &acc, const int &x) { return acc + x; },
        0)([&](const int &x) { reduced.push_back(x); });
    em.fire(1);
    em.fire(2);
    CHECK(reduced == (std::vector<int>{1, 3}));
    reduceSub->dispose();

    // any: 合并两个事件
    Emitter<int> other;
    std::vector<int> combined;
    auto anySub = anyEvent<int>({em.event(), other.event()})([&](const int &x) { combined.push_back(x); });
    em.fire(7);
    other.fire(8);
    CHECK(combined == (std::vector<int>{7, 8}));
    anySub->dispose();
}

TEST_CASE("contracts: ReferenceCollection 首份创建/末份销毁/幂等")
{
    CountingCollection c;
    auto r1 = c.acquire(QStringLiteral("k").toStdString());
    auto r2 = c.acquire(QStringLiteral("k").toStdString());
    CHECK(c.created == 1);
    r1->object()->v = 7;
    CHECK(r2->object()->v == 7); // 同一对象
    CHECK(c.destroyed == 0);
    r1->dispose();
    r1->dispose(); // 幂等
    CHECK(c.destroyed == 0);
    r2->dispose();
    CHECK(c.destroyed == 1); // 末份销毁
    auto r3 = c.acquire(QStringLiteral("k").toStdString());
    CHECK(c.created == 2); // 重建
    r3->dispose();
}

TEST_CASE("contracts: CancellationToken 取消一次/二次 no-op/parent 联动")
{
    foundation::CancellationTokenSource src;
    auto &token = src.token();
    CHECK_FALSE(token.isCancellationRequested());
    int fired = 0;
    auto sub = token.onCancellationRequested()([&]() { ++fired; });
    src.cancel();
    CHECK(token.isCancellationRequested());
    CHECK(fired == 1);
    src.cancel();
    CHECK(fired == 1); // 只触发一次
    sub->dispose();

    foundation::CancellationTokenSource parent;
    foundation::CancellationTokenSource child(&parent.token());
    int childFired = 0;
    child.token().onCancellationRequested()([&]() { ++childFired; });
    parent.cancel();
    CHECK(child.token().isCancellationRequested());
    CHECK(childFired == 1);
}

TEST_CASE("contracts: Cancelled token 后注册监听也立即收到一次")
{
    foundation::CancellationTokenSource src;
    src.cancel();
    int fired = 0;
    auto sub = src.token().onCancellationRequested()([&]() { ++fired; });
    CHECK(fired == 1);
    sub->dispose();
}

TEST_CASE("contracts: URI parse/toString/with")
{
    auto u = foundation::URI::parse(QStringLiteral("dataset:/0/t/c?x=1#f"));
    CHECK(u.scheme() == QStringLiteral("dataset"));
    CHECK(u.path() == QStringLiteral("/0/t/c"));
    CHECK(u.query() == QStringLiteral("x=1"));
    CHECK(u.fragment() == QStringLiteral("f"));
    CHECK(u.toString() == QStringLiteral("dataset:/0/t/c?x=1#f"));
    auto f = foundation::URI::file(QStringLiteral("/tmp/a.csv"));
    CHECK(f.scheme() == QStringLiteral("file"));
    CHECK(f.toString() == QStringLiteral("file:/tmp/a.csv"));
}

TEST_CASE("contracts: IUriIdentityService canonical 缓存与 hasProvider 门禁")
{
    // 基准语义：无 provider 的 scheme（虚拟文档）大小写敏感、不 normalizePath。
    files::FileService fileService;
    uriIdentity::UriIdentityService svc(&fileService);
    auto u = foundation::URI::parse(QStringLiteral("dataset:/0/T/C/../c"));
    auto canon = svc.asCanonicalUri(u);
    CHECK(canon.path() == QStringLiteral("/0/T/C/../c")); // 未注册 provider：原样
    CHECK_FALSE(svc.extUri().ignorePathCasing(u));
    auto a = foundation::URI::parse(QStringLiteral("dataset:/0/t/c"));
    auto b = foundation::URI::parse(QStringLiteral("dataset:/0/T/C"));
    CHECK_FALSE(svc.extUri().isEqual(&a, &b)); // 大小写敏感

    // 注册大小写不敏感的 dataset provider 后：normalizePath + 大小写折叠 + canonical 缓存。
    struct Provider final : files::IFileSystemProvider
    {
        bool stat(const foundation::URI &, files::IStat &) const override { return false; }
    } provider;
    auto reg = fileService.registerProvider(QStringLiteral("dataset"), &provider);
    CHECK(svc.extUri().ignorePathCasing(u));

    // 新 URI 走 normalizePath + 大小写折叠 + canonical 缓存。
    auto fresh = foundation::URI::parse(QStringLiteral("dataset:/1/D/E/../e"));
    auto canonFresh = svc.asCanonicalUri(fresh);
    CHECK(canonFresh.path() == QStringLiteral("/1/D/e")); // ".." 弹掉 E
    CHECK(svc.extUri().isEqual(&a, &b, true));            // 折叠后比较键相等（ignoreFragment）
    CHECK_FALSE(svc.extUri().getComparisonKey(a).isEmpty());

    // canonical 缓存：同一 comparisonKey 的历次形式映射到首次登记的形式。
    auto form1 = foundation::URI::parse(QStringLiteral("dataset:/2/Path#first"));
    auto form2 = foundation::URI::parse(QStringLiteral("dataset:/2/path#second"));
    auto c1 = svc.asCanonicalUri(form1);
    auto c2 = svc.asCanonicalUri(form2);
    CHECK(c1.path() == QStringLiteral("/2/Path"));    // 首次登记形式
    CHECK(c2.path() == c1.path());                    // 大小写不同但同一 key → 复用首次形式
    CHECK(c2.fragment() == QStringLiteral("second")); // 保留本次 fragment

    reg->dispose();
}

TEST_CASE("contracts: ITextModel 接口形状与逻辑行")
{
    DummyTextModel model;
    CHECK(model.getLineCount() == 2);
    CHECK(model.getLineContent(1) == QStringLiteral("0,1"));
    CHECK(model.getLineContent(2) == QStringLiteral("1,2"));
    CHECK(model.isReadonly());
    CHECK(model.uri().scheme() == QStringLiteral("dataset"));
    CHECK(model.createSnapshot() == nullptr); // 接口允许 null（未实现的 schema）
}

TEST_CASE("contracts: IProgressService withProgress 同步报告")
{
    progress::ProgressService svc;
    progress::IProgressOptions opts;
    opts.title = "load";
    opts.total = 10;
    int result = svc.withProgress<int>(opts, [](progress::IProgress<> &p) {
        p.report({3, 10});
        return 42;
    });
    CHECK(result == 42);
}

TEST_CASE("contracts: IFileService 按 scheme 解析 provider")
{
    struct DummyProvider final : files::IFileSystemProvider
    {
        bool stat(const foundation::URI &, files::IStat &out) const override
        {
            out.type = files::FileType::File;
            out.size = 3;
            return true;
        }
    } provider;

    // IFileService 是纯接口：用一个最小实现验证 provider 注册/解析语义。
    struct Service final : files::IFileService
    {
        QHash<QString, files::IFileSystemProvider *> providers;
        std::unique_ptr<base::IDisposable> registerProvider(const QString &s, files::IFileSystemProvider *p) override
        {
            providers.insert(s, p);
            return base::toDisposable([this, s] { providers.remove(s); });
        }
        files::IFileSystemProvider *getProvider(const QString &s) const override { return providers.value(s, nullptr); }
        bool hasProvider(const foundation::URI &u) const override { return providers.contains(u.scheme()); }
        bool hasCapability(const foundation::URI &u, files::FileSystemProviderCapabilities cap) const override
        {
            if (auto *p = getProvider(u.scheme()))
                return (static_cast<int>(p->capabilities()) & static_cast<int>(cap)) != 0;
            return false;
        }
        bool canHandleResource(const foundation::URI &u) const override { return hasProvider(u); }
        bool resolve(const foundation::URI &u, files::IStat &out) const override
        {
            auto *p = getProvider(u.scheme());
            return p && p->stat(u, out);
        }
        bool readFile(const foundation::URI &, QByteArray &out) const override
        {
            out = "abc";
            return true;
        }
    } svc;

    auto reg = svc.registerProvider(QStringLiteral("dataset"), &provider);
    auto u = foundation::URI::parse(QStringLiteral("dataset:/0/t/c"));
    CHECK(svc.canHandleResource(u));
    files::IStat st;
    CHECK(svc.resolve(u, st));
    CHECK(st.type == files::FileType::File);
    CHECK(st.size == 3);
    reg->dispose();
    CHECK_FALSE(svc.canHandleResource(u));
}

TEST_CASE("contracts: FileService 默认 file: provider 真实 stat/readFile")
{
    // 对位基准 DiskFileSystemProvider：FileService 默认注册 file: 本地 provider，
    // 不再只有接口空壳。用临时文件实证 stat/readFile/canHandleResource。
    files::FileService svc;
    auto fileUri = [](const QString &path) { return foundation::URI(QStringLiteral("file"), {}, path); };

    QTemporaryFile tmp;
    REQUIRE(tmp.open());
    tmp.write("hello-provider");
    tmp.flush();
    const QString path = tmp.fileName();

    const auto u = fileUri(path);
    CHECK(svc.hasProvider(u)); // 默认 file: provider 已注册
    CHECK(svc.canHandleResource(u));
    CHECK(svc.hasCapability(u, files::FileSystemProviderCapabilities::PathCaseSensitive));

    files::IStat st;
    REQUIRE(svc.resolve(u, st));
    CHECK(st.type == files::FileType::File);
    CHECK(st.size == 14);

    QByteArray content;
    REQUIRE(svc.readFile(u, content));
    CHECK(content == QByteArray("hello-provider"));

    // 不存在的路径：stat/readFile 失败但不崩溃。
    const auto missing = fileUri(path + QStringLiteral(".missing"));
    CHECK_FALSE(svc.resolve(missing, st));
    CHECK_FALSE(svc.readFile(missing, content));
}

namespace {

// 对位基准组合形态：ReferenceCollection<Promise<T>> + AsyncReferenceCollection<T> 包装。
struct AsyncCollection final
{
    struct DeferredCollection final : base::ReferenceCollection<base::Deferred<Foo>>
    {
        int destroyed = 0;
        std::unordered_map<std::string, std::weak_ptr<base::Deferred<Foo>>> m_slots;

        std::shared_ptr<base::Deferred<Foo>> createReferencedObject(const std::string &key) override
        {
            auto deferred = std::make_shared<base::Deferred<Foo>>();
            m_slots[key] = deferred;
            return deferred;
        }
        void destroyReferencedObject(const std::string &, base::Deferred<Foo> &) override { ++destroyed; }
    } collection;

    base::AsyncReferenceCollection<Foo> async{collection};

    std::unique_ptr<base::IReference<Foo>> acquire(const std::string &key) { return async.acquire(key); }

    int &destroyedRef() { return collection.destroyed; }

    void resolveKey(const std::string &key, int value)
    {
        auto found = collection.m_slots.find(key);
        if (found == collection.m_slots.end())
            return;
        if (auto slot = found->second.lock())
            slot->resolve(std::make_shared<Foo>(Foo{value}));
    }
    void rejectKey(const std::string &key)
    {
        auto found = collection.m_slots.find(key);
        if (found == collection.m_slots.end())
            return;
        if (auto slot = found->second.lock())
            slot->reject(QStringLiteral("boom"));
    }
};

} // namespace

TEST_CASE("contracts: 借条 Promise 两条终态路径（resolve/reject/dispose）")
{
    AsyncCollection collection;
    auto ticket = collection.acquire("channel");
    CHECK(ticket->object() == nullptr); // 未解析：借条立刻可用，对象还没有

    int resolved = 0;
    int rejected = 0;
    int resolvedValue = -1; // 回调内只记录值：MSVC 下 CHECK 宏在 lambda 内会生成无法解析的 doctest Result 符号
    auto resolveSub = ticket->onDidResolve()([&](const base::AsyncResolvedEvent<Foo> &event) {
        ++resolved;
        if (event.object)
            resolvedValue = event.object->v;
    });
    auto rejectSub = ticket->onDidReject()([&](const QString &) { ++rejected; });

    collection.resolveKey("channel", 42);
    CHECK(resolved == 1);
    CHECK(resolvedValue == 42);
    CHECK(rejected == 0);
    REQUIRE(ticket->object() != nullptr);
    CHECK(ticket->object()->v == 42);

    // 晚订阅重放：对位已 settled 的 Promise 上 .then() 立即回调。
    int late = 0;
    auto lateSub = ticket->onDidResolve()([&](const base::AsyncResolvedEvent<Foo> &) { ++late; });
    CHECK(late == 1);

    // 同 key 共享：第二张借条立即拿到同一对象；dispose 第一张不销毁。
    auto other = collection.acquire("channel");
    CHECK(other->object() == ticket->object());
    ticket->dispose();
    CHECK(collection.destroyedRef() == 0);
    CHECK(other->object() != nullptr);

    // 未解析时 dispose = 取消等待（发 reject），并归还引用。
    auto pending = collection.acquire("pending");
    QString reason;
    auto cancelSub = pending->onDidReject()([&](const QString &r) { reason = r; });
    pending->dispose();
    CHECK(reason == QStringLiteral("cancelled"));
    CHECK(pending->object() == nullptr);
    CHECK(collection.destroyedRef() == 1);

    // 失败路径：reject 只发一次，借条自动归还引用。
    auto failing = collection.acquire("failing");
    int failCount = 0;
    QString failReason; // 回调内只记录值：MSVC 下 CHECK 宏在 lambda 内会生成无法解析的 doctest Result 符号
    auto failSub = failing->onDidReject()([&](const QString &r) {
        ++failCount;
        failReason = r;
    });
    collection.rejectKey("failing");
    CHECK(failCount == 1);
    CHECK(failReason == QStringLiteral("boom"));
    CHECK(failing->object() == nullptr);
    CHECK(collection.destroyedRef() == 2);

    other->dispose();
    CHECK(collection.destroyedRef() == 3);
    resolveSub->dispose();
    rejectSub->dispose();
    lateSub->dispose();
    cancelSub->dispose();
    failSub->dispose();
}

TEST_CASE("contracts: IFileService.watch 外部变更经 onDidFilesChange 上报")
{
    using namespace nextpilot::plotscope;
    // QFileSystemWatcher 需主线程 QApplication 事件循环（共享 doctest main 不建）。
    // 显式设 offscreen，不依赖 ctest 注入（headless CI 无 DISPLAY）。
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "file_watch_test";
    static char *argv[] = {arg0};
    QApplication app(argc, argv);
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("watched.txt"));
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly | QIODevice::Text));
        f.write("v1\n");
    }

    files::FileService svc;
    int changes = 0;
    files::FileChangeType lastType = files::FileChangeType::Updated;
    auto sub = svc.onDidFilesChange()([&](const files::FileChangesEvent &e) {
        for (const files::IFileChange &c : e.changes())
            if (c.resource.path() == path)
            {
                ++changes;
                lastType = c.type;
            }
    });

    auto watcher = svc.watch(foundation::URI::file(path), files::IWatchOptions{false, {}});
    REQUIRE(watcher != nullptr);

    // 外部改写：写盘后 pumping 事件循环让 QFileSystemWatcher 发出 fileChanged。
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly | QIODevice::Text));
        f.write("v2\n");
    }
    // macOS FSEvents 异步投递：纯 processEvents 空转不推进时钟，须带真实延时。
    // 对位本仓 test_plot_editor.cpp 的等待写法（processEvents + msleep(10)）。
    for (int i = 0; i < 30 && changes == 0; ++i)
    {
        QApplication::processEvents();
        QThread::msleep(10);
    }
    CHECK(changes >= 1);
    CHECK(lastType == files::FileChangeType::Updated);

    // dispose 后不再上报。
    watcher->dispose();
    const int before = changes;
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly | QIODevice::Text));
        f.write("v3\n");
    }
    for (int i = 0; i < 30; ++i)
    {
        QApplication::processEvents();
        QThread::msleep(10);
    }
    CHECK(changes == before);

    sub->dispose();
}

TEST_CASE("contracts: IOutputService 通道注册/激活/追加/清空 + 事件")
{
    using namespace nextpilot::plotscope::workbench;
    using namespace nextpilot::plotscope::log;

    OutputService service;
    CHECK(service.getActiveChannel().isEmpty());

    // 注册通道（对位 OutputChannelRegistry.registerChannel）+ 事件。
    int registerCount = 0;
    auto registerSub = service.registry().onDidRegisterChannel()([&](const QString &id) { ++registerCount; });
    IOutputChannelDescriptor descriptor;
    descriptor.id = QStringLiteral("main");
    descriptor.label = QStringLiteral("输出");
    service.registry().registerChannel(descriptor);
    CHECK(registerCount == 1);
    CHECK(service.getChannelDescriptors().size() == 1);
    CHECK(service.getChannelDescriptor(QStringLiteral("main")).has_value());
    CHECK_FALSE(service.getChannelDescriptor(QStringLiteral("missing")).has_value());

    // active channel 切换 + 事件（对位 showChannel / onActiveOutputChannel）。
    int activeCount = 0;
    QString lastActive;
    auto activeSub = service.onActiveOutputChannel()([&](const QString &id) {
        ++activeCount;
        lastActive = id;
    });
    service.showChannel(QStringLiteral("main"));
    CHECK(service.getActiveChannel() == QStringLiteral("main"));
    CHECK(activeCount == 1);
    CHECK(lastActive == QStringLiteral("main"));
    service.showChannel(QStringLiteral("missing")); // 未注册通道不激活
    CHECK(activeCount == 1);

    // 内容变更事件（对位 OutputChannelModel.onDidChangeContent）。
    int contentCount = 0;
    auto contentSub = service.onDidChangeContent(QStringLiteral("main"))([&]() { ++contentCount; });
    service.appendToChannel(QStringLiteral("main"), QStringLiteral("hello"), LogLevel::Info);
    CHECK(contentCount == 1);
    auto content = service.getChannel(QStringLiteral("main"));
    REQUIRE(content.has_value());
    CHECK(content->contains(QStringLiteral("[info] hello")));

    service.appendToChannel(QStringLiteral("main"), QStringLiteral("boom"), LogLevel::Error);
    CHECK(contentCount == 2);
    content = service.getChannel(QStringLiteral("main"));
    CHECK(content->contains(QStringLiteral("[error] boom")));

    // clear（对位 IOutputChannel.clear）。
    service.clearChannel(QStringLiteral("main"));
    CHECK(contentCount == 3);
    content = service.getChannel(QStringLiteral("main"));
    CHECK(content->isEmpty());

    // filters（对位 IOutputViewFilters）。
    auto &filters = service.filters();
    CHECK(filters.accepts(LogLevel::Info));
    int filterChange = 0;
    auto filterSub = filters.onDidChange()([&]() { ++filterChange; });
    filters.setLevelEnabled(LogLevel::Info, false);
    CHECK_FALSE(filters.accepts(LogLevel::Info));
    CHECK(filterChange == 1);
    filters.setText(QStringLiteral("abc"));
    CHECK(filters.text() == QStringLiteral("abc"));
    CHECK(filterChange == 2);
    filters.toggleCategory(QStringLiteral("script"));
    CHECK(filters.hasCategory(QStringLiteral("script")));
    CHECK(filterChange == 3);

    // 撤销登记（对位 removeChannel / onDidRemoveChannel）。
    int removeCount = 0;
    auto removeSub = service.registry().onDidRemoveChannel()([&](const IOutputChannelDescriptor &) { ++removeCount; });
    service.registry().removeChannel(QStringLiteral("main"));
    CHECK(removeCount == 1);
    CHECK(service.getChannelDescriptors().isEmpty());

    registerSub->dispose();
    activeSub->dispose();
    contentSub->dispose();
    filterSub->dispose();
    removeSub->dispose();
}

TEST_CASE("contracts: ReplModel 元素追加/折叠/清屏/表达式/事件")
{
    using namespace nextpilot::plotscope::workbench;
    using namespace nextpilot::plotscope::foundation;

    ReplModel model;
    int changeCount = 0;
    int lastIndex = -99;
    QObject::connect(&model, &ReplModel::onDidChangeElements, [&](int index) {
        ++changeCount;
        lastIndex = index;
    });

    // 场景1：未完成行拼接 —— 上一条不以 \n 结尾时合并（对位 replModel.ts:315-337）。
    INewReplElementData a;
    a.output = QStringLiteral("line1"); // 未完成行
    a.sev = Severity::Info;
    model.appendToRepl(a);
    REQUIRE(model.getReplElements().size() == 1);
    CHECK(model.getReplElements().at(0).kind == ReplElementKind::Output);
    CHECK(model.getReplElements().at(0).value == QStringLiteral("line1"));
    CHECK(model.getReplElements().at(0).sev == Severity::Info);
    CHECK(lastIndex == 0);
    INewReplElementData b;
    b.output = QStringLiteral("+tail");
    b.sev = Severity::Info;
    model.appendToRepl(b);
    CHECK(model.getReplElements().size() == 1); // 合并，未新增
    CHECK(model.getReplElements().at(0).value == QStringLiteral("line1+tail"));

    // 场景2：已完成行（以 \n 结尾）后追加 → 新元素，不拼接。
    model.removeReplExpressions();
    INewReplElementData done;
    done.output = QStringLiteral("complete\n");
    done.sev = Severity::Info;
    model.appendToRepl(done);
    INewReplElementData next;
    next.output = QStringLiteral("fresh");
    next.sev = Severity::Info;
    model.appendToRepl(next);
    CHECK(model.getReplElements().size() == 2); // "complete\n" / "fresh"（两条独立）

    // 场景3：完全相同行折叠 count++（对位 replModel.ts:345-350）。
    model.removeReplExpressions();
    INewReplElementData same;
    same.output = QStringLiteral("dupe\n"); // 以 \n 收尾，使后续 same 走折叠分支
    same.sev = Severity::Warning;
    model.appendToRepl(same);
    INewReplElementData same2 = same;
    model.appendToRepl(same2);
    CHECK(model.getReplElements().size() == 1);
    CHECK(model.getReplElements().at(0).count == 2);

    // 场景4：expression 优先展示为 variable（无 output）元素（对位 298-305）。
    model.removeReplExpressions();
    INewReplElementData var;
    var.expression = QStringLiteral("x");
    var.sev = Severity::Info;
    model.appendToRepl(var);
    CHECK(model.getReplElements().size() == 1);
    CHECK(model.getReplElements().at(0).kind == ReplElementKind::Variable);
    CHECK(model.getReplElements().at(0).expression.has_value());

    // 场景5：addReplExpression 记录输入 + 结果占位两元素（对位 281-286）。
    model.removeReplExpressions();
    model.addReplExpression(QStringLiteral("1+1"));
    CHECK(model.getReplElements().size() == 2);
    CHECK(model.getReplElements().at(0).kind == ReplElementKind::EvaluationInput);
    CHECK(model.getReplElements().at(1).kind == ReplElementKind::EvaluationResult);
    CHECK(model.getReplElements().at(1).expression.value_or(QString()) == QStringLiteral("1+1"));

    // 场景6：[2J 清屏序列：清掉之前所有元素，只保留其后内容（对位 291-296）。
    INewReplElementData clearData;
    clearData.output = QStringLiteral("old\u001b[2Jfresh");
    clearData.sev = Severity::Info;
    model.appendToRepl(clearData);
    CHECK(model.getReplElements().size() == 1);
    CHECK(model.getReplElements().at(0).value == QStringLiteral("fresh"));

    // 场景7：startGroup/endGroup 分组元素（对位 462/468）。
    model.removeReplExpressions();
    model.startGroup(QStringLiteral("g"), true);
    model.endGroup();
    CHECK(model.getReplElements().size() == 1);
    CHECK(model.getReplElements().at(0).value.contains(QStringLiteral("g")));

    // 场景8：removeReplExpressions 全清（changedIndex=-1，对位 488）。
    model.removeReplExpressions();
    CHECK(model.getReplElements().isEmpty());
    CHECK(lastIndex == -1);
    CHECK(changeCount > 0);
}
