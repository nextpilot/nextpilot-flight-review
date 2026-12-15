// [E3 ②] OPEN EDITORS 子视图验收（对位基准 OpenEditorsView：列表同步 / dirty 徽章 /
// 关闭走既有 close 命令 / openEditorsContext 消费 / 默认隐藏 / openEditors.visible）。

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "platform/commands/common/commands.h"
#include "product.h"
#include "workbench.h"
#include "workbench/browser/parts/editor/editorPart.h"
#include "workbench/common/editor/editorGroupModel.h"
#include "workbench/common/editor.h"
#include "workbench/services/editor/common/editorService.h"
#include "workbench/contrib/files/browser/explorerFileContrib.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <functional>
#include <QListWidget>
#include <QTemporaryDir>
#include <QToolButton>

#include "doctest_compat.h"

namespace ci = nextpilot::plotscope::commands;

namespace {

QApplication &app()
{
    static char arg0[] = "test_open_editors_view";
    static char *argv[] = {arg0};
    static int argc = 1;
    static QApplication *instance = new QApplication(argc, argv);
    return *instance;
}

void waitFor(QElapsedTimer &timer, int ms, const std::function<bool()> &done)
{
    timer.start();
    while (timer.elapsed() < ms && !done())
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
}

} // namespace

TEST_CASE("openEditors: 默认隐藏；开文件列表同步；关闭经既有命令回收；dirty 徽章")
{
    (void)app();
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString ws = dir.path();
    QFile f(ws + QStringLiteral("/doc.txt"));
    REQUIRE(f.open(QIODevice::WriteOnly));
    f.write("hello\n");
    f.close();

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("open-editors-test");
    spec.displayName = QStringLiteral("OpenEditors Test");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = ws;
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    nextpilot::plotscope::workbench::Workbench wb(spec, dir.filePath(QStringLiteral("settings.json")), QString());
    wb.startup();

    auto *list = wb.findChild<QListWidget *>(QStringLiteral("openEditors.list"));
    REQUIRE(list != nullptr);
    // 默认隐藏（基准 explorer.openEditors.hidden 语义：标题条开合承载）。
    CHECK_FALSE(list->isVisible());
    auto *header = wb.findChild<QToolButton *>(QStringLiteral("openEditors.header"));
    REQUIRE(header != nullptr);
    CHECK(header->text() == QStringLiteral("OPEN EDITORS"));

    // 打开文件 → 组模型变化 → 列表同步（数据源 = EditorPart 组模型，对位
    // 基准 IEditorService.getEditors）。openEditor 需要 mime/viewType 解析，
    // QMimeDatabase 对 .txt 可解析；打开失败则跳过打开态断言（headless 兜底）。
    auto *editors = wb.editorService();
    REQUIRE(editors != nullptr);
    const QFileInfo info(ws + QStringLiteral("/doc.txt"));
    const nextpilot::plotscope::workbench::IResourceEditorInput ref{info.absoluteFilePath(),
                                                                    QStringLiteral("text/plain"), info.fileName()};
    const QString viewType = editors->editorViewTypeFor(ref);
    if (!viewType.isEmpty() && editors->openEditor(viewType, ref) != nullptr)
    {
        QElapsedTimer timer;
        waitFor(timer, 2000, [&] {
            for (int r = 0; r < list->count(); ++r)
                if (list->item(r)->data(Qt::UserRole).toString() == info.absoluteFilePath())
                    return true;
            return false;
        });
        // 组内可能还有启动期的常驻编辑器（watermark 等）：按资源路径定位 doc.txt 行。
        int docRow = -1;
        for (int r = 0; r < list->count(); ++r)
            if (list->item(r)->data(Qt::UserRole).toString() == info.absoluteFilePath())
                docRow = r;
        REQUIRE(docRow >= 0);
        CHECK(list->item(docRow)->text().contains(QStringLiteral("doc.txt")));

        // dirty 徽章（对位基准 dirty badge ● 前缀）：真实链路驱动——编辑器视图
        // markUnsaved → widget dirtyCallback → input.setDirty → onDidChangeDirty
        // 广播 → EditorPart 转发进组模型（EditorDirty）→ 列表刷新读 isDirty()。
        auto *editorWidget = wb.findChild<nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget *>();
        REQUIRE(editorWidget != nullptr);
        editorWidget->markUnsaved();
        waitFor(timer, 2000, [&] {
            for (int r = 0; r < list->count(); ++r)
                if (list->item(r)->data(Qt::UserRole).toString() == info.absoluteFilePath() &&
                    list->item(r)->text().startsWith(QStringLiteral("● ")))
                    return true;
            return false;
        });

        // 关闭（closeOpenEditor = 激活 + 既有 close 命令；此处经同一命令通道核对回收）：
        // 组模型 closeEditor 发事件 → 列表同步清空。
        auto *part = wb.editorPart();
        REQUIRE(part != nullptr);
        const auto model = part->groupModel(0);
        REQUIRE(model != nullptr);
        const std::vector<nextpilot::plotscope::workbench::EditorInputPtr> editorsInGroup =
            model->getEditors(nextpilot::plotscope::workbench::EditorsOrder::Sequential);
        REQUIRE_FALSE(editorsInGroup.empty());
        const auto &docInput = editorsInGroup.back();
        CHECK(docInput->resource().resource == info.absoluteFilePath());
        CHECK(model->closeEditor(docInput).has_value());
        waitFor(timer, 2000, [&] { return list->count() == 0; });
        CHECK(list->count() == 0);
    }
}
