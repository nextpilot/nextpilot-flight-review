// settings 入口 QTest 最小试点：真实鼠标/键盘事件，不替代现有 test_minimal_workbench。
#include "product.h"
#include "workbench.h"
#include "workbench/browser/layout.h"
#include "parts/activitybar/activitybarPart.h"
#include "parts/editor/editorPart.h"
#include "platform/quickinput/browser/commandsQuickAccess.h"
#include "platform/configuration/common/configurationService.h"
#include "workbench/contrib/preferences/browser/settingsWidgets.h"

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
    void tocBehaviorOnSearch();     // W53-C：搜索时 TOC hide（默认）/ filter（配置）
    void defaultValuePlaceholder(); // W53-H：未显式设置时默认值占位，显式后生效值
};

static product::IProductConfiguration testProduct()
{
    product::IProductConfiguration spec;
    spec.id = QStringLiteral("qtest-settings");
    spec.displayName = QStringLiteral("QTest Settings");
    return spec;
}

void SettingsEntryQTest::gearClickOpensSettings()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    Workbench workbench(testProduct(), dir.filePath(QStringLiteral("settings.json")));
    workbench.startup();
    auto *window = &workbench;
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

    Workbench workbench(testProduct(), dir.filePath(QStringLiteral("settings.json")));
    workbench.startup();
    auto *window = &workbench;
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

// 构造一个带自定义 schema 的独立设置页（内存存储，不落盘）。
// spec: 纯 string + pattern + defaultValue，用于 W53-C/H 验收。
static settings::SettingsEditorWidget *makeWidgetWithSchema(configuration::ConfigurationService &settings,
                                                            settings::ConfigurationService &configuration,
                                                            QWidget *parent)
{
    IConfigurationPropertySchema str;
    str.key = QStringLiteral("test.color");
    str.type = QStringLiteral("string");
    str.defaultValue = QStringLiteral("#ffffff");
    str.pattern = QStringLiteral("^#[0-9a-fA-F]{6}$");
    str.category = QStringLiteral("测试");
    IConfigurationNode node;
    node.id = QStringLiteral("test.group");
    node.title = QStringLiteral("测试组");
    node.properties.append(str);
    configuration.declare(QStringLiteral("w53.test"), {node});
    return new settings::SettingsEditorWidget(configuration, parent);
}

void SettingsEntryQTest::tocBehaviorOnSearch()
{
    configuration::ConfigurationService settings;
    settings::ConfigurationService configuration(settings);
    settings::SettingsEditorWidget widget(configuration);

    // 默认 hide：无搜索时 TOC 可见，搜索后隐藏。
    QVERIFY(widget.isTocVisibleForTest());
    widget.setSearch(QStringLiteral("color"));
    QVERIFY(!widget.isTocVisibleForTest());

    // filter：配置改 filter 后，搜索时 TOC 保留。
    configuration.updateValue(QStringLiteral("workbench.settings.settingsSearchTocBehavior"),
                              QJsonValue(QStringLiteral("filter")));
    widget.refresh();
    widget.setSearch(QStringLiteral(""));
    widget.setSearch(QStringLiteral("color"));
    QVERIFY(widget.isTocVisibleForTest());
}

void SettingsEntryQTest::defaultValuePlaceholder()
{
    configuration::ConfigurationService settings;
    settings::ConfigurationService configuration(settings);
    QScopedPointer<settings::SettingsEditorWidget> widget(makeWidgetWithSchema(settings, configuration, nullptr));

    // 未显式设置：控件 text 为空，占位为默认值（H：默认值表达，不把 effective 当显式值）。
    QLineEdit *edit = widget->findChild<QLineEdit *>(QStringLiteral("settings.rowEdit"));
    QVERIFY(edit != nullptr);
    QCOMPARE(edit->text(), QString());
    QCOMPARE(edit->placeholderText(), QStringLiteral("#ffffff"));
    QCOMPARE(widget->layerHintOf(QStringLiteral("test.color")), QStringLiteral("默认"));

    // 显式设置后：生效值进入控件，层级提示变为 user。
    widget->setSettingValue(QStringLiteral("test.color"), QJsonValue(QStringLiteral("#123456")));
    widget->refresh();
    edit = widget->findChild<QLineEdit *>(QStringLiteral("settings.rowEdit"));
    QVERIFY(edit != nullptr);
    QCOMPARE(edit->text(), QStringLiteral("#123456"));
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    SettingsEntryQTest tc;
    return QTest::qExec(&tc, argc, argv);
}

#include "test_settings_qtest.moc"
