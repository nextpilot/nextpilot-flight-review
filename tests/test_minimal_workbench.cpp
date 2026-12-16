#include "platform/quickinput/browser/quickInput.h"
#include "platform/quickinput/browser/quickInputController.h"
// minimal 工作台基线：零业务扩展下壳服务、设置入口与真实 settings 落盘/恢复。
#include "platform/storage/common/storage.h"
#include "workbench.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "product.h"
#include "parts/activitybar/activitybarPart.h"
#include "parts/editor/editorPart.h"
#include "parts/titlebar/titlebarPart.h"
#include "workbench/browser/layout.h"
#include "workbench/services/editor/common/editorService.h"
#include "platform/configuration/common/configurationService.h"
#include "platform/configuration/common/configurationRegistry.h" // ConfigurationScope 7 值契约
#include "workbench/contrib/preferences/browser/settingsWidgets.h"
#include "workbench/services/preferences/common/preferencesEditorInput.h"
#include "base/common/fuzzyScorer.h"
#include "workbench/common/views.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/services/languageService.h"
#include "Scintilla.h"
#include "workbench/common/editor/editorInput.h"
#include "workbench/services/search/common/searchService.h"
#include "workbench/services/lifecycle/common/lifecycle.h"
#include "platform/progress/common/progress.h"
#include "platform/instantiation/common/instantiationService.h"
#include "platform/instantiation/common/extensions.h"
#include "workbench/contrib/debug/browser/debugService.h"
#include "workbench/browser/parts/editor/breadcrumbsModel.h"
#include "editor/contrib/documentSymbols/browser/outlineModel.h"

#include <QApplication>
#include <QAction>
#include <QFile>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QHeaderView>
#include <QMenu>
#include <QToolButton>
#include <QTreeWidget>
#include <QDir>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QFileInfo>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QToolButton>

#include <cstdio>
#include <cstdlib>
#include <memory>

#include "doctest_compat.h"

