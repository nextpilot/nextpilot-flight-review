#include "platform/quickinput/browser/quickInput.h"
#include "platform/quickinput/browser/quickInputController.h"
// settings 入口 QTest 最小试点：真实鼠标/键盘事件，不替代现有 test_minimal_workbench。
#include "product.h"
#include "workbench.h"
#include "workbench/browser/layout.h"
#include "parts/activitybar/activitybarPart.h"
#include "parts/editor/editorPart.h"
#include "platform/quickinput/common/quickAccess.h"
#include "platform/configuration/common/configurationService.h"
#include "workbench/contrib/preferences/browser/settingsWidgets.h"
#include "workbench/contrib/preferences/browser/settingsEditor2.h"
#include "workbench/browser/editor.h"
#include "workbench/services/editor/common/editorService.h"

#include <QApplication>
#include <QLabel>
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
    void tocBehaviorOnSearch();             // ：搜索时 TOC hide（默认）/ filter（配置）
    void defaultValuePlaceholder();         // ：未显式设置时默认值占位，显式后生效值
    void settingsJsonReloadRefreshesPage(); // ：配置 reload 后设置页生效值同步
    void virtualizedInstances();            // ：实例行数随过滤可见行变化，非配置总数
    void searchReusesRowWidgets();          // ：搜索不整表重建，仍可见的行控件被复用
    void editorPaneIdentity();              // ：settings2 在 EditorPane 面、不在 customEditor 面
    void settingsViewUsesRealModel();       // Settings2EditorModel 真模型：输入 resolve → 视图数据经模型
};

static product::IProductConfiguration testProduct()
{
    product::IProductConfiguration spec;
    spec.id = QStringLiteral("qtest-settings");
    spec.displayName = QStringLiteral("QTest Settings");
    return spec;
}

// 按设置 key 精确定位对应行的输入框。ConfigurationRegistry 是进程级单例，
// 前面创建真实 Workbench 的用例会注册内置 schema 且不撤销，导致 findChild 盲取
// 第一个 settings.rowEdit 命中无关行；用 key 标签反查父行再取控件可稳定定位。
static QLineEdit *rowEditForKey(QWidget *host, const QString &key)
{
    const auto labels = host->findChildren<QLabel *>();
    for (QLabel *label : labels)
    {
        if (label->text() != key)
            continue;
        // idLabel 挂在 titleBox 下，rowEdit 是 titleBox 的兄弟；从 label 向上
        // 逐级找祖先容器，第一个含 rowEdit 的即为该设置行。
        for (QWidget *w = label->parentWidget(); w; w = w->parentWidget())
            if (auto *edit = w->findChild<QLineEdit *>(QStringLiteral("settings.rowEdit")))
                return edit;
    }
    return nullptr;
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

    // 命令面板入口（Ctrl+Shift+P → quickAccess.show(">")）后，命令 provider 能命中 openSettings，
    // 接受即执行命令打开设置页。对位基准：provider 直测（不经壳的面板控件）。
    window->showCommandPalette();
    const auto *descriptor = QuickAccessRegistry::instance().getQuickAccessProvider(QStringLiteral(">"));
    QVERIFY(descriptor != nullptr);
    QVERIFY(descriptor->ctor != nullptr);
    auto provider = descriptor->ctor();
    nextpilot::plotscope::quickinput::QuickPick picker(
        new nextpilot::plotscope::quickinput::QuickInputController(nullptr), true);
    auto handle = provider->provide(&picker, nextpilot::plotscope::foundation::cancellationTokenNone(),
                                    IQuickAccessProviderRunOptions{});
    picker.setValue(QStringLiteral(">openSettings"));
    bool matched = false;
    for (const auto &entry : picker.visibleItems())
        if (const auto *item = std::get_if<nextpilot::plotscope::quickinput::IQuickPickItem>(&entry))
            if (item->id == QStringLiteral("workbench.action.openSettings"))
                matched = true;
    QVERIFY(matched);
    picker.accept();

    QCOMPARE(window->editorPart()->widgets().size(), 1);
    QVERIFY(qobject_cast<settings::SettingsEditorWidget *>(window->editorPart()->widgets().first()) != nullptr);
    window->close();
}

