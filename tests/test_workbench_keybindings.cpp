// 快捷键归属回归：键位必须由全局派发载体独占，不能被 UI 呈现面的 QAction 抢走。
// 背景（真实缺陷）：TitlebarPart 给每个 ribbon 按钮的 QAction 设了 command 的 shortcut，
// 而 Workbench::rebuildKeybindingActions 用「已被占用的 sequence」做去重，于是这些命令的
// 全局派发 QAction 根本没建，快捷键只在对应按钮所在的 ribbon 页当前可见时才有反应。
// 本用例把「一个 sequence 只允许一个 WindowShortcut 持有者，且必须是 command.action.*」钉死。

#include "workbench.h"
#include "product.h"

#include <QAction>
#include <QApplication>
#include <QKeySequence>

#include <cstdio>

#include "doctest_compat.h"

namespace {

struct Owner
{
    QString objectName;
    Qt::ShortcutContext context;
    bool enabled = false;
};

QList<Owner> ownersOf(QWidget *window, const QString &sequence)
{
    QList<Owner> owners;
    const QString normalized = QKeySequence(sequence).toString(QKeySequence::PortableText);
    for (QAction *action : window->findChildren<QAction *>())
    {
        if (action->shortcut().isEmpty())
            continue;
        if (action->shortcut().toString(QKeySequence::PortableText) != normalized)
            continue;
        owners.append(Owner{action->objectName(), action->shortcutContext(), action->isEnabled()});
    }
    return owners;
}

} // namespace

TEST_CASE("keyboard shortcut has exactly one global dispatcher")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static char _arg0[] = "workbench-keybindings-test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication qtApp(_argc, _argv);

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("keybindings-test");
    spec.displayName = QStringLiteral("Keybindings Test");
    spec.workspaceFolder = QStringLiteral("/tmp/ps-workspace-root");

    nextpilot::plotscope::workbench::Workbench workbench(spec, QString(), QStringLiteral("/tmp/ps-extensions-root"));
    workbench.startup();

    // 三条键位覆盖不同 ribbon 页上的按钮：视图页（左栏/底部面板）与开始页（命令面板）。
    // 末四条为 B1 回归：保存/另存为/转到行/转到符号此前只在 declareShell 写了展示元数据，
    // 未进 KeybindingsRegistry，窗口内无全局派发持有者，键盘静默失效。
    const QStringList sequences = {
        QStringLiteral("Ctrl+B"),       // 视图页 · 显示/隐藏左栏
        QStringLiteral("Ctrl+J"),       // 视图页 · 显示/隐藏底部面板
        QStringLiteral("Ctrl+Shift+P"), // 开始页 · 命令面板
        QStringLiteral("Ctrl+,"),       // 首选项 · 打开设置（逗号是键名，不是和弦分隔符）
        QStringLiteral("Ctrl+S"),       // B1 · 保存（files.save）
        QStringLiteral("Ctrl+Shift+S"), // B1 · 另存为（files.saveAs）
        QStringLiteral("Ctrl+G"),       // B1 · 转到行（gotoLine）
        QStringLiteral("Ctrl+Shift+O"), // B1 · 转到符号（gotoSymbol）
    };

    for (const QString &sequence : sequences)
    {
        const auto owners = ownersOf(&workbench, sequence);
        fprintf(stdout, "[info] %s 的持有者 %d 个:\n", qPrintable(sequence), int(owners.size()));
        for (const auto &owner : owners)
            fprintf(stdout, "        %s context=%d enabled=%d\n", qPrintable(owner.objectName), int(owner.context),
                    int(owner.enabled));

        // 恰有一个持有者，且是全局派发载体（objectName = command.action.<id>）。
        CHECK(owners.size() == 1);
        if (owners.size() == 1)
        {
            CHECK(owners.first().objectName.startsWith(QStringLiteral("command.action.")));
            CHECK(owners.first().context == Qt::WindowShortcut);
        }
    }

    fprintf(stdout, "[ok] 快捷键归属检查完成\n");
}
