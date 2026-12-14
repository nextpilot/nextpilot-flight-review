// [E1] paste 目标名增量命名纯函数（pasteTargetName.h）。
// 对位 VSCode 1.148 fileActions.ts:355 incrementFileName（explorer.incrementalNaming 默认 simple 模式）：
//   name(.txt)         => name copy(.txt)
//   name copy(.txt)    => name copy 2(.txt)
//   name copy 5(.txt)  => name copy 6(.txt)
// 目录无扩展名概念，整名作为前缀；dotfile（".env"）无扩展名。
// 纯函数测试，offscreen 稳定。

#include "workbench/contrib/files/browser/pasteTargetName.h"

#include "doctest_compat.h"

using nextpilot::plotscope::workbench::files::incrementFileName;

TEST_CASE("pasteTargetName: 无冲突名追加 copy（基准样例）")
{
    CHECK(incrementFileName(QStringLiteral("file.txt"), false) == QStringLiteral("file copy.txt"));
    CHECK(incrementFileName(QStringLiteral("file"), false) == QStringLiteral("file copy"));
    CHECK(incrementFileName(QStringLiteral("dir"), true) == QStringLiteral("dir copy"));
}

TEST_CASE("pasteTargetName: copy 序列继续递增（基准样例）")
{
    CHECK(incrementFileName(QStringLiteral("file copy.txt"), false) == QStringLiteral("file copy 2.txt"));
    CHECK(incrementFileName(QStringLiteral("file copy 5.txt"), false) == QStringLiteral("file copy 6.txt"));
    CHECK(incrementFileName(QStringLiteral("dir copy"), true) == QStringLiteral("dir copy 2"));
    CHECK(incrementFileName(QStringLiteral("dir copy 3"), true) == QStringLiteral("dir copy 4"));
}

TEST_CASE("pasteTargetName: 多段扩展名只取最后一段（对位 extname）")
{
    CHECK(incrementFileName(QStringLiteral("a.b.c"), false) == QStringLiteral("a.b copy.c"));
}

TEST_CASE("pasteTargetName: dotfile 视为无扩展名（对位 extname('.env')=='')")
{
    CHECK(incrementFileName(QStringLiteral(".env"), false) == QStringLiteral(".env copy"));
}

TEST_CASE("pasteTargetName: 'copy 0' 退回无序号名（对位基准 number===0 分支）")
{
    CHECK(incrementFileName(QStringLiteral("file copy 0.txt"), false) == QStringLiteral("file copy.txt"));
}