// 构造一个带自定义 schema 的独立设置页（内存存储，不落盘）。
// spec: 纯 string + pattern + defaultValue，用于验收。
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
    QLineEdit *edit = rowEditForKey(widget.data(), QStringLiteral("test.color"));
    QVERIFY(edit != nullptr);
    QCOMPARE(edit->text(), QString());
    QCOMPARE(edit->placeholderText(), QStringLiteral("#ffffff"));
    QCOMPARE(widget->layerHintOf(QStringLiteral("test.color")), QStringLiteral("默认"));

    // 显式设置后：生效值进入控件，层级提示变为 user。
    widget->setSettingValue(QStringLiteral("test.color"), QJsonValue(QStringLiteral("#123456")));
    widget->refresh();
    edit = rowEditForKey(widget.data(), QStringLiteral("test.color"));
    QVERIFY(edit != nullptr);
    QCOMPARE(edit->text(), QStringLiteral("#123456"));
    // 测试隔离：ConfigurationRegistry 是全局单例，declare 的 schema 会跨用例累积；
    // 本用例声明的 test.color 必须在退出前注销，否则污染后续用例的 findChild。
    configuration.undeclare(QStringLiteral("w53.test"));
}

void SettingsEntryQTest::settingsJsonReloadRefreshesPage()
{
    // ：settings.json 被外部编辑保存后 reloadConfiguration → reloaded 事件 →
    // SettingsEditorWidget 订阅并 refresh，生效值同步（editAndSaveReloadsPage）。
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("settings.json"));
    configuration::ConfigurationService settings(path);
    settings::ConfigurationService configuration(settings);

    // 一个无 pattern 的纯 string 键，便于直接比较生效值。
    IConfigurationPropertySchema str;
    str.key = QStringLiteral("test.value");
    str.type = QStringLiteral("string");
    str.defaultValue = QStringLiteral("default");
    IConfigurationNode node;
    node.id = QStringLiteral("test.group.reload");
    node.properties.append(str);
    // 独立 owner + node.id，避免与 defaultValuePlaceholder 的 test.color 键/id 冲突。
    configuration.declare(QStringLiteral("w53.reload"), {node});

    settings::SettingsEditorWidget widget(configuration);
    QLineEdit *edit = rowEditForKey(&widget, QStringLiteral("test.value"));
    QVERIFY(edit != nullptr);
    QCOMPARE(edit->text(), QString()); // 未显式设置：默认值占位

    // 外部写盘（模拟用户在 settings.json 里加了 test.value），再 reload。
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        const QByteArray json = "{\"test.value\":\"from-json\"}";
        f.write(json);
    }
    configuration.reloadConfiguration();
    // reload 触发 reloaded → widget 订阅 refresh；deleteLater 旧行需事件循环回收。
    QApplication::processEvents();
    edit = rowEditForKey(&widget, QStringLiteral("test.value"));
    QVERIFY(edit != nullptr);
    QCOMPARE(edit->text(), QStringLiteral("from-json"));
    QCOMPARE(widget.layerHintOf(QStringLiteral("test.value")), QStringLiteral("user"));
    configuration.undeclare(QStringLiteral("w53.reload"));
}

void SettingsEntryQTest::virtualizedInstances()
{
    // ：声明 300 个键。实例化行数随"过滤后可见行"变化，而非固定为配置总数——
    // 搜索收窄后绝大多数行控件被回收，只保留命中行的模板（对位 WorkbenchObjectTree 行复用）。
    configuration::ConfigurationService settings;
    settings::ConfigurationService configuration(settings);
    IConfigurationNode node;
    node.id = QStringLiteral("v53.virtual");
    node.title = QStringLiteral("虚拟化组");
    for (int i = 0; i < 300; ++i)
    {
        IConfigurationPropertySchema prop;
        prop.key = QStringLiteral("v53.item.%1").arg(i);
        prop.type = QStringLiteral("string");
        prop.category = QStringLiteral("虚拟分类"); // 单一 category → 1 条分组标题
        node.properties.append(prop);
    }
    configuration.declare(QStringLiteral("w53.virtual"), {node});

    settings::SettingsEditorWidget widget(configuration);
    const int allInstances = widget.instantiatedRowCountForTest();
    QVERIFY(allInstances >= 300); // 无过滤：300 行全部可见并实例化（+1 分组标题）

    // 精确命中 1 个：实例数骤降到常数级（1 分组标题 + 1 设置行），而非 300 常驻。
    widget.setSearch(QStringLiteral("@id:v53.item.7"));
    QCOMPARE(widget.visibleSettingCount(), 1);
    QVERIFY(widget.instantiatedRowCountForTest() <= 3);
    QCOMPARE(rowEditForKey(&widget, QStringLiteral("v53.item.7")) != nullptr, true);

    // 清除过滤：行模板重新展开到全部可见行。
    widget.clearFilters();
    QVERIFY(widget.instantiatedRowCountForTest() >= 300);
    configuration.undeclare(QStringLiteral("w53.virtual"));
}

