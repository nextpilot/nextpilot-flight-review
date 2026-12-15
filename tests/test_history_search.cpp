// IHistoryService 导航历史 + SearchService 真实文本搜索验收（doctest，对位 VSCode 1.148.0）。
// 覆盖：
//   1. HistoryService 入栈/goBack/goForward/截断 forward 分支（对位 historyService.ts 导航栈）；
//   2. reopenLastClosedEditor 重开最近关闭（对位 history.ts:92）；
//   3. removeFromHistory/clear/clearRecentlyOpened（对位 history.ts:102/136/141）；
//   4. SearchService.textSearch 本地文本引擎逐行匹配（正则/大小写/词边界/limitHit/缓存）；
//   5. registerSearchResultProvider 按 scheme 登记 + IDisposable 撤销（对位 searchService.ts:49-72）。
// 契约均对位基准公开契约，测试只经公开 API 断言。

#include "doctest/doctest.h"

#include "workbench/services/history/browser/historyService.h"
#include "workbench/services/search/common/searchService.h"
#include "workbench/services/editor/common/editorService.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTextStream>

namespace {

using namespace nextpilot::plotscope;
using namespace nextpilot::plotscope::workbench;

// 测试用 IEditorService：记录 openEditor 调用，返回哑视图指针（只验导航栈行为，不建真实 QWidget）。
class FakeEditorService final : public IEditorService
{
public:
    QList<IWebviewEditor> customEditors() const override { return {}; }
    QString editorViewTypeFor(const IResourceEditorInput &) const override
    {
        return QStringLiteral("workbench.editor.text");
    }
    CustomTextEditorProvider *providerFor(const QString &) const override { return nullptr; }
    QWidget *openEditor(const QString &viewType, const IResourceEditorInput &ref) override
    {
        opened.append({viewType, ref});
        // 返回非空哨兵（不真建 QWidget，导航栈只看成功与否）。
        return reinterpret_cast<QWidget *>(0x1);
    }
    bool refForView(QWidget *, QString *, IResourceEditorInput *) const override { return false; }
    bool save(const EditorInputPtr &) override { return true; }
    EditorInputPtr saveAs(const EditorInputPtr &, const IResourceEditorInput &) override { return nullptr; }

    struct Opened
    {
        QString viewType;
        IResourceEditorInput ref;
    };
    QList<Opened> opened;
};

IResourceEditorInput ref(const QString &path)
{
    return IResourceEditorInput{path, QStringLiteral("text/plain"), path.section(QLatin1Char('/'), -1)};
}

} // namespace

TEST_CASE("history: 入栈与 goBack/goForward 重开目标")
{
    auto &svc = HistoryService::instance();
    svc.clear();
    FakeEditorService editors;
    svc.setEditorService(&editors);

    svc.notifyOpened("workbench.editor.text", ref("/a.lua"));
    svc.notifyOpened("workbench.editor.text", ref("/b.lua"));
    svc.notifyOpened("workbench.editor.text", ref("/c.lua"));
    CHECK(svc.getHistory().size() == 3);

    CHECK(svc.goBack());
    REQUIRE(editors.opened.size() == 1);
    CHECK(editors.opened.last().ref.resource == "/b.lua");

    CHECK(svc.goForward());
    REQUIRE(editors.opened.size() == 2);
    CHECK(editors.opened.last().ref.resource == "/c.lua");

    svc.clear();
}

TEST_CASE("history: 后退后新入栈截断 forward 分支")
{
    auto &svc = HistoryService::instance();
    svc.clear();
    FakeEditorService editors;
    svc.setEditorService(&editors);

    svc.notifyOpened("v", ref("/a"));
    svc.notifyOpened("v", ref("/b"));
    svc.notifyOpened("v", ref("/c"));
    CHECK(svc.goBack());              // 光标到 /b
    CHECK(svc.goBack());              // 光标到 /a
    svc.notifyOpened("v", ref("/d")); // 新导航截断 /b /c
    CHECK(svc.getHistory().size() == 2);
    CHECK(svc.getHistory().last().ref.resource == "/d");
    CHECK_FALSE(svc.goForward()); // forward 分支已截断

    svc.clear();
}

TEST_CASE("history: reopenLastClosedEditor 与 clearRecentlyOpened")
{
    auto &svc = HistoryService::instance();
    svc.clear();
    svc.clearRecentlyOpened();
    FakeEditorService editors;
    svc.setEditorService(&editors);

    svc.notifyClosed("v", ref("/gone.lua"));
    CHECK(svc.reopenLastClosedEditor());
    REQUIRE(editors.opened.size() == 1);
    CHECK(editors.opened.last().ref.resource == "/gone.lua");
    CHECK_FALSE(svc.reopenLastClosedEditor()); // 队列已空

    svc.notifyClosed("v", ref("/x.lua"));
    svc.clearRecentlyOpened();
    CHECK_FALSE(svc.reopenLastClosedEditor());

    svc.clear();
}

