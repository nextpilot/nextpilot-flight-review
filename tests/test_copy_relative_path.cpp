// [E1] copyRelativeFilePath 相对路径纯函数（copyRelativePath.h）。
// 对位 VSCode 1.148 fileCommands.ts copyPath(relative=true)：相对 workspace folder 路径；
// 本仓无多根工作区，基=树根（explorerResourceRoot）。
// 根行返回根名；子树内返回 "/" 分隔相对路径；界外回退绝对路径。

#include "workbench/contrib/files/browser/copyRelativePath.h"

#include "doctest_compat.h"

using nextpilot::plotscope::workbench::files::relativePathForCopy;

TEST_CASE("copyRelativePath: 根行返回根名")
{
    CHECK(relativePathForCopy(QStringLiteral("/work"), QStringLiteral("/work")) == QStringLiteral("work"));
}

TEST_CASE("copyRelativePath: 根下文件返回相对路径")
{
    CHECK(relativePathForCopy(QStringLiteral("/work/a.csv"), QStringLiteral("/work")) == QStringLiteral("a.csv"));
    CHECK(relativePathForCopy(QStringLiteral("/work/sub/dir/b.txt"), QStringLiteral("/work")) ==
          QStringLiteral("sub/dir/b.txt"));
}

TEST_CASE("copyRelativePath: 界外回退绝对路径")
{
    CHECK(relativePathForCopy(QStringLiteral("/etc/passwd"), QStringLiteral("/work")) == QStringLiteral("/etc/passwd"));
}

TEST_CASE("copyRelativePath: 根缺失回退绝对路径")
{
    CHECK(relativePathForCopy(QStringLiteral("/work/a.csv"), QString()) == QStringLiteral("/work/a.csv"));
}
