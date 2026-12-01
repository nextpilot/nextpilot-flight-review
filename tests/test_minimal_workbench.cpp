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

#include <QApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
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

    product::ProductConfiguration spec;
    spec.id = QStringLiteral("minimal-test");
    spec.displayName = QStringLiteral("Minimal Test");

    QTemporaryDir dir;
    CHECK(dir.isValid());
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

        // 命令面板入口：从干净工作台经命令项执行 openSettings，必须落到 settings 页签。
        window->showCommandPalette();
        auto *palette = window->commandPalette();
        CHECK(palette != nullptr);
        palette->setQuery(QStringLiteral("打开设置"));
        CHECK(palette->visibleIds().contains(QStringLiteral("workbench.action.openSettings")));
        CHECK(palette->activateCurrent());
        CHECK(window->editorPart()->widgets().size() == 1);
        CHECK(qobject_cast<settings::SettingsEditorWidget *>(window->editorPart()->widgets().first()) != nullptr);
        window->close();
    }

    fprintf(stdout, "[ok] minimal 壳服务、设置页签与 settings 落盘恢复均就位\n");
    return 0;
}
