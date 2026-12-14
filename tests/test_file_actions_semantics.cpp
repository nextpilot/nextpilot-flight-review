// [E1] 文件操作命令语义集成验收（fileActions.contribution 的 paste/copyRelativeFilePath 真实行为）。
// 对位 VSCode 1.148 fileCommands.ts pasteFileHandler 语义：
//   ① cut → 粘贴=移动（源删除）；② 目录粘贴=递归复制/移动；③ 重名按 incrementalNaming simple 增量；
//   ④ copyRelativeFilePath=相对树根路径。
// 直接走全局 CommandsRegistry.executeById 驱动真实文件操作（ps_test_main 提供 QApplication）。

#include "platform/commands/common/commands.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/contrib/files/browser/fileActions.contribution.h"

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QTextStream>

#include "doctest_compat.h"

using namespace nextpilot::plotscope::workbench;
namespace ci = nextpilot::plotscope::commands;
namespace inst = nextpilot::plotscope::instantiation;

namespace {
QApplication &app()
{
    static char arg0[] = "test_file_actions_semantics";
    static char *argv[] = {arg0};
    static int argc = 1;
    // 堆分配且不析构：析构推迟到 exit() 会撞悬空子对象（对位 test_context_menu 的处理）。
    static QApplication *instance = new QApplication(argc, argv);
    return *instance;
}

void writeFile(const QDir &dir, const QString &rel, const QString &content)
{
    QFile f(dir.filePath(rel));
    if (f.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QTextStream s(&f);
        s << content;
        f.close();
    }
}

void setKey(const QString &id, const QVariant &value)
{
    ci::contextKeyService().set(ci::ContextKeyScope::View, id, value);
}
} // namespace

TEST_CASE("fileActions.paste: 剪切后粘贴=移动（源删除）")
{
    (void)app();
    const inst::ServicesAccessor accessor;
    files::FileActionsContribution contribution(accessor);

    QTemporaryDir src, dst;
    const QDir s(src.path()), d(dst.path());
    writeFile(s, QStringLiteral("a.txt"), QStringLiteral("hello"));
    setKey(QStringLiteral("explorerResourceFocused"), s.filePath(QStringLiteral("a.txt")));
    // cut/copy handler 按基准语义无返回值（invalid QVariant 即成功），paste 才返回操作结果。
    (void)ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.cut"), {});
    setKey(QStringLiteral("explorerResourceFocused"), d.path());
    CHECK(ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.paste"), {}).isValid());
    CHECK_FALSE(QFile::exists(s.filePath(QStringLiteral("a.txt")))); // 源删除
    CHECK(QFile::exists(d.filePath(QStringLiteral("a.txt"))));       // 目标出现
    // 剪切源已消费：再次粘贴不得产生副本（暂存被清空）。
    const int before = d.entryList(QDir::Files).size();
    (void)ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.paste"), {});
    CHECK(d.entryList(QDir::Files).size() == before);
}

TEST_CASE("fileActions.paste: 复制粘贴保留源；重名按 simple 增量")
{
    (void)app();
    const inst::ServicesAccessor accessor;
    files::FileActionsContribution contribution(accessor);

    QTemporaryDir src, dst;
    const QDir s(src.path()), d(dst.path());
    writeFile(s, QStringLiteral("a.txt"), QStringLiteral("one"));
    setKey(QStringLiteral("explorerResourceFocused"), s.filePath(QStringLiteral("a.txt")));
    (void)ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.copy"), {});
    setKey(QStringLiteral("explorerResourceFocused"), d.path());
    (void)ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.paste"), {});
    CHECK(QFile::exists(s.filePath(QStringLiteral("a.txt")))); // 复制保留源
    CHECK(QFile::exists(d.filePath(QStringLiteral("a.txt"))));
    // 源保持聚焦，重命名聚焦到已粘贴目标并复制第二次 → 命中重名 → "a copy.txt"。
    setKey(QStringLiteral("explorerResourceFocused"), d.filePath(QStringLiteral("a.txt")));
    (void)ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.copy"), {});
    (void)ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.paste"), {});
    CHECK(QFile::exists(d.filePath(QStringLiteral("a copy.txt"))));
    // 第三次 → "a copy 2.txt"。
    (void)ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.paste"), {});
    CHECK(QFile::exists(d.filePath(QStringLiteral("a copy 2.txt"))));
}

TEST_CASE("fileActions.paste: 目录递归复制（含隐藏文件）")
{
    (void)app();
    const inst::ServicesAccessor accessor;
    files::FileActionsContribution contribution(accessor);

    QTemporaryDir src, dst;
    const QDir s(src.path()), d(dst.path());
    CHECK(s.mkpath(QStringLiteral("nested/deep")));
    writeFile(s, QStringLiteral("nested/in.txt"), QStringLiteral("x"));
    writeFile(s, QStringLiteral("nested/deep/out.txt"), QStringLiteral("y"));
    writeFile(s, QStringLiteral("nested/.hidden"), QStringLiteral("z"));
    setKey(QStringLiteral("explorerResourceFocused"), s.filePath(QStringLiteral("nested")));
    (void)ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.copy"), {});
    setKey(QStringLiteral("explorerResourceFocused"), d.path());
    (void)ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.paste"), {});
    CHECK(QFile::exists(d.filePath(QStringLiteral("nested/in.txt"))));
    CHECK(QFile::exists(d.filePath(QStringLiteral("nested/deep/out.txt"))));
    CHECK(QFile::exists(d.filePath(QStringLiteral("nested/.hidden"))));
    CHECK(QFile::exists(s.filePath(QStringLiteral("nested/in.txt")))); // 源保留
}

TEST_CASE("fileActions.paste: 目录不得粘贴进自身子树")
{
    (void)app();
    const inst::ServicesAccessor accessor;
    files::FileActionsContribution contribution(accessor);

    QTemporaryDir src;
    const QDir s(src.path());
    CHECK(s.mkpath(QStringLiteral("outer")));
    writeFile(s, QStringLiteral("outer/x.txt"), QStringLiteral("x"));
    setKey(QStringLiteral("explorerResourceFocused"), s.filePath(QStringLiteral("outer")));
    (void)ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.copy"), {});
    setKey(QStringLiteral("explorerResourceFocused"), s.filePath(QStringLiteral("outer")));
    (void)ci::commandsRegistry().executeById(QStringLiteral("filesExplorer.paste"), {});
    CHECK_FALSE(QFile::exists(s.filePath(QStringLiteral("outer/outer")))); // 拒绝进自身
}

TEST_CASE("fileActions.copyRelativeFilePath: 相对树根路径进剪贴板")
{
    (void)app();
    const inst::ServicesAccessor accessor;
    files::FileActionsContribution contribution(accessor);

    QTemporaryDir root;
    const QDir r(root.path());
    CHECK(r.mkpath(QStringLiteral("sub")));
    writeFile(r, QStringLiteral("sub/b.txt"), QStringLiteral("b"));
    setKey(QStringLiteral("explorerResourceRoot"), root.path());
    setKey(QStringLiteral("explorerResourceFocused"), r.filePath(QStringLiteral("sub/b.txt")));
    (void)ci::commandsRegistry().executeById(QStringLiteral("copyRelativeFilePath"), {});
    CHECK(QGuiApplication::clipboard()->text() == QStringLiteral("sub/b.txt"));
    // 根行 → 根名。
    setKey(QStringLiteral("explorerResourceFocused"), root.path());
    (void)ci::commandsRegistry().executeById(QStringLiteral("copyRelativeFilePath"), {});
    CHECK(QGuiApplication::clipboard()->text() == QFileInfo(root.path()).fileName());
}
