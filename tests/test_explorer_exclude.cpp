// [E2] files.exclude 默认排除表纯函数单测（files.contribution.h）。
// 对位 VSCode 1.148.0 files.contribution.ts 默认表 + explorerViewer.ts FileFilter 的
// "无路径分隔符 glob 匹配 basename" 口径。关键回归：**/.git 不得误伤 .gitignore/.gitconfig。

#include "workbench/contrib/files/browser/files.contribution.h"

#include "doctest_compat.h"

using nextpilot::plotscope::workbench::files::defaultFilesExcludePatterns;
using nextpilot::plotscope::workbench::files::isExcludedByDefaults;
using nextpilot::plotscope::workbench::files::matchesExcludePattern;

TEST_CASE("files.contribution: 默认表逐项命中")
{
    // files.contribution.ts:167-171 六项，逐字（1.148.0 已不含 CVS）。
    const QStringList table = defaultFilesExcludePatterns();
    REQUIRE(table.size() == 6);
    CHECK(table.contains(QStringLiteral("**/.git")));
    CHECK(table.contains(QStringLiteral("**/.svn")));
    CHECK(table.contains(QStringLiteral("**/.hg")));
    CHECK(table.contains(QStringLiteral("**/.jj")));
    CHECK(table.contains(QStringLiteral("**/.DS_Store")));
    CHECK(table.contains(QStringLiteral("**/Thumbs.db")));

    CHECK(isExcludedByDefaults(QStringLiteral(".git")));
    CHECK(isExcludedByDefaults(QStringLiteral(".svn")));
    CHECK(isExcludedByDefaults(QStringLiteral(".hg")));
    CHECK(isExcludedByDefaults(QStringLiteral(".jj")));
    CHECK(isExcludedByDefaults(QStringLiteral(".DS_Store")));
    CHECK(isExcludedByDefaults(QStringLiteral("Thumbs.db")));
}

TEST_CASE("files.contribution: 不误伤同名前缀")
{
    // 基准 glob "**/.git" 精确匹配名字段，不命中更长名字。
    CHECK(!isExcludedByDefaults(QStringLiteral(".gitignore")));
    CHECK(!isExcludedByDefaults(QStringLiteral(".gitconfig")));
    CHECK(!isExcludedByDefaults(QStringLiteral(".gitmodules")));
    CHECK(!isExcludedByDefaults(QStringLiteral(".svnignore")));
    CHECK(!isExcludedByDefaults(QStringLiteral("Thumbs.db.txt")));
    CHECK(!isExcludedByDefaults(QStringLiteral("node_modules")));
    CHECK(!isExcludedByDefaults(QStringLiteral("src")));
}

TEST_CASE("files.contribution: wildcard 匹配口径")
{
    // "**/" 前缀剥离后按 basename 通配；目录命中 = 整棵隐藏（proxy 层语义）。
    CHECK(matchesExcludePattern(QStringLiteral("**/build"), QStringLiteral("build")));
    CHECK(matchesExcludePattern(QStringLiteral("**/*.log"), QStringLiteral("a.log")));
    CHECK(matchesExcludePattern(QStringLiteral("**/*.log"), QStringLiteral("x.y.log")));
    CHECK(!matchesExcludePattern(QStringLiteral("**/*.log"), QStringLiteral("a.txt")));
    CHECK(!matchesExcludePattern(QStringLiteral("**/.git"), QStringLiteral(".gitmodules")));
    // 非 "**/<name>" 形态（带路径分隔符 / 反排除）E2 不支持，返回 false。
    CHECK(!matchesExcludePattern(QStringLiteral("a/.git"), QStringLiteral(".git")));
    CHECK(!matchesExcludePattern(QStringLiteral("!**/.git"), QStringLiteral(".git")));
}