TEST_CASE("history: removeFromHistory / getLastActiveFile")
{
    auto &svc = HistoryService::instance();
    svc.clear();
    FakeEditorService editors;
    svc.setEditorService(&editors);
    svc.setWorkspaceFolderProvider([]() { return QStringLiteral("/ws"); });

    svc.notifyOpened("v", ref("/a.lua"));
    svc.notifyOpened("v", ref("/b.lua"));
    CHECK(svc.getLastActiveFile("file") == "/b.lua");
    CHECK(svc.getLastActiveWorkspaceRoot("file") == "/ws");

    svc.removeFromHistory(ref("/b.lua"));
    CHECK(svc.getHistory().size() == 1);
    CHECK(svc.getLastActiveFile("file") == "/a.lua");

    svc.clear();
}

TEST_CASE("search: textSearch 本地文本引擎逐行匹配与缓存")
{
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.path() + QStringLiteral("/sample.txt");
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream s(&f);
        s << "alpha beta\n"
          << "ALPHA gamma\n"
          << "delta beta\n";
    }

    auto &svc = SearchService::instance();
    ISearchQuery q;
    q.type = QueryType::Text;
    q.folderQueries << dir.path();
    q.filePattern = QStringLiteral(".txt");
    q.contentPattern.pattern = QStringLiteral("beta");
    q.contentPattern.isCaseSensitive = false;

    const ISearchComplete first = svc.textSearch(q);
    CHECK(first.results.size() == 2); // alpha beta + delta beta
    CHECK(first.results.first().lineNumber == 1);
    CHECK(first.results.last().lineNumber == 3);

    // 大小写敏感：只匹配小写 beta 一处行首? 实为两处均小写 → 仍 2；改用 ALPHA 验证敏感。
    q.contentPattern.pattern = QStringLiteral("alpha");
    q.contentPattern.isCaseSensitive = true;
    const ISearchComplete sensitive = svc.textSearch(q);
    CHECK(sensitive.results.size() == 1); // 仅 "alpha beta"
    CHECK(sensitive.results.first().lineNumber == 1);

    // 缓存命中后 clearCache 全清，再查仍得到相同结果（证明 clearCache 有真实对象）。
    svc.clearCache(QString());
    const ISearchComplete after = svc.textSearch(q);
    CHECK(after.results.size() == 1);
}

TEST_CASE("search: registerSearchResultProvider 登记与 IDisposable 撤销")
{
    class FakeProvider final : public ISearchResultProvider
    {
    public:
        ISearchComplete textSearch(const ISearchQuery &) override
        {
            ISearchComplete c;
            ISearchResult r;
            r.resource = QStringLiteral("custom://hit");
            c.results.append(r);
            return c;
        }
        ISearchComplete fileSearch(const ISearchQuery &) override { return {}; }
    } provider;

    auto &svc = SearchService::instance();
    CHECK(svc.schemeHasFileSearchProvider("file"));         // 内置 file scheme
    CHECK_FALSE(svc.schemeHasFileSearchProvider("custom")); // 未登记 file provider 前不含 custom

    auto token = svc.registerSearchResultProvider(QStringLiteral("custom"), SearchProviderType::Text, &provider);
    REQUIRE(token != nullptr);

    // 对位基准 getSchemesInQuery：folderQuery 带 custom: scheme → 分派给 custom text provider。
    ISearchQuery q;
    q.type = QueryType::Text;
    q.folderQueries << QStringLiteral("custom://root");
    q.contentPattern.pattern = QStringLiteral("anything");
    const ISearchComplete with = svc.textSearch(q);
    REQUIRE(with.results.size() == 1);
    CHECK(with.results.first().resource == "custom://hit");

    token->dispose();
    // 撤销后回退到本地引擎（custom scheme 无本地文件 → 空结果）
    const ISearchComplete after = svc.textSearch(q);
    CHECK(after.results.isEmpty());
    // 幂等撤销
    token->dispose();
}

