// [E3 ⑤] 拖拽目标判定纯函数单测（对位基准 fileCommands.ts findValidPasteFileTarget
// 的 drop 分支：文件落点→父目录、目录落点→该目录、空白→树根、自包含防护拒绝）。

#include "workbench/contrib/files/browser/explorerDropTarget.h"

#include <QDir>
#include <QTemporaryDir>

#include "doctest_compat.h"

TEST_CASE("dropTarget: 目录落点=该目录；文件落点=父目录；空白落点=树根")
{
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString root = dir.path();
    REQUIRE(QDir().mkpath(root + QStringLiteral("/A")));
    QFile f(root + QStringLiteral("/F.txt"));
    REQUIRE(f.open(QIODevice::WriteOnly));
    f.close();

    using namespace nextpilot::plotscope::workbench::files;
    CHECK(dropTargetDirFor(root, root + QStringLiteral("/A")) == root + QStringLiteral("/A"));
    CHECK(dropTargetDirFor(root, root + QStringLiteral("/F.txt")) == root);
    CHECK(dropTargetDirFor(root, QString()) == root);
    // 无效根 → 空串（无有效目标）。
    CHECK(dropTargetDirFor(QString(), QString()).isEmpty());
}

TEST_CASE("dropTarget: 自包含防护（目录拖进自己/自己子树拒绝）")
{
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString root = dir.path();
    REQUIRE(QDir().mkpath(root + QStringLiteral("/A/B")));

    using namespace nextpilot::plotscope::workbench::files;
    const QString a = root + QStringLiteral("/A");
    // 自身、子树均拒绝。
    CHECK(dropWouldEnterOwnSubtree(a, a));
    CHECK(dropWouldEnterOwnSubtree(a, root + QStringLiteral("/A/B")));
    // 兄弟目录合法。
    REQUIRE(QDir().mkpath(root + QStringLiteral("/B")));
    CHECK_FALSE(dropWouldEnterOwnSubtree(a, root + QStringLiteral("/B")));

    // findValidDropTarget 聚合：源含 A、目标 A/B → 空串拒绝；目标 /B → 放行。
    const QStringList sources{a + QStringLiteral("/B")};
    CHECK(findValidDropTarget(root, root + QStringLiteral("/A/B"), sources).isEmpty());
    CHECK(findValidDropTarget(root, root + QStringLiteral("/B"), sources) == root + QStringLiteral("/B"));
    // 目标为空 + 树根有效 → 树根。
    CHECK(findValidDropTarget(root, QString(), sources) == root);
}
