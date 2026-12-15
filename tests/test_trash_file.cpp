// [E1] 系统回收站平台函数（fileActions.h/.cpp）。
// 对位 VSCode 1.148 删除路径：fileCommands.ts deleteFile 默认 useTrash（files.enableTrash=true）。
// Linux 走 gio trash；本机无 gio / 路径不存在时返回 false（调用方降级）。
// 沙箱与 CI 环境差异大，断言按 trashAvailable() 分路。

#include "workbench/contrib/files/browser/fileActions.h"

#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTextStream>

#include "doctest_compat.h"

using nextpilot::plotscope::workbench::files::moveToTrash;
using nextpilot::plotscope::workbench::files::trashAvailable;

namespace {
QString makeTempFile(const QTemporaryDir &dir, const QString &name)
{
    const QString path = dir.filePath(name);
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QTextStream s(&f);
        s << "content";
        f.close();
    }
    return path;
}
} // namespace

TEST_CASE("trashFile: 缺失路径恒返回 false")
{
    CHECK_FALSE(moveToTrash(QStringLiteral("/tmp/__plotscope_missing_404__")));
}

TEST_CASE("trashFile: gio 可用时真实入回收站；不可用时不误删")
{
    if (!trashAvailable())
    {
        // 无 gio 环境下不得真删（降级判断由调用方承担）。
        QTemporaryDir dir;
        const QString path = makeTempFile(dir, QStringLiteral("keep.txt"));
        CHECK_FALSE(moveToTrash(path));
        CHECK(QFile::exists(path));
        return;
    }
    QTemporaryDir dir;
    // 文件：移入回收站后源路径消失。
    const QString file = makeTempFile(dir, QStringLiteral("gone.txt"));
    REQUIRE(moveToTrash(file));
    CHECK_FALSE(QFile::exists(file));
    // 目录：整目录移入回收站。
    const QDir base(dir.path());
    CHECK(base.mkpath(QStringLiteral("subdir")));
    const QString sub = dir.filePath(QStringLiteral("subdir"));
    CHECK(moveToTrash(sub));
    CHECK_FALSE(QFile::exists(sub));
}