TEST_CASE("search: 缓存键覆盖大小写开关，include/exclude glob 生效")
{
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString textPath = dir.path() + QStringLiteral("/sample.txt");
    const QString logPath = dir.path() + QStringLiteral("/sample.log");
    {
        QFile f(textPath);
        REQUIRE(f.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream s(&f);
        s << "alpha beta\n" << "ALPHA gamma\n";
    }
    {
        QFile f(logPath);
        REQUIRE(f.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream s(&f);
        s << "alpha beta\n";
    }

    auto &svc = SearchService::instance();
    svc.clearCache(QString());
    ISearchQuery q;
    q.type = QueryType::Text;
    q.folderQueries << dir.path();
    q.filePattern = QStringLiteral("*.txt"); // 通配写法：此前被直接跳过，形同虚设
    q.contentPattern.pattern = QStringLiteral("alpha");

    // *.txt 通配生效 → 只扫 sample.txt，不扫 sample.log（两文件都含 alpha）。
    const ISearchComplete glob = svc.textSearch(q);
    CHECK(glob.results.size() == 2); // alpha beta + ALPHA gamma

    // 缓存键必须含 isCaseSensitive：同一 pattern 只翻大小写开关，结果应从 2 变 1。
    // 旧缓存键漏此字段 → 第二次命中第一次缓存仍返回 2（回归点）。
    q.contentPattern.isCaseSensitive = true;
    const ISearchComplete sensitive = svc.textSearch(q);
    CHECK(sensitive.results.size() == 1); // 仅 "alpha beta"

    // exclude glob 真正参与过滤：排除 *.txt 后只剩 sample.log，命中 1 条。
    // 若 exclude 未生效，会命中 sample.txt(2) + sample.log(1) = 3 条（回归点）。
    svc.clearCache(QString());
    q.contentPattern.isCaseSensitive = false;
    q.filePattern.clear();
    q.excludePattern = QStringLiteral("*.txt");
    const ISearchComplete excluded = svc.textSearch(q);
    CHECK(excluded.results.size() == 1);
}

TEST_CASE("history: GoScope 分栈导航（EditorGroup 只跨本组 / Default 全局）")
{
    auto &svc = HistoryService::instance();
    svc.clear();
    FakeEditorService editor;
    svc.setEditorService(&editor);

    // 模拟两个编辑器组：入栈时按 currentGroup 记录 groupKey。
    QString currentGroup = QStringLiteral("g1");
    svc.setScopeKeyProvider([&currentGroup]() { return currentGroup; });

    // g1 三条：/a /b /c；g2 一条：/x（在 g2 时入栈）。
    svc.notifyOpened("v", ref("/g1/a"));
    svc.notifyOpened("v", ref("/g1/b"));
    svc.notifyOpened("v", ref("/g1/c"));
    currentGroup = QStringLiteral("g2");
    svc.notifyOpened("v", ref("/g2/x")); // 游标现在在 /g2/x（index 3）

    // Default：全局栈 —— goBack 命中紧邻的 /g1/c（跨组）。
    CHECK(svc.goBack(GoFilter::None, GoScope::Default));
    CHECK(editor.opened.last().ref.resource == QStringLiteral("/g1/c"));

    // 回到 g2 栈顶，切到 EditorGroup scope —— goBack 应跳过 g1 条目，找不到本组更早项。
    CHECK(svc.goLast(GoFilter::None, GoScope::Default)); // 游标回 /g2/x
    currentGroup = QStringLiteral("g2");
    editor.opened.clear();
    CHECK_FALSE(svc.goBack(GoFilter::None, GoScope::EditorGroup)); // g2 只有一条，无更早同组项
    CHECK(editor.opened.isEmpty());

    // g1 内 EditorGroup scope：从 /g1/c goBack 命中 /g1/b（同组）。
    currentGroup = QStringLiteral("g1");
    CHECK(svc.goLast(GoFilter::None, GoScope::Default)); // 游标到 /g2/x（全局栈尾）
    // 先把游标移到 /g1/c（Default goBack 一步）
    CHECK(svc.goBack(GoFilter::None, GoScope::Default)); // → /g1/c
    currentGroup = QStringLiteral("g1");
    editor.opened.clear();
    CHECK(svc.goBack(GoFilter::None, GoScope::EditorGroup)); // → /g1/b（同组更早）
    CHECK(editor.opened.last().ref.resource == QStringLiteral("/g1/b"));

    // 恢复默认（无 scope key provider），避免跨测试残留。
    svc.setScopeKeyProvider({});
    svc.clear();
}

TEST_CASE("history: goPrevious 在最近两导航点间 toggle（对位 historyService.ts:1944）")
{
    auto &svc = HistoryService::instance();
    svc.clear();
    FakeEditorService editor;
    svc.setEditorService(&editor);

    // 入栈 /a /b /c，游标停在 /c。
    svc.notifyOpened("v", ref("/a"));
    svc.notifyOpened("v", ref("/b"));
    svc.notifyOpened("v", ref("/c"));

    // 先 goBack 到 /b，建立 previousIndex=/c。
    REQUIRE(svc.goBack());
    CHECK(editor.opened.last().ref.resource == QStringLiteral("/b"));

    // navigateLast 命令的执行体是 goPrevious：应 toggle 回 /c，而非 goLast 跳栈尾。
    REQUIRE(svc.goPrevious());
    CHECK(editor.opened.last().ref.resource == QStringLiteral("/c"));

    // 再次 goPrevious：toggle 回 /b（回归点——若误调 goLast 会再次跳到 /c）。
    REQUIRE(svc.goPrevious());
    CHECK(editor.opened.last().ref.resource == QStringLiteral("/b"));

    // 单例不拥有 IEditorService 裸指针：测试结束前断开，避免悬空影响后续测试。
    svc.setEditorService(nullptr);
    svc.clear();
}