TEST_CASE("test minimal workbench")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    using namespace nextpilot::plotscope;
    using namespace nextpilot::plotscope::workbench;

    //（不豁免）：ConfigurationScope 7 值 1:1。数值对位基准 const enum（APPLICATION=1 …
    // MACHINE_OVERRIDABLE=7，报告曾漏第 7 值）；parseScope 全分支；storageLayerFor 落盘映射。
    {
        using namespace nextpilot::plotscope::configuration;
        CHECK(static_cast<int>(ConfigurationScope::Application) == 1);
        CHECK(static_cast<int>(ConfigurationScope::Machine) == 2);
        CHECK(static_cast<int>(ConfigurationScope::ApplicationMachine) == 3);
        CHECK(static_cast<int>(ConfigurationScope::Window) == 4);
        CHECK(static_cast<int>(ConfigurationScope::Resource) == 5);
        CHECK(static_cast<int>(ConfigurationScope::LanguageOverridable) == 6);
        CHECK(static_cast<int>(ConfigurationScope::MachineOverridable) == 7);
        CHECK(parseScope(QStringLiteral("application")) == ConfigurationScope::Application);
        CHECK(parseScope(QStringLiteral("machine")) == ConfigurationScope::Machine);
        CHECK(parseScope(QStringLiteral("application-machine")) == ConfigurationScope::ApplicationMachine);
        CHECK(parseScope(QStringLiteral("window")) == ConfigurationScope::Window);
        CHECK(parseScope(QStringLiteral("resource")) == ConfigurationScope::Resource);
        CHECK(parseScope(QStringLiteral("language-overridable")) == ConfigurationScope::LanguageOverridable);
        CHECK(parseScope(QStringLiteral("machine-overridable")) == ConfigurationScope::MachineOverridable);
        CHECK(parseScope(QStringLiteral("bogus")) == ConfigurationScope::Window); // 基准 default 分支
        CHECK(configurationScopeToString(ConfigurationScope::MachineOverridable) ==
              QStringLiteral("machine-overridable"));
        CHECK(storageLayerFor(ConfigurationScope::Application) == ConfigurationStorageLayer::App);
        CHECK(storageLayerFor(ConfigurationScope::Window) == ConfigurationStorageLayer::Workspace);
        CHECK(storageLayerFor(ConfigurationScope::Resource) == ConfigurationStorageLayer::Document);
        CHECK(storageLayerFor(ConfigurationScope::MachineOverridable) == ConfigurationStorageLayer::Workspace);
        CHECK(storageLayerFor(ConfigurationScope::LanguageOverridable) == ConfigurationStorageLayer::Document);
    }

    // 模糊打分。对位基准 scoreFuzzy(target, query, queryLower, allowNonContiguousMatches)。
    // 连续/前缀命中分更高；子序列跳字分低；不匹配返回 -1。
    {
        using nextpilot::plotscope::base::scoreFuzzy;
        // 调用方预计算 queryLower 传入（对位基准缓存参数），命令面板用 allowNonContiguousMatches=true。
        const auto fuzzy = [](const QString &query, const QString &target, bool allowNonContiguous = true) {
            return scoreFuzzy(target, query, query.toLower(), allowNonContiguous);
        };
        const QString exact = QStringLiteral("settings");
        CHECK(fuzzy(QStringLiteral("sett"), exact) >= 0);
        CHECK(fuzzy(QStringLiteral("zzzz"), exact) < 0);
        // 全串连续命中 > 仅子序列命中
        CHECK(fuzzy(QStringLiteral("settings"), exact) > fuzzy(QStringLiteral("sgs"), exact));
        // 命令 id 全串命中（大小写不敏感）应得正分
        CHECK(fuzzy(QStringLiteral("OPENSETTINGS"), QStringLiteral("workbench.action.openSettings")) >= 0);
        // 子序列弱匹配（gap 很大）仍为正分：-1 是唯一的不匹配哨兵
        CHECK(fuzzy(QStringLiteral("opn"), QStringLiteral("workbench.action.openSettings")) >= 0);
        // 空 query 记 0 分（展示全部）
        CHECK(fuzzy(QString(), exact) == 0);
        // allowNonContiguousMatches 语义验证：跳字子序列在 false 时须判不匹配，true 时匹配。
        CHECK(fuzzy(QStringLiteral("sgs"), exact, true) >= 0);
        CHECK(fuzzy(QStringLiteral("sgs"), exact, false) < 0);
        // queryLower 参数生效：传入小写缓存与内部计算等价（大小写不敏感匹配）。
        CHECK(scoreFuzzy(exact, QStringLiteral("SET"), QStringLiteral("set"), true) ==
              fuzzy(QStringLiteral("set"), exact));
        // 对位基准 FuzzyScore=[score, positions]——命中时输出升序匹配位置。
        {
            QList<int> positions;
            const int score = scoreFuzzy(exact, QStringLiteral("sett"), QStringLiteral("sett"), true, &positions);
            CHECK(score >= 0);
            CHECK(positions.size() == 4);
            // positions 是匹配字符在 target 中的下标，必须升序且指向正确字符。
            CHECK(positions.first() == 0);
            for (int i = 1; i < positions.size(); ++i)
                CHECK(positions.at(i) > positions.at(i - 1));
            for (const int pos : positions)
                CHECK(exact.at(pos).toLower() == QStringLiteral("sett").at(positions.indexOf(pos)).toLower());
            // 不匹配时不写回 positions。
            QList<int> unmatched{42};
            CHECK(scoreFuzzy(exact, QStringLiteral("zzzz"), QStringLiteral("zzzz"), true, &unmatched) < 0);
            CHECK(unmatched.size() == 1 && unmatched.first() == 42);
        }
    }

    // 对位基准 IWebviewViewService.register(viewType, resolver): IDisposable——
    // register 返回可撤销句柄，撤销只删本次注册；幂等重复注册返回非空空操作句柄。
    {
        ViewProviderService providers;
        const ViewFactory factory = [](Workbench &, commands::ICommandService &, QWidget *) -> QWidget * {
            return nullptr;
        };
        auto reg = providers.registerProvider(QStringLiteral("test.view"), factory, QStringLiteral("test.owner"));
        CHECK(reg != nullptr);
        CHECK(providers.provider(QStringLiteral("test.view")) != nullptr);
        // 幂等：重复注册非空，不改原 entry。
        auto dup = providers.registerProvider(QStringLiteral("test.view"), factory, QStringLiteral("other.owner"));
        CHECK(dup != nullptr);
        CHECK(providers.provider(QStringLiteral("test.view"))->owner == QStringLiteral("test.owner"));
        // 精确撤销：显式 dispose 本次句柄后 provider 消失（IDisposable 析构不撤销，须 dispose）。
        reg->dispose();
        CHECK(providers.provider(QStringLiteral("test.view")) == nullptr);
        // 重复注册返回的是空操作句柄：dispose 不影响已撤销的 view（空操作）。
        dup->dispose();
        CHECK(providers.provider(QStringLiteral("test.view")) == nullptr);
        // 非法参数返回 nullptr（C++ 承载基准的抛错）。
        CHECK(providers.registerProvider(QString(), factory, QStringLiteral("x")) == nullptr);
    }

    product::IProductConfiguration spec;
    spec.id = QStringLiteral("minimal-test");
    spec.displayName = QStringLiteral("Minimal Test");

    QTemporaryDir dir;
    CHECK(dir.isValid());
    // "%" 文件搜索的 workspace 根：放两个带符号的文件供扫描。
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
    // 预置旧版 settings：窗口态混在 ws/window/state（字符串化的 JSON）。首次启动应迁移进
    // storage 并按 removeScoped 删掉旧键——下面"settings 不含 ws/window/state"的断言覆盖该路径。
    {
        QFile legacy(settingsPath);
        CHECK(legacy.open(QIODevice::WriteOnly));
        legacy.write(R"({"ws/window/state":"{\"windowGeometry\":\"Z2VvbQ==\",\"layoutVersion\":4,\"ribbonPage\":0}"})");
        legacy.close();
    }

    {
        Workbench workbench(spec, settingsPath);
        workbench.startup();
        auto *window = &workbench;
        // 预置的旧 settings 已被迁移进 storage：两段各落正确作用域，geometry 不丢。
        {
            auto *state =
                window->services()->accessor().get(nextpilot::plotscope::workbench::Extensions::StorageService);
            CHECK(state != nullptr);
            const QJsonObject migratedWindow = state->getObject(
                QStringLiteral("windowsState"), nextpilot::plotscope::storage::StorageScope::Application);
            CHECK(migratedWindow.value(QStringLiteral("windowGeometry")).toString() == QStringLiteral("Z2VvbQ=="));
            CHECK(state->getNumber(QStringLiteral("layout.dockVersion"),
                                   nextpilot::plotscope::storage::StorageScope::Workspace, -1.0) == 4);
            CHECK(state->getNumber(QStringLiteral("titlebar.ribbonPage"),
                                   nextpilot::plotscope::storage::StorageScope::Workspace, -1.0) == 0);
        }
        CHECK(window->viewsService() != nullptr);
        CHECK(window->editorService() != nullptr);
        CHECK(window->titlebarPart() != nullptr);
        CHECK(window->titlebarPart()->bar() != nullptr);
        // 对齐 VSCode menubar 分类：!456 新增「编辑」页（undo/redo/clipboard），
        // 页序按 order 依次为开始(0)/文件(1)/编辑(2)/视图(8)。
        CHECK(window->titlebarPart()->visibleRibbonPageLabels() ==
              QStringList(
                  {QStringLiteral("开始"), QStringLiteral("文件"), QStringLiteral("编辑"), QStringLiteral("视图")}));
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
        CHECK(window->invokeCommand(QStringLiteral("workbench.action.openSettings"), &error));

        // 设置页统一经独立输入类 SettingsEditor2Input 打开（对位基准 openSettings2 传 typed input）。
        // input 构造注入真实配置服务（经已开页签的 model 取得），构造即建真实 Settings2EditorModel。
        REQUIRE(gearPage->model() != nullptr);
        auto &svc = gearPage->model()->configurationService();
        auto settingsInput = std::make_shared<settings::SettingsEditor2Input>(svc);
        auto *page = window->editorService()->openEditor(settingsInput);
        CHECK(page != nullptr);
        CHECK(page == gearPage); // typed input 与齿轮命令路径共用同一资源键，复用页签
        auto settingsInputAgain = std::make_shared<settings::SettingsEditor2Input>(svc);
        auto *pageAgain = window->editorService()->openEditor(settingsInputAgain);
        CHECK(pageAgain == page); // 同类输入（matches 单例语义）必须复用页签，不新建

        settings::SettingsEditorWidget *editor = nullptr;
        editor = qobject_cast<settings::SettingsEditorWidget *>(page);
        CHECK(editor != nullptr);
        CHECK(editor->visibleSettingCount() > 0);
        CHECK(editor->layerHintOf(QStringLiteral("app/theme")) == QStringLiteral("默认"));
        CHECK(!editor->focusSection(QStringLiteral("missing.group")));
        CHECK(editor->focusDiagnostic().contains(QStringLiteral("未找到")));
        CHECK(editor->focusSection(QStringLiteral("core.settings")));
        CHECK(editor->visibleSettingCount() > 0); // 组内无 category 也不能被过滤成空

        // 对齐 VSCode 设置页呈现契约：结果计数 + 分层目录树 + 人类可读标题。
        CHECK(editor->resultCountText().contains(QStringLiteral("项设置")));
        auto *tocTree = editor->findChild<QTreeWidget *>();
        REQUIRE(tocTree != nullptr);
        CHECK(tocTree->topLevelItemCount() >= 2); // 「全部」+ core.settings 组
        CHECK(tocTree->topLevelItem(0)->text(0) == QStringLiteral("全部"));
        CHECK(tocTree->topLevelItem(1)->childCount() >= 1); // 组内按 category 细分节点
        // category 用有意义分类（外观 / 启动与恢复），不再落占位「常规」。
        QStringList tocChildNames;
        for (int i = 0; i < tocTree->topLevelItem(1)->childCount(); ++i)
            tocChildNames.append(tocTree->topLevelItem(1)->child(i)->text(0));
        CHECK(tocChildNames.contains(QStringLiteral("外观")));
        CHECK(tocChildNames.contains(QStringLiteral("启动与恢复")));
        CHECK(!tocChildNames.contains(QStringLiteral("常规")));
        // 人类可读标题用 schema.description（"界面主题"），而非裸 key。
        bool hasReadableTitle = false;
        for (QLabel *label : editor->findChildren<QLabel *>())
            if (label->text().contains(QStringLiteral("界面主题")))
                hasReadableTitle = true;
        CHECK(hasReadableTitle);

        // 搜索过滤语法（对位 VSCode parseQuery / matchesAnyId）：@id: 精确匹配 key，
        // 或以 '*' 结尾做前缀通配（从旧的子串语义改为基准语义）。
        editor->clearFilters(); // 先清掉 focusSection 留下的聚焦过滤
        const int totalBefore = editor->visibleSettingCount();
        editor->setSearch(QStringLiteral("@id:app/theme")); // 精确命中
        CHECK(editor->visibleSettingCount() == 1);
        CHECK(editor->resultCountText().startsWith(QStringLiteral("1 ")));
        editor->setSearch(QStringLiteral("@id:theme")); // 子串不再命中（基准要求精确/通配）
        CHECK(editor->visibleSettingCount() == 0);
        editor->setSearch(QStringLiteral("@id:app/*")); // 前缀通配命中 app/theme
        CHECK(editor->visibleSettingCount() >= 1);
        // 无结果提示 + 清除过滤器：搜不到时零行，清除后恢复。
        editor->setSearch(QStringLiteral("绝对不存在的键xyz"));
        CHECK(editor->visibleSettingCount() == 0);
        CHECK(editor->hasNoResults());
        editor->clearFilters();
        CHECK(editor->visibleSettingCount() == totalBefore);
        CHECK(!editor->hasNoResults());
        // @modified：未改过时零行；改一项后命中一项。
        // 先清过滤再改值（真实操作顺序：隐藏行不可见、用户无法在过滤态改它），改后重建可见。
        editor->setSearch(QStringLiteral("@modified"));
        CHECK(editor->visibleSettingCount() == 0);
        editor->clearFilters();
        editor->setSettingValue(QStringLiteral("app/theme"), QStringLiteral("dark"));
        editor->setSearch(QStringLiteral("@modified"));
        CHECK(editor->visibleSettingCount() == 1);
        editor->clearFilters();

        // 行工具栏（严格对位 VSCode settingsTree.ts 的 settingActions + More Actions 菜单）：
        // 复制 ID/JSON/URL 与重置收在齿轮按钮的下拉菜单里，不再平铺成 QPushButton。
        // 断言齿轮存在 + 菜单四项齐全（Reset / Copy ID / Copy JSON / Copy URL）。
        auto *gearButton = editor->findChild<QToolButton *>(QStringLiteral("settings.moreActions"));
        REQUIRE(gearButton != nullptr);
        QMenu *gearMenu = gearButton->menu();
        REQUIRE(gearMenu != nullptr);
        QStringList actionTexts;
        for (QAction *a : gearMenu->actions())
            actionTexts.append(a->text());
        CHECK(actionTexts.contains(QStringLiteral("重置设置")));
        CHECK(actionTexts.contains(QStringLiteral("复制设置 ID")));
        CHECK(actionTexts.contains(QStringLiteral("将设置复制为 JSON")));
        CHECK(actionTexts.contains(QStringLiteral("将设置复制为 URL")));

        // 顶栏 User/工作区 tab（对位 VSCode SettingsTargetsWidget）：切换写入层真生效。
        auto *userTab = editor->findChild<QPushButton *>(QStringLiteral("settings.targetUser"));
        auto *workspaceTab = editor->findChild<QPushButton *>(QStringLiteral("settings.targetWorkspace"));
        REQUIRE(userTab != nullptr);
        REQUIRE(workspaceTab != nullptr);
        CHECK(userTab->isChecked()); // VSCode 默认 USER_LOCAL
        CHECK(!workspaceTab->isChecked());
        CHECK(editor->settingsTarget() == ConfigurationTarget::User);
        // 切到工作区 → 写入落到 workspace 层（不是空壳 tab）。
        editor->setSettingsTarget(ConfigurationTarget::Workspace);
        CHECK(workspaceTab->isChecked());
        CHECK(editor->settingsTarget() == ConfigurationTarget::Workspace);
        editor->setSettingValue(QStringLiteral("app/theme"), QStringLiteral("dark"));
        {
            settings::ConfigurationService checkSvc(window->configuration());
            const auto ins = checkSvc.inspect(QStringLiteral("app/theme"));
            CHECK(ins.workspaceLayer.set);
            CHECK(ins.workspaceLayer.value.toString() == QStringLiteral("dark"));
        }
        // 恢复：切回 User 并清空 workspace 层，避免污染后续断言。
        editor->setSettingsTarget(ConfigurationTarget::User);
        settings::ConfigurationService resetSvc(window->configuration());
        resetSvc.updateValue(QStringLiteral("app/theme"), QJsonValue::Undefined, ConfigurationTarget::Workspace);

        // 分层写入不再互相冒充：workspace/document 各自落层，application 作用域不参与合并。
        settings::ConfigurationService layered(window->configuration());
        layered.updateValue(QStringLiteral("app/startup.recovery"), QStringLiteral("off"),
                            ConfigurationTarget::Workspace);
        layered.updateValue(QStringLiteral("app/startup.recovery"), QStringLiteral("full"),
                            ConfigurationTarget::WorkspaceFolder);
        const auto layeredInspect = layered.inspect(QStringLiteral("app/startup.recovery"));
        CHECK(!layeredInspect.userLayer.set);
        CHECK(layeredInspect.workspaceLayer.set);
        CHECK(layeredInspect.documentLayer.set);
        CHECK(layered.getValue(QStringLiteral("app/startup.recovery")).toString() == QStringLiteral("layout"));
        layered.updateValue(QStringLiteral("app/startup.recovery"), QJsonValue::Undefined);
        const auto resetInspect = layered.inspect(QStringLiteral("app/startup.recovery"));
        CHECK(!resetInspect.workspaceLayer.set);
        CHECK(!resetInspect.documentLayer.set);
        editor->setSettingValue(QStringLiteral("app/theme"), QStringLiteral("dark"));
        CHECK(editor->layerHintOf(QStringLiteral("app/theme")) == QStringLiteral("user"));

        window->close();
    }

    CHECK(QFile::exists(settingsPath));
    QFile file(settingsPath);
    CHECK(file.open(QIODevice::ReadOnly));
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    CHECK(root.value(QStringLiteral("app/theme")).toString() == QStringLiteral("dark"));
    // 窗口运行态走 storage（VSCode IStorageService 形状）：settings 里不再有 window/state；
    // 落盘对位基准：User/globalStorage/state.vscdb（窗口态/ribbon 页签）与
    // User/workspaceStorage/empty-window/state.vscdb（ADS 布局 + ribbon 页签），键在 ItemTable 里各占一行。
    CHECK(!root.contains(QStringLiteral("ws/window/state")));
    const QString userDataDir = QFileInfo(settingsPath).absolutePath();
    const QString globalDatabase = QDir(userDataDir).filePath(QStringLiteral("User/globalStorage/state.vscdb"));
    const QString workspaceDatabase =
        QDir(userDataDir).filePath(QStringLiteral("User/workspaceStorage/empty-window/state.vscdb"));
    CHECK(QFile::exists(globalDatabase));
    CHECK(QFile::exists(workspaceDatabase));

    // 直接读 ItemTable，校验"离散键 + value 非空"，不经 StorageService 自证。
    const auto itemValue = [](const QString &databasePath, const QString &key) -> QString {
        static int seq = 0;
        const QString connectionName = QStringLiteral("ps.test.workbench.%1").arg(++seq);
        QString result;
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
            db.setDatabaseName(databasePath);
            if (db.open())
            {
                QSqlQuery query(db);
                query.prepare(QStringLiteral("SELECT value FROM ItemTable WHERE key = ?"));
                query.bindValue(0, key);
                if (query.exec() && query.next())
                    result = query.value(0).toString();
                db.close();
            }
            db = QSqlDatabase{};
        }
        QSqlDatabase::removeDatabase(connectionName);
        return result;
    };

    const QString windowState = itemValue(globalDatabase, QStringLiteral("windowsState"));
    CHECK(!windowState.isEmpty());
    CHECK(windowState.contains(QStringLiteral("windowGeometry")));
    CHECK(!itemValue(workspaceDatabase, QStringLiteral("titlebar.ribbonPage")).isEmpty());
    CHECK(!itemValue(workspaceDatabase, QStringLiteral("layout.adsLayout")).isEmpty());
    CHECK(itemValue(workspaceDatabase, QStringLiteral("layout.dockVersion")).toInt() >= 4);
    // 基准的 workbench. 前缀下不放本仓豁免键（铁律：对位表登记在前）。
    CHECK(itemValue(workspaceDatabase, QStringLiteral("workbench.ribbonPage")).isEmpty());
    CHECK(itemValue(workspaceDatabase, QStringLiteral("workbench.layout")).isEmpty());

    {
        Workbench workbench(spec, settingsPath);
        workbench.startup();
        auto *window = &workbench;
        CHECK(window->configuration().value(QStringLiteral("app/theme")).toString() == QStringLiteral("dark"));

        // 状态栏编辑器项点击命令（对位 VSCode editorStatus.ts 6 项 + accessibilityStatus）：
        // 声明面（editorStatus/notificationsStatus/accessibilityStatus 的 e.command）必须有对应 handler，
        // 否则点击只报 command not found。registerShellCommands() 在 startup 按 app.shell 统一挂载。
        for (const char *id :
             {"workbench.action.gotoLine", "changeEditorIndentation", "workbench.action.editor.changeEncoding",
              "workbench.action.editor.changeEOL", "workbench.action.editor.changeLanguageMode",
              "notifications.showList", "notifications.hideList", "showEditorScreenReaderNotification"})
        {
            CHECK(commands::commandsRegistry().hasHandler(QString::fromLatin1(id)));
            CHECK(commands::commandsRegistry().getCommandPresentation(QString::fromLatin1(id)) != nullptr);
        }

        // 快速访问：provider 直测（对位基准 quickAccess 的测试都直接对 provider + QuickPick 断言，
        // 不经壳的面板控件；面板控件已按基准删除）。命令候选来自 MenuId.CommandPalette 贡献点。
        window->showCommandPalette(); // 壳入口仍可调（组合根按命令触发 quickAccess.show）
        window->showQuickSwitch();
        auto *quickInputController = new nextpilot::plotscope::quickinput::QuickInputController(nullptr);
        const auto visibleIds = [](nextpilot::plotscope::quickinput::QuickPick *picker) {
            QStringList ids;
            for (const auto &entry : picker->visibleItems())
                if (const auto *item = std::get_if<nextpilot::plotscope::quickinput::IQuickPickItem>(&entry))
                    ids << item->id;
            return ids;
        };
        {
            // ">" 命令 provider（对位基准 CommandsQuickAccessProvider）。
            const auto *descriptor = QuickAccessRegistry::instance().getQuickAccessProvider(QStringLiteral(">"));
            REQUIRE(descriptor != nullptr);
            REQUIRE(descriptor->ctor != nullptr);
            auto provider = descriptor->ctor();
            nextpilot::plotscope::quickinput::QuickPick picker(quickInputController, true);
            auto handle = provider->provide(&picker, nextpilot::plotscope::foundation::cancellationTokenNone(),
                                            IQuickAccessProviderRunOptions{});
            picker.setValue(QStringLiteral(">打开设置"));
            const QStringList ids = visibleIds(&picker);
            CHECK(ids.contains(QStringLiteral("workbench.action.openSettings")));
            // 候选 label 由 getCommandLabel 拼「类别: 标题」（对位基准 commandWithCategory）。
            bool labelled = false;
            for (const auto &entry : picker.visibleItems())
                if (const auto *item = std::get_if<nextpilot::plotscope::quickinput::IQuickPickItem>(&entry))
                    if (item->label == QStringLiteral("首选项: 打开设置"))
                        labelled = true;
            CHECK(labelled);
            // accept 即执行命令（基准 provider 在 picker.onDidAccept 里 executeCommand）。
            picker.accept();
            CHECK(window->editorPart()->widgets().size() == 1);
            CHECK(qobject_cast<settings::SettingsEditorWidget *>(window->editorPart()->widgets().first()) != nullptr);
        }

        // 把带符号的 Scintilla 编辑器放进中央区（生产实际夹具），
        // 验证 @ 符号 / : 跳转 / % 文件搜索在「Scintilla 唯一编辑器」下真正可用；
        // provider 走 ICodeEditor，TextFileEditor(QPlainTextEdit) 夹具覆盖不到这条链。
        window->layout()->dockHost(window, window->editorPart());
        nextpilot::plotscope::workbench::ILanguageContribution cppLang;
        cppLang.id = QStringLiteral("cpp");
        cppLang.extensions = {QStringLiteral(".cpp")};
        auto *langService = new nextpilot::plotscope::workbench::LanguageService();
        langService->registerLanguage(cppLang);
        nextpilot::plotscope::workbench::IResourceEditorInput ref{symbolsPath, QStringLiteral("text/x-c++src"),
                                                                  QStringLiteral("sample.cpp")};
        auto *codeEditor =
            new nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget(nullptr, ref, window, langService);
        CHECK(codeEditor->hasModel());
        CHECK(window->editorPart()->setContent(codeEditor, QStringLiteral("sample.cpp"), QIcon()) != nullptr);
        CHECK(window->editorPart()->currentIndex() >= 0);
        CHECK(window->editorPart()->getActiveCodeEditor() == codeEditor);

        {
            // ":" 行号 provider（对位基准 GotoLineQuickAccessProvider）：候选项自带行/列，
            // 文案按基准给出；accept 后光标落到该位置。
            const auto *descriptor = QuickAccessRegistry::instance().getQuickAccessProvider(QStringLiteral(":"));
            REQUIRE(descriptor != nullptr);
            auto provider = descriptor->ctor();
            nextpilot::plotscope::quickinput::QuickPick picker(quickInputController, true);
            auto handle = provider->provide(&picker, nextpilot::plotscope::foundation::cancellationTokenNone(),
                                            IQuickAccessProviderRunOptions{});
            const auto visibleLabels = [](nextpilot::plotscope::quickinput::QuickPick *target) {
                QStringList labels;
                for (const auto &entry : target->visibleItems())
                    if (const auto *entryItem = std::get_if<nextpilot::plotscope::quickinput::IQuickPickItem>(&entry))
                        labels << entryItem->label;
                return labels;
            };
            picker.setValue(QStringLiteral(":42"));
            CHECK(visibleLabels(&picker).size() == 1);
            CHECK(visibleLabels(&picker).first().contains(QStringLiteral("Type a column to go to")));
            picker.accept();
            CHECK(codeEditor->currentLine() == 42);
            // 非法行号：只给提示项，不跳转。
            picker.setValue(QStringLiteral(":abc"));
            CHECK(visibleLabels(&picker).size() == 1);
            CHECK(visibleLabels(&picker).first().contains(QStringLiteral("Type a line number")));
            // 越界行号夹到末行。
            picker.setValue(QStringLiteral(":99999"));
            CHECK(visibleLabels(&picker).first().contains(QStringLiteral("Type a column to go to")));

            // 行列双值：对位 parsePosition 的 `line,col` / `line:col` / `line#col` 三种分隔符。
            picker.setValue(QStringLiteral(":5:3"));
            CHECK(visibleLabels(&picker).first().contains(QStringLiteral("line 5 at column 3")));
            picker.accept();
            CHECK(codeEditor->currentLine() == 5);
            picker.setValue(QStringLiteral(":7#2"));
            CHECK(visibleLabels(&picker).first().contains(QStringLiteral("line 7 at column 2")));
            picker.setValue(QStringLiteral(":9,4"));
            CHECK(visibleLabels(&picker).first().contains(QStringLiteral("line 9 at column 4")));

            // 负行号从末行倒推（夹具补到 50 个换行 = 51 行）。
            picker.setValue(QStringLiteral(":-1"));
            CHECK(visibleLabels(&picker).size() == 1);
            picker.accept();
            CHECK(codeEditor->currentLine() == 51);

            // "::offset" 字符偏移模式（对位基准 GO_TO_OFFSET_PREFIX）：0 → 第 1 行。
            picker.setValue(QStringLiteral("::0"));
            CHECK(visibleLabels(&picker).first().contains(QStringLiteral("line 1")));
            picker.setValue(QStringLiteral("::abc"));
            CHECK(visibleLabels(&picker).first().contains(QStringLiteral("Type an offset")));
        }

        {
            // "@" 符号 provider：扫描出 class Config / int add，命中项跳到对应行。
            const auto *descriptor = QuickAccessRegistry::instance().getQuickAccessProvider(QStringLiteral("@"));
            REQUIRE(descriptor != nullptr);
            auto provider = descriptor->ctor();
            nextpilot::plotscope::quickinput::QuickPick picker(quickInputController, true);
            auto handle = provider->provide(&picker, nextpilot::plotscope::foundation::cancellationTokenNone(),
                                            IQuickAccessProviderRunOptions{});
            picker.setValue(QStringLiteral("@Config"));
            const auto items = picker.visibleItems();
            REQUIRE(items.size() == 1);
            const auto *first = std::get_if<nextpilot::plotscope::quickinput::IQuickPickItem>(&items.front());
            REQUIRE(first != nullptr);
            CHECK(first->label == QStringLiteral("Config"));
            picker.accept();
            CHECK(codeEditor->currentLine() == 4); // 第 4 行
        }

        {
            // 默认前缀（对位 AnythingQuickAccessProvider）：工作区文件候选在同一面板。
            const auto *descriptor = QuickAccessRegistry::instance().getQuickAccessProvider(QString());
            REQUIRE(descriptor != nullptr);
            auto provider = descriptor->ctor();
            nextpilot::plotscope::quickinput::QuickPick picker(quickInputController, true);
            auto handle = provider->provide(&picker, nextpilot::plotscope::foundation::cancellationTokenNone(),
                                            IQuickAccessProviderRunOptions{});
            picker.setValue(QStringLiteral("sample.cpp"));
            bool sawFile = false;
            for (const QString &id : visibleIds(&picker))
                if (id.startsWith(QStringLiteral("file|")) && id.contains(QStringLiteral("sample.cpp")))
                    sawFile = true;
            CHECK(sawFile);
        }

        window->close();
    }

    // search/debug 契约（真实实现）：契约名/枚举值 1:1 对齐基准。
    {
        using namespace nextpilot::plotscope::workbench;
        // State 四值 + getStateLabel（对位基准 debug.ts:217/224）。
        CHECK(getStateLabel(State::Inactive) == QStringLiteral("inactive"));
        CHECK(getStateLabel(State::Initializing) == QStringLiteral("initializing"));
        CHECK(getStateLabel(State::Stopped) == QStringLiteral("stopped"));
        CHECK(getStateLabel(State::Running) == QStringLiteral("running"));
        DebugService &debug = DebugService::instance();
        CHECK(debug.state() == State::Inactive);
        int stateChanges = 0;
        QObject::connect(&debug, &DebugService::didChangeState, [&stateChanges](State) { ++stateChanges; });
        // 会话 id 唯一（对位基准 generateUuid，不再硬编码 debug.session.1）。
        QString firstSessionId;
        QObject::connect(&debug, &DebugService::willNewSession,
                         [&firstSessionId](const IDebugSession &s) { firstSessionId = s.id; });
        CHECK(debug.startDebugging(QStringLiteral("lua")));
        CHECK(!firstSessionId.isEmpty());
        CHECK(firstSessionId != QStringLiteral("debug.session.1"));
        CHECK(debug.state() == State::Running);
        CHECK(stateChanges == 2); // Initializing + Running（对位 onDidChangeState 生命周期）

        // State::Stopped 真实迁移（对位 debug.ts:217 会话暂停）：Running→Stopped→Running。
        debug.setPaused(true);
        CHECK(debug.state() == State::Stopped);
        CHECK(stateChanges == 3);
        debug.setPaused(false);
        CHECK(debug.state() == State::Running);
        CHECK(stateChanges == 4);
        // 非活跃会话 setPaused 不迁移（无会话可暂停）。
        debug.stopSession();
        CHECK(debug.state() == State::Inactive);
        debug.setPaused(true);
        CHECK(debug.state() == State::Inactive);
        CHECK(stateChanges == 5);

        // ISearchService：schemeHasFileSearchProvider + 空 pattern 文本搜索返回空。
        SearchService &search = SearchService::instance();
        CHECK(search.schemeHasFileSearchProvider(QStringLiteral("file")));
        CHECK(!search.schemeHasFileSearchProvider(QStringLiteral("git")));
        ISearchQuery textQuery;
        textQuery.type = QueryType::Text;
        CHECK(search.textSearch(textQuery).results.isEmpty()); // 空 pattern 无命中
    }

    // === 1:1 契约修复验收：空壳契约接上真实消费端 ===
    {
        // (1) ConfigurationRegistry 有真实生产消费端：ConfigSpecs 构造期登记内置声明，
        //     configurations() 从 registry 读回（单一事实源，非接口空壳）。
        auto &registry = ConfigurationRegistry::instance();
        CHECK(!registry.getConfigurations().isEmpty());
        CHECK(!registry.getConfigurationProperties().isEmpty());

        // (2) ISearchResultProvider 有真实实现+注册+消费：本地 provider 注册进 SearchService，
        //     textSearch 对真实文件做逐行匹配并产出带行号的命中。
        const QString searchDir = QDir::tempPath() + QStringLiteral("/ps-search-provider-test");
        QDir().mkpath(searchDir);
        const QString hitFile = searchDir + QStringLiteral("/needle.txt");
        {
            QFile f(hitFile);
            f.open(QIODevice::WriteOnly | QIODevice::Text);
            f.write("alpha\nPS_NEEDLE_TOKEN beta\n");
        }
        ISearchQuery q;
        q.type = QueryType::Text;
        q.folderQueries = {searchDir};
        q.contentPattern.pattern = QStringLiteral("PS_NEEDLE_TOKEN");
        q.contentPattern.isCaseSensitive = true;
        const ISearchComplete hits = SearchService::instance().textSearch(q);
        CHECK(hits.results.size() == 1);
        if (!hits.results.isEmpty())
        {
            CHECK(hits.results.first().lineNumber == 2);
            CHECK(hits.results.first().previewText.contains(QStringLiteral("PS_NEEDLE_TOKEN")));
        }
        QFile::remove(hitFile);
        QDir().rmdir(searchDir);

        // (3) IProgressService / ILifecycleService 经 registerSingleton 由服务定位器取用
        //     （对位基准 @IProgressService / @ILifecycleService 注入）。
        auto collection = std::make_shared<instantiation::ServiceCollection>();
        for (const auto &descriptor : instantiation::getSingletonServiceDescriptors())
            descriptor.insert(*collection);
        instantiation::InstantiationService services(collection);
        auto *progress = services.accessor().get(instantiation::kProgressService);
        CHECK(progress != nullptr);
        auto *lifecycle = services.accessor().get(instantiation::kLifecycleService);
        CHECK(lifecycle != nullptr);
        if (progress)
        {
            progress::IProgressOptions opts;
            opts.total = 3;
            const int r = progress->withProgress<int>(opts, [](progress::IProgress<> &p) {
                p.report(progress::IProgressStep{1, 3});
                return 7;
            });
            CHECK(r == 7);
        }
        if (lifecycle)
        {
            bool notified = false;
            auto sub = lifecycle->onWillShutdown()([&notified] { notified = true; });
            lifecycle->shutdown();
            CHECK(notified);
            CHECK(lifecycle->willShutdown());
            sub->dispose();
        }
    }

    // keybinding when 通用分派：QAction 快捷键触发前必须按 keybinding.when 求值。
    // 任何 QAction 快捷键都必须先过 when 再 executeCommand，不允许硬编码旁路；
    // 用 navigateBack（默认 when=editorIsOpen）验证全链路。
    {
        Workbench workbench(spec, settingsPath);
        workbench.startup();
        auto &ctx = commands::contextKeyService();
        const QString commandId = QStringLiteral("workbench.action.showCommands"); // Ctrl+Shift+P，无 presentation.when
        int executed = 0;
        // prepend 一个计数 handler，覆盖真实命令，用于观察是否走到分派。
        auto handler = workbench.commandRegistry()->registerCommand(commandId, [&executed](const QVariantMap &) {
            ++executed;
            return QVariant(true);
        });

        // 把该命令的 when 改成一个不会被 updateCommandContext 刷新的自定义键，
        // 使 QAction 分派前的 when 求值不受命令层上下文刷新干扰。
        const QString probeKey = QStringLiteral("testKeybindingWhenProbe");
        workbench.keybindingRegistry()->registerKeybindingRule(commandId, QStringLiteral("Ctrl+Shift+P"), probeKey);
        workbench.rebuildKeybindingActions();

        auto *action = workbench.findChild<QAction *>(QStringLiteral("command.action.%1").arg(commandId));
        CHECK(action != nullptr);

        // when 为假 → 分派被拒（命令不执行）。
        ctx.set(ContextKeyScope::Global, probeKey, false);
        action->trigger();
        CHECK(executed == 0);

        // when 为真 → 分派放行。
        ctx.set(ContextKeyScope::Global, probeKey, true);
        action->trigger();
        CHECK(executed == 1);

        handler->dispose();
        ctx.reset(ContextKeyScope::Global, probeKey);
    }

    fprintf(stdout, "[ok] minimal 壳服务、设置页签与 settings 落盘恢复均就位\n");
}