void SettingsEntryQTest::searchReusesRowWidgets()
{
    // ：搜索不整表 deleteLater。仍可见的行，其行控件指针在搜索前后保持不变（被复用）。
    configuration::ConfigurationService settings;
    settings::ConfigurationService configuration(settings);
    IConfigurationPropertySchema keep;
    keep.key = QStringLiteral("v53.keep");
    keep.type = QStringLiteral("string");
    IConfigurationPropertySchema drop;
    drop.key = QStringLiteral("v53.drop");
    drop.type = QStringLiteral("string");
    IConfigurationNode node;
    node.id = QStringLiteral("v53.reuse");
    node.title = QStringLiteral("复用组");
    node.properties = {keep, drop};
    configuration.declare(QStringLiteral("w53.reuse"), {node});

    settings::SettingsEditorWidget widget(configuration);
    QLineEdit *before = rowEditForKey(&widget, QStringLiteral("v53.keep"));
    QVERIFY(before != nullptr);

    // 搜索只保留 v53.keep：宿主不重建，命中的行控件被复用（指针不变）。
    widget.setSearch(QStringLiteral("@id:v53.keep"));
    QCOMPARE(widget.visibleSettingCount(), 1);
    QLineEdit *after = rowEditForKey(&widget, QStringLiteral("v53.keep"));
    QVERIFY(after != nullptr);
    QCOMPARE(static_cast<QWidget *>(after), static_cast<QWidget *>(before));

    configuration.undeclare(QStringLiteral("w53.reuse"));
}

void SettingsEntryQTest::editorPaneIdentity()
{
    // ：真实 workbench 装配后，settings2 注册在 EditorPane 面，且不在 CustomTextEditorProvider 面。
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Workbench workbench(testProduct(), dir.filePath(QStringLiteral("settings.json")));
    workbench.startup();

    const QString vt = settings::SettingsEditor2::viewType();
    auto &registry = EditorPaneRegistry::instance();
    QVERIFY(registry.hasEditorPane(vt));
    QVERIFY(registry.getEditorPaneByType(vt) != nullptr);

    auto *editors = workbench.editorService();
    QVERIFY(editors != nullptr);
    QVERIFY(editors->providerFor(vt) == nullptr); // 不在 CustomTextEditorProvider 注册面
    workbench.close();
}

void SettingsEntryQTest::settingsViewUsesRealModel()
{
    // 真实命令打开设置页 → 视图从 typed input.resolve() 拿到真实 Settings2EditorModel。
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Workbench workbench(testProduct(), dir.filePath(QStringLiteral("settings.json")));
    workbench.startup();

    QString error;
    QVERIFY(workbench.invokeCommand(QStringLiteral("workbench.action.openSettings"), &error));
    auto *widget = qobject_cast<settings::SettingsEditorWidget *>(workbench.editorPart()->widgets().first());
    QVERIFY(widget != nullptr);

    // 视图绑定的模型非空，且数据源是可用的配置服务、分组数据非空（数据经模型读回）。
    auto model = widget->model();
    QVERIFY(model != nullptr);
    QVERIFY(!model->isDisposed());
    QVERIFY(model->settingsGroups().size() > 0);

    workbench.close();
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    SettingsEntryQTest tc;
    return QTest::qExec(&tc, argc, argv);
}

#include "test_settings_qtest.moc"
