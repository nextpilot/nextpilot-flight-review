// copyRelativeFilePath 相对路径纯函数（fileActions.h）。
// 对位 VSCode 1.148 fileCommands.ts copyPath(relative=true)：相对 workspace folder 路径；
// 本仓无多根工作区，基=树根（explorerResourceRoot）。
// 根行返回根名；子树内返回 "/" 分隔相对路径；界外回退绝对路径。

#include "workbench/contrib/files/browser/fileActions.h"

#include "doctest_compat.h"

#include <QFileInfo>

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

// 回退值断言口径：实现走 QFileInfo::absoluteFilePath()，返回值是**平台解析后的**绝对路径
// （Windows 上 "/etc/passwd" 会补盘符），故期望值同样取 absoluteFilePath()，只断言语义
// “界外/无根 → 不产相对路径、原样给绝对路径”，不绑死 POSIX 字面量。
TEST_CASE("copyRelativePath: 界外回退绝对路径")
{
    const QString expected = QFileInfo(QStringLiteral("/etc/passwd")).absoluteFilePath();
    CHECK(relativePathForCopy(QStringLiteral("/etc/passwd"), QStringLiteral("/work")) == expected);
}

TEST_CASE("copyRelativePath: 根缺失回退绝对路径")
{
    const QString expected = QFileInfo(QStringLiteral("/work/a.csv")).absoluteFilePath();
    CHECK(relativePathForCopy(QStringLiteral("/work/a.csv"), QString()) == expected);
}