TEST_CASE("U6: '#' 工作区符号 provider 扫描工作区并返回真实符号候选")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static char _arg0[] = "workspace-symbol-test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    using namespace nextpilot::plotscope;
    using namespace nextpilot::plotscope::workbench;

    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString srcPath = dir.path() + QStringLiteral("/widgets.py");
    {
        QFile f(srcPath);
        REQUIRE(f.open(QIODevice::WriteOnly | QIODevice::Text));
        f.write(
            "class WidgetBase:\n    pass\n\ndef compute_value(x):\n    return x + 1\n\ndef render_all():\n    return 42\n");
    }

    product::IProductConfiguration spec;
    spec.id = QStringLiteral("ws-symbol-test");
    spec.displayName = QStringLiteral("WS Symbol Test");
    spec.workspaceFolder = dir.path();

    Workbench workbench(spec, QString(), dir.path() + QStringLiteral("/ext"));
    workbench.startup();

    // 基准 SymbolsQuickAccessProvider.PREFIX = '#'（symbolsQuickAccess.ts:38）。
    // 经 registry 取 provider 直测：'#' 已注册，候选含真实符号。
    const auto *descriptor = QuickAccessRegistry::instance().getQuickAccessProvider(QStringLiteral("#"));
    REQUIRE(descriptor != nullptr);
    REQUIRE(descriptor->ctor != nullptr);
    auto provider = descriptor->ctor();
    nextpilot::plotscope::quickinput::QuickInputController controller(nullptr);
    nextpilot::plotscope::quickinput::QuickPick picker(&controller, true);
    auto handle = provider->provide(&picker, nextpilot::plotscope::foundation::cancellationTokenNone(),
                                    IQuickAccessProviderRunOptions{});
    picker.setValue(QStringLiteral("#"));

    bool hasClass = false;
    bool hasFunc = false;
    for (const auto &entry : picker.visibleItems())
    {
        const auto *item = std::get_if<nextpilot::plotscope::quickinput::IQuickPickItem>(&entry);
        if (!item || !item->id.startsWith(QStringLiteral("wsymbol.")))
            continue;
        if (item->label.contains(QStringLiteral("WidgetBase")))
            hasClass = true;
        if (item->label.contains(QStringLiteral("compute_value")))
            hasFunc = true;
    }
    CHECK(hasClass);
    CHECK(hasFunc);
}

