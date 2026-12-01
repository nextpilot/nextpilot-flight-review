// minimal 工作台基线：零业务扩展下壳服务、设置入口与真实 settings 落盘/恢复。
#include "Workbench.h"
#include "WorkbenchStarter.h"
#include "ProductConfiguration.h"
#include "parts/activitybar/ActivitybarPart.h"
#include "parts/editor/EditorPart.h"
#include "parts/titlebar/TitlebarPart.h"
#include "parts/Layout.h"
#include "ActivityBar.h"
#include "workbench/common/include/IEditorService.h"
#include "workbench/contrib/settings/browser/MinimalConfigurationService.h"
#include "workbench/contrib/settings/browser/SettingsEditorWidget.h"
#include "workbench/contrib/quickaccess/browser/FuzzyScore.h"
#include "workbench/contrib/files/browser/TextFileEditor.h"
#include "workbench/common/editor/ResourceRef.h"

#include <QApplication>
#include <QFile>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QToolButton>

#include <cstdio>
#include <cstdlib>

#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            fprintf(stderr, "[FAIL] %s:%d  %s\n", __FILE__, __LINE__, #cond);                                          \
            std::exit(1);                                                                                              \
        }                                                                                                              \
    } while (0)

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    using namespace nextpilot::plotscope;
    using namespace nextpilot::plotscope::workbench;

    // A0-M7j 目标一：模糊打分。连续/前缀命中分更高；子序列跳字分低；不匹配返回 -1。
    {
        using nextpilot::plotscope::workbench::scoreFuzzy;
        const QString exact = QStringLiteral("settings");
        CHECK(scoreFuzzy(QStringLiteral("sett"), exact) >= 0);
        CHECK(scoreFuzzy(QStringLiteral("zzzz"), exact) < 0);
        // 全串连续命中 > 仅子序列命中
        CHECK(scoreFuzzy(QStringLiteral("settings"), exact) > scoreFuzzy(QStringLiteral("sgs"), exact));
        // 命令 id 全串命中（大小写不敏感）应得正分
        CHECK(scoreFuzzy(QStringLiteral("OPENSETTINGS"), QStringLiteral("workbench.action.openSettings")) >= 0);
        // 子序列弱匹配（gap 很大）仍为正分：-1 是唯一的不匹配哨兵
        CHECK(scoreFuzzy(QStringLiteral("opn"), QStringLiteral("workbench.action.openSettings")) >= 0);
        // 空 query 记 0 分（展示全部）
        CHECK(scoreFuzzy(QString(), exact) == 0);
    }

    product::ProductConfiguration spec;
    spec.id = QStringLiteral("minimal-test");
    spec.displayName = QStringLiteral("Minimal Test");

    QTemporaryDir dir;
    CHECK(dir.isValid());
    // A0-M7j "%" 文件搜索的 workspace 根：放两个带符号的文件供扫描。
    spec.workspaceFolder = dir.path();
    const QString symbolsPath = dir.filePath(QStringLiteral("sample.cpp"));
    {
        QFile f(symbolsPath);
        CHECK(f.open(QIODevice::WriteOnly));
        QByteArray content =
            "int add(int a, int b) {\n  return a + b;\n}\nclass Config {\npublic:\n  void setupUi();\n};\n";
        while (content.count('\n') < 50) // 补足到 50 行，供 :42 跳转测试。
            content.append("// fill line\n");
        f.write(content);
        f.close();
    }
    const QString settingsPath = dir.filePath(QStringLiteral("settings.json"));

    {
        WorkbenchStarter starter(spec, settingsPath);
        starter.startup();
        auto *window = starter.workbench();
        CHECK(window->viewsService() != nullptr);
        CHECK(window->editorService() != nullptr);
        CHECK(window->titlebarPart() != nullptr);
        CHECK(window->titlebarPart()->bar() != nullptr);
        CHECK(window->titlebarPart()->visibleRibbonPageLabels() ==
              QStringList({QStringLiteral("开始"), QStringLiteral("文件"), QStringLiteral("视图")}));
        CHECK(window->titlebarPart()->action(QStringLiteral("file.settings")) != nullptr);
        CHECK(window->titlebarPart()->action(QStringLiteral("app.action.toggleTheme")) != nullptr);

        // 活动栏齿轮必须从空工作台直接打开 settings 页签（不靠其它入口预热）。
        // 视图尚未创建时 ADS 懒建，先建立壳骨架，等价真实启动时的视图装配点。
        CHECK(window->layout() != nullptr);
        window->layout()->dockHost(window, window->editorPart());
        CHECK(window->activitybarPart()->bar() != nullptr);
        auto *gear = window->activitybarPart()->bar()->findChild<QToolButton *>(QStringLiteral("activity.settings"));
        CHECK(gear != nullptr);
        gear->click();
        CHECK(window->editorPart()->widgets().size() == 1);
        auto *gearPage = qobject_cast<settings::SettingsEditorWidget *>(window->editorPart()->widgets().first());
        CHECK(gearPage != nullptr);

        QString error;
        CHECK(window->invokeCommand(QStringLiteral("preferences.open"), &error));

        ResourceRef ref{QStringLiteral("settings:"), QStringLiteral("application/json"), QStringLiteral("设置")};
        auto *page = window->editorService()->openEditor(QStringLiteral("workbench.editor.settings2"), ref);
        CHECK(page != nullptr);
        CHECK(page == gearPage);
        auto *pageAgain = window->editorService()->openEditor(QStringLiteral("workbench.editor.settings2"), ref);
        CHECK(pageAgain == page); // 同一 ResourceRef 必须复用页签，不新建

        settings::SettingsEditorWidget *editor = nullptr;
        editor = qobject_cast<settings::SettingsEditorWidget *>(page);
        CHECK(editor != nullptr);
        CHECK(editor->visibleSettingCount() > 0);
        CHECK(editor->layerHintOf(QStringLiteral("app/theme")) == QStringLiteral("默认"));
        CHECK(!editor->focusSection(QStringLiteral("missing.group")));
        CHECK(editor->focusDiagnostic().contains(QStringLiteral("未找到")));
        CHECK(editor->focusSection(QStringLiteral("core.settings")));
        CHECK(editor->visibleSettingCount() > 0); // 组内无 category 也不能被过滤成空

        // 分层写入不再互相冒充：workspace/document 各自落层，application 作用域不参与合并。
        settings::MinimalConfigurationService layered(window->configuration());
        layered.setWorkspaceValue(QStringLiteral("app/startup.recovery"), QStringLiteral("off"));
        layered.setDocumentValue(QStringLiteral("app/startup.recovery"), QStringLiteral("full"));
        const auto layeredInspect = layered.inspect(QStringLiteral("app/startup.recovery"));
        CHECK(!layeredInspect.user.set);
        CHECK(layeredInspect.workspace.set);
        CHECK(layeredInspect.document.set);
        CHECK(layered.effectiveValue(QStringLiteral("app/startup.recovery")).toString() == QStringLiteral("layout"));
        layered.reset(QStringLiteral("app/startup.recovery"));
        const auto resetInspect = layered.inspect(QStringLiteral("app/startup.recovery"));
        CHECK(!resetInspect.workspace.set);
        CHECK(!resetInspect.document.set);
        editor->setSettingValue(QStringLiteral("app/theme"), QStringLiteral("dark"));
        CHECK(editor->layerHintOf(QStringLiteral("app/theme")) == QStringLiteral("user"));

        window->close();
    }

    CHECK(QFile::exists(settingsPath));
    QFile file(settingsPath);
    CHECK(file.open(QIODevice::ReadOnly));
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    CHECK(root.value(QStringLiteral("app/theme")).toString() == QStringLiteral("dark"));
    // 窗口状态属于 Workspace 层：几何 / ADS 布局 / Ribbon 页签必须真实落盘。
    CHECK(root.contains(QStringLiteral("ws/window/state")));
    const QJsonObject windowState =
        QJsonDocument::fromJson(root.value(QStringLiteral("ws/window/state")).toString().toUtf8()).object();
    CHECK(!windowState.value(QStringLiteral("windowGeometry")).toString().isEmpty());
    CHECK(!windowState.value(QStringLiteral("adsLayout")).toString().isEmpty());
    CHECK(windowState.contains(QStringLiteral("ribbonPage")));

    {
        WorkbenchStarter starter(spec, settingsPath);
        starter.startup();
        auto *window = starter.workbench();
        CHECK(window->configuration().value(QStringLiteral("app/theme")).toString() == QStringLiteral("dark"));

        // 命令面板：Ctrl+Shift+P 预填 ">" 进入命令 provider（A0-M7j 目标二）。
        window->showCommandPalette();
        auto *palette = window->commandPalette();
        CHECK(palette != nullptr);
        CHECK(palette->mode() == QStringLiteral("commands"));
        CHECK(palette->query().startsWith(QStringLiteral(">")));
        // setQuery 只改搜索词、保留当前前缀：仍是命令模式，能命中 openSettings。
        palette->setQuery(QStringLiteral("打开设置"));
        CHECK(palette->query().startsWith(QStringLiteral(">")));
        CHECK(palette->visibleIds().contains(QStringLiteral("workbench.action.openSettings")));
        CHECK(palette->activateCurrent());
        CHECK(window->editorPart()->widgets().size() == 1);
        CHECK(qobject_cast<settings::SettingsEditorWidget *>(window->editorPart()->widgets().first()) != nullptr);

        // Ctrl+P 走 default provider（快速切换），删掉前缀回退 default。
        window->showQuickSwitch();
        CHECK(palette->mode() == QStringLiteral("quick"));
        CHECK(!palette->query().startsWith(QStringLiteral(">")));

        // ":" 进入行号模式；无文本编辑器活动时不应崩、列表可为空。
        window->showCommandPalette();
        CHECK(palette->mode() == QStringLiteral("commands"));
        // 直接把输入改成 ":" 触发前缀切换（setQuery 会保留 ">" 前缀，这里用控件原值）。
        auto *input = palette->findChild<QLineEdit *>(QStringLiteral("commandPalette.input"));
        CHECK(input != nullptr);
        input->setText(QStringLiteral(":"));
        CHECK(palette->mode() == QStringLiteral("goto"));
        palette->closePalette();

        // A0-M7j 新数据源：把带符号的真实文本编辑器放进中央区，验证 @ 符号 / : 跳转 / % 文件搜索。
        window->layout()->dockHost(window, window->editorPart());
        nextpilot::plotscope::workbench::ResourceRef ref{symbolsPath, QStringLiteral("text/plain"),
                                                         QStringLiteral("sample.cpp")};
        auto *textEditor = new nextpilot::plotscope::workbench::files::TextFileEditor(ref, window);
        CHECK(textEditor->load());
        CHECK(window->editorPart()->setContent(textEditor, QStringLiteral("sample.cpp"), QIcon()) != nullptr);
        CHECK(window->editorPart()->currentIndex() >= 0);

        // ":" 行号真实跳转：:42 回车后光标落到第 42 行（0-based blockNumber=41）。
        window->showQuickSwitch();
        input->setText(QStringLiteral(":42"));
        CHECK(palette->mode() == QStringLiteral("goto"));
        CHECK(palette->visibleIds().contains(QStringLiteral("goto.line.42")));
        CHECK(palette->activateCurrent());
        CHECK(textEditor->textCursor().blockNumber() == 41);
        // 非法行号不崩、无候选。
        input->setText(QStringLiteral(":abc"));
        CHECK(palette->mode() == QStringLiteral("goto"));
        CHECK(palette->visibleCount() == 0);
        input->setText(QStringLiteral(":99999"));
        CHECK(palette->visibleCount() == 0);

        // "@" 符号：扫描出 class Config / int add，命中项跳到对应行。
        input->setText(QStringLiteral("@Config"));
        CHECK(palette->mode() == QStringLiteral("symbols"));
        CHECK(palette->visibleIds().contains(QStringLiteral("symbol.4.Config")));
        CHECK(palette->activateCurrent());
        CHECK(textEditor->textCursor().blockNumber() == 3); // 第 4 行

        // "%" 文件搜索：列出工作区文件（sample.cpp / settings.json）。
        input->setText(QStringLiteral("%sample.cpp"));
        CHECK(palette->mode() == QStringLiteral("files"));
        bool sawFile = false;
        for (const QString &id : palette->visibleIds())
            if (id.startsWith(QStringLiteral("file.")) && id.contains(QStringLiteral("sample.cpp")))
                sawFile = true;
        CHECK(sawFile);

        palette->closePalette();
        window->close();
    }

    fprintf(stdout, "[ok] minimal 壳服务、设置页签与 settings 落盘恢复均就位\n");
    return 0;
}
