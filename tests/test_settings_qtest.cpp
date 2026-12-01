// settings 入口 QTest 最小试点：真实鼠标/键盘事件，不替代现有 test_minimal_workbench。
#include "ActivityBar.h"
#include "ProductConfiguration.h"
#include "Workbench.h"
#include "WorkbenchStarter.h"
#include "parts/Layout.h"
#include "parts/activitybar/ActivitybarPart.h"
#include "parts/editor/EditorPart.h"
#include "workbench/contrib/quickaccess/browser/CommandPalette.h"
#include "workbench/contrib/settings/browser/SettingsEditorWidget.h"

#include <QApplication>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest/QtTest>

using namespace nextpilot::plotscope;
using namespace nextpilot::plotscope::workbench;

class SettingsEntryQTest : public QObject
{
    Q_OBJECT

private slots:
    void gearClickOpensSettings();
    void commandPaletteKeyboardOpensSettings();
};

static product::ProductConfiguration testProduct()
{
    product::ProductConfiguration spec;
    spec.id = QStringLiteral("qtest-settings");
    spec.displayName = QStringLiteral("QTest Settings");
    return spec;
}

void SettingsEntryQTest::gearClickOpensSettings()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    WorkbenchStarter starter(testProduct(), dir.filePath(QStringLiteral("settings.json")));
    starter.startup();
    auto *window = starter.workbench();
    QVERIFY(window != nullptr);
    QVERIFY(window->layout() != nullptr);
    window->layout()->dockHost(window, window->editorPart());
    window->show();
    QTest::qWait(50);

    auto *gear = window->activitybarPart()->bar()->findChild<QToolButton *>(QStringLiteral("activity.settings"));
    QVERIFY(gear != nullptr);
    QTest::mouseClick(gear, Qt::LeftButton, Qt::NoModifier, gear->rect().center());

    QCOMPARE(window->editorPart()->widgets().size(), 1);
    QVERIFY(qobject_cast<settings::SettingsEditorWidget *>(window->editorPart()->widgets().first()) != nullptr);
    window->close();
}

void SettingsEntryQTest::commandPaletteKeyboardOpensSettings()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    WorkbenchStarter starter(testProduct(), dir.filePath(QStringLiteral("settings.json")));
    starter.startup();
    auto *window = starter.workbench();
    QVERIFY(window != nullptr);
    QVERIFY(window->layout() != nullptr);
    window->layout()->dockHost(window, window->editorPart());
    window->show();
    QTest::qWait(50);

    window->showCommandPalette();
    auto *palette = window->commandPalette();
    QVERIFY(palette != nullptr);
    QVERIFY(palette->isVisible());

    auto *input = palette->findChild<QLineEdit *>();
    QVERIFY(input != nullptr);
    QTest::keyClicks(input, QStringLiteral("openSettings"));
    QVERIFY(palette->visibleIds().contains(QStringLiteral("workbench.action.openSettings")));
    QTest::keyClick(input, Qt::Key_Return);

    QCOMPARE(window->editorPart()->widgets().size(), 1);
    QVERIFY(qobject_cast<settings::SettingsEditorWidget *>(window->editorPart()->widgets().first()) != nullptr);
    window->close();
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    SettingsEntryQTest tc;
    return QTest::qExec(&tc, argc, argv);
}

#include "test_settings_qtest.moc"