// 面包屑模型的取数：文件段来自编辑器资源，符号段按 breadcrumbs.* 取舍。基准这些取舍都是
// 设置项，控件与编辑器都没有 setter（对位 breadcrumbsModel.ts 的 BreadcrumbsModel）。
TEST_CASE("minimal workbench: breadcrumbs model reads editor and configuration")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString source = dir.path() + QStringLiteral("/crumb.lua");
    {
        QFile f(source);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write("local function foo()\n  return 1\nend\n");
    }
    nextpilot::plotscope::workbench::ILanguageContribution lua;
    lua.id = QStringLiteral("lua");
    lua.extensions = {QStringLiteral(".lua")};
    auto *langService = new nextpilot::plotscope::workbench::LanguageService();
    langService->registerLanguage(lua);

    nextpilot::plotscope::configuration::ConfigurationService store;
    nextpilot::plotscope::workbench::settings::ConfigurationService configuration(store);
    nextpilot::plotscope::editor::OutlineModelService outlineService;
    nextpilot::plotscope::workbench::IResourceEditorInput ref{source, QStringLiteral("text/plain"),
                                                              QStringLiteral("crumb.lua")};
    nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, langService);
    nextpilot::plotscope::scintillaeditor::BreadcrumbsModel model(&editor, &configuration, &outlineService);

    // 默认：文件段取资源文件名；本仓无多根相对路径，isRelative 恒 false。
    CHECK(QFileInfo(model.resource()).fileName() == QStringLiteral("crumb.lua"));
    CHECK(model.fileName() == QStringLiteral("crumb.lua"));
    CHECK(!model.isRelative());
    // breadcrumbs.filePath=off → 文件段不显示。
    configuration.updateValue(QStringLiteral("breadcrumbs.filePath"), QStringLiteral("off"));
    CHECK(model.fileName().isEmpty());
    // breadcrumbs.symbolPath=off → 符号段整体不显示。
    configuration.updateValue(QStringLiteral("breadcrumbs.symbolPath"), QStringLiteral("off"));
    CHECK(model.getElements().isEmpty());
    CHECK(!model.hasSymbols());
}
