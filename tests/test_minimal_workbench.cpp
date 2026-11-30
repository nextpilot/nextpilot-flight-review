// minimal 工作台基线：零业务扩展下壳服务、设置入口与真实 settings 落盘/恢复。
#include "Workbench.h"
#include "WorkbenchStarter.h"
#include "ProductConfiguration.h"
#include "workbench/common/include/IEditorService.h"
#include "workbench/contrib/settings/browser/SettingsEditorWidget.h"

#include <QApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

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

        QString error;
        CHECK(window->invokeCommand(QStringLiteral("preferences.open"), &error));

        ResourceRef ref{QStringLiteral("settings:"), QStringLiteral("application/json"), QStringLiteral("设置")};
        auto *page = window->editorService()->openEditor(QStringLiteral("workbench.editor.settings2"), ref);
        CHECK(page != nullptr);
        settings::SettingsEditorWidget *editor = nullptr;
        editor = qobject_cast<settings::SettingsEditorWidget *>(page);
        CHECK(editor != nullptr);
        CHECK(editor->visibleSettingCount() > 0);
        editor->setSettingValue(QStringLiteral("app/theme"), QStringLiteral("dark"));
        window->close();
    }

    CHECK(QFile::exists(settingsPath));
    QFile file(settingsPath);
    CHECK(file.open(QIODevice::ReadOnly));
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    CHECK(root.value(QStringLiteral("app/theme")).toString() == QStringLiteral("dark"));

    {
        WorkbenchStarter starter(spec, settingsPath);
        starter.startup();
        auto *window = starter.workbench();
        CHECK(window->configuration().value(QStringLiteral("app/theme")).toString() == QStringLiteral("dark"));
    }

    fprintf(stdout, "[ok] minimal 壳服务、设置页签与 settings 落盘恢复均就位\n");
    return 0;
}
