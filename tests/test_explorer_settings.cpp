//  explorer.* / files.exclude 配置注册与消费验收（schema 逐字对位
// files.contribution.ts:448-684；默认值与基准一致；消费真实影响行为）。

#include "platform/commands/common/commands.h"
#include "platform/configuration/common/configuration.h"
#include "platform/configuration/common/configurationService.h"
#include "platform/configuration/common/configurationRegistry.h"
#include "product.h"
#include "workbench.h"
#include "workbench/contrib/files/browser/explorerFileContrib.h"
#include "workbench/contrib/files/browser/explorerViewlet.h"
#include "workbench/contrib/files/browser/files.contribution.h"
#include "workbench/services/editor/common/editorService.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QJsonObject>
#include <QListWidget>
#include <QTemporaryDir>
#include <QTreeView>

#include "doctest_compat.h"

namespace ci = nextpilot::plotscope::commands;
namespace workbench = nextpilot::plotscope::workbench;
namespace files = nextpilot::plotscope::workbench::files;

namespace {

QApplication &app()
{
    static char arg0[] = "test_explorer_settings";
    static char *argv[] = {arg0};
    static int argc = 1;
    static QApplication *instance = new QApplication(argc, argv);
    return *instance;
}

void writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    CHECK(file.open(QIODevice::WriteOnly));
    file.write(content);
    file.close();
}

const workbench::IConfigurationNode *findNode(const QList<workbench::IConfigurationNode> &nodes, const QString &id)
{
    for (const auto &n : nodes)
        if (n.id == id)
            return &n;
    return nullptr;
}

} // namespace

TEST_CASE("explorerSettings: schema 注册逐字对位基准（键/枚举/默认值）")
{
    (void)app();
    QTemporaryDir dir;
    QTemporaryDir settingsDir; // settings.json 不落工作区（避免污染树行数断言）
    REQUIRE(dir.isValid());
    REQUIRE(settingsDir.isValid());

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("explorer-settings-test");
    spec.displayName = QStringLiteral("Explorer Settings Test");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = dir.path();
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    nextpilot::plotscope::workbench::Workbench wb(spec, settingsDir.filePath(QStringLiteral("settings.json")),
                                                  QString());
    wb.startup();

    auto *services = wb.services();
    REQUIRE(services != nullptr);
    auto *config = services->accessor().get(workbench::Extensions::ConfigSpecs);
    REQUIRE(config != nullptr);
    const QList<workbench::IConfigurationNode> nodes = config->configurations();

    // explorer 节点（基准 order 10 / title "File Explorer"）。
    const auto *explorer = findNode(nodes, QStringLiteral("explorer"));
    REQUIRE(explorer != nullptr);
    CHECK(explorer->title == QStringLiteral("File Explorer"));
    CHECK(explorer->order == 10);
    const auto prop = [&explorer](const QString &key) -> const workbench::IConfigurationPropertySchema * {
        for (const auto &p : explorer->properties)
            if (p.key == key)
                return &p;
        return nullptr;
    };

    // 基准默认值逐字（files.contribution.ts:448-684）。
    const auto *visible = prop(QStringLiteral("explorer.openEditors.visible"));
    REQUIRE(visible != nullptr);
    CHECK(visible->defaultValue.toDouble() == 9.0); // default: 9
    CHECK(visible->hasMinimum && visible->minimum == 1.0);
    const auto *sortOrder = prop(QStringLiteral("explorer.openEditors.sortOrder"));
    REQUIRE(sortOrder != nullptr);
    CHECK(sortOrder->defaultValue.toString() == QStringLiteral("editorOrder"));
    CHECK(sortOrder->enumValues.size() == 3); // editorOrder/alphabetical/fullPath
    const auto *autoReveal = prop(QStringLiteral("explorer.autoReveal"));
    REQUIRE(autoReveal != nullptr);
    CHECK(autoReveal->defaultValue.toBool() == true);
    const auto *enableDnd = prop(QStringLiteral("explorer.enableDragAndDrop"));
    REQUIRE(enableDnd != nullptr);
    CHECK(enableDnd->defaultValue.toBool() == true);
    const auto *confirmDelete = prop(QStringLiteral("explorer.confirmDelete"));
    REQUIRE(confirmDelete != nullptr);
    CHECK(confirmDelete->defaultValue.toBool() == true);
    const auto *naming = prop(QStringLiteral("explorer.incrementalNaming"));
    REQUIRE(naming != nullptr);
    CHECK(naming->defaultValue.toString() == QStringLiteral("simple"));
    CHECK(naming->enumValues ==
          (QStringList{QStringLiteral("simple"), QStringLiteral("smart"), QStringLiteral("disabled")}));
    //  未声明项（schema 注册不消费=假对齐，prop 必须为 nullptr）：
    // explorer.sortOrder / sortOrderLexicographicOptions / sortOrderReverse / compactFolders
    // （QFileSystemModel 无排序谓词通道，自研排序模型不可行；载体可交付时再声明）。
    CHECK(prop(QStringLiteral("explorer.sortOrder")) == nullptr);
    CHECK(prop(QStringLiteral("explorer.sortOrderLexicographicOptions")) == nullptr);
    CHECK(prop(QStringLiteral("explorer.sortOrderReverse")) == nullptr);
    CHECK(prop(QStringLiteral("explorer.compactFolders")) == nullptr);
    //  消费项 schema：autoRevealExclude（object 默认表）与 openEditors.minVisible
    // （number 默认 0，minimum 0）。
    const auto *revealExclude = prop(QStringLiteral("explorer.autoRevealExclude"));
    REQUIRE(revealExclude != nullptr);
    const QJsonObject revealDef = revealExclude->defaultValue.toObject();
    CHECK(revealDef.value(QStringLiteral("**/node_modules")).toBool());
    CHECK(revealDef.value(QStringLiteral("**/bower_components")).toBool());
    CHECK(revealExclude->type == QStringLiteral("object"));
    const auto *minVisible = prop(QStringLiteral("explorer.openEditors.minVisible"));
    REQUIRE(minVisible != nullptr);
    CHECK(minVisible->defaultValue.toDouble() == 0.0);
    CHECK(minVisible->hasMinimum && minVisible->minimum == 0.0);

    // files.exclude 默认表（object；6 项逐字）。id "files" 与 preferences 的
    // files.associations 节点同 id（registry 不去重、按序追加），按键扫描全节点。
    bool hasExclude = false;
    for (const auto &node : nodes)
        for (const auto &p : node.properties)
        {
            if (p.key != QStringLiteral("files.exclude"))
                continue;
            hasExclude = true;
            const QJsonObject def = p.defaultValue.toObject();
            CHECK(def.size() == 6);
            for (const QString &pattern : files::defaultFilesExcludePatterns())
                CHECK(def.contains(pattern) && def.value(pattern).toBool());
        }
    CHECK(hasExclude);

    // 合并读回 = 默认值（未显式设置时）。
    CHECK(config->getValue(QStringLiteral("explorer.confirmDelete")).toBool() == true);
    CHECK(config->getValue(QStringLiteral("explorer.incrementalNaming")).toString() == QStringLiteral("simple"));

    //  纯函数：isExcludedByPatterns 无内置默认表，true=排除 / false=反排除。
    CHECK(files::isExcludedByPatterns(QStringLiteral("node_modules"), {QStringLiteral("**/node_modules")}, {}));
    CHECK_FALSE(files::isExcludedByPatterns(QStringLiteral("keep.txt"), {QStringLiteral("**/node_modules")}, {}));
    // 同名 pattern 置 false：反排除生效。
    CHECK_FALSE(files::isExcludedByPatterns(QStringLiteral("node_modules"), {QStringLiteral("**/node_modules")},
                                            {QStringLiteral("**/node_modules")}));
    // 与 files.exclude 的 isExcludedByName 合并语义一致（默认表 + 用户表）。
    CHECK(files::isExcludedByName(QStringLiteral(".git"), {}, {}));                                // 默认表命中
    CHECK_FALSE(files::isExcludedByName(QStringLiteral(".git"), {}, {QStringLiteral("**/.git")})); // 反排除
}

TEST_CASE("explorerSettings: files.exclude 配置真实影响行为（自定义 pattern → 行隐藏）")
{
    (void)app();
    QTemporaryDir dir;
    QTemporaryDir settingsDir; // settings.json 不落工作区（避免污染树行数断言）
    REQUIRE(dir.isValid());
    REQUIRE(settingsDir.isValid());
    const QString ws = dir.path();
    writeFile(ws + QStringLiteral("/keep.txt"), "k\n");
    writeFile(ws + QStringLiteral("/secret.txt"), "s\n");

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("explorer-settings-test2");
    spec.displayName = QStringLiteral("Explorer Settings Test 2");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = ws;
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    nextpilot::plotscope::workbench::Workbench wb(spec, settingsDir.filePath(QStringLiteral("settings.json")),
                                                  QString());
    wb.startup();

    auto *tree = wb.findChild<QTreeView *>(QStringLiteral("fileExplorer.tree"));
    REQUIRE(tree != nullptr);
    QAbstractItemModel *model = tree->model();
    REQUIRE(model != nullptr);
    const QModelIndex root = tree->rootIndex();
    QElapsedTimer waiter;
    waiter.start();
    while (waiter.elapsed() < 2000 && model->rowCount(root) < 2)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        while (model->canFetchMore(root))
            model->fetchMore(root);
    }
    REQUIRE(model->rowCount(root) >= 2);

    const auto findRow = [&](const QString &name) {
        for (int r = 0; r < model->rowCount(root); ++r)
            if (model->index(r, 0, root).data(Qt::DisplayRole).toString() == name)
                return model->index(r, 0, root);
        return QModelIndex();
    };
    // persistent 索引：CI/Debug 下 QFileSystemModel 异步加载完成后会排序重排，
    // 瞬时索引的行号会过期错位（keep/secret 互换），断言反向假失败。
    const QPersistentModelIndex keepIdx = findRow(QStringLiteral("keep.txt"));
    const QPersistentModelIndex secretIdx = findRow(QStringLiteral("secret.txt"));
    REQUIRE(keepIdx.isValid());
    REQUIRE(secretIdx.isValid());
    QPixmap paintProbe(1, 1);
    tree->render(&paintProbe);
    CHECK_FALSE(tree->isRowHidden(keepIdx.row(), root));
    CHECK_FALSE(tree->isRowHidden(secretIdx.row(), root));

    // 用户配置 "**/secret.txt": true → 配置变化事件 → 视图层重应用 → 行隐藏。
    auto *services = wb.services();
    REQUIRE(services != nullptr);
    auto *config = services->accessor().get(workbench::Extensions::ConfigSpecs);
    REQUIRE(config != nullptr);
    QJsonObject exclude;
    exclude.insert(QStringLiteral("**/secret.txt"), true);
    config->updateValue(QStringLiteral("files.exclude"), QJsonValue(exclude));
    // 慢环境（CI Debug）下配置事件链可能慢于一轮 processEvents——轮询等待行隐藏生效。
    QElapsedTimer cfgWaiter;
    cfgWaiter.start();
    while (cfgWaiter.elapsed() < 2000 && !tree->isRowHidden(secretIdx.row(), root))
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    tree->render(&paintProbe);
    CHECK_FALSE(tree->isRowHidden(keepIdx.row(), root));
    CHECK(tree->isRowHidden(secretIdx.row(), root));
}

TEST_CASE("explorerSettings: autoRevealExclude 排除文件不 reveal/不选中（真实现）")
{
    (void)app();
    // ws/{keep.txt, node_modules/{inner.txt}}
    QTemporaryDir dir;
    QTemporaryDir settingsDir;
    REQUIRE(dir.isValid());
    REQUIRE(settingsDir.isValid());
    const QString ws = dir.path();
    writeFile(ws + QStringLiteral("/keep.txt"), "k\n");
    REQUIRE(QDir().mkpath(ws + QStringLiteral("/node_modules")));
    writeFile(ws + QStringLiteral("/node_modules/inner.txt"), "i\n");

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("explorer-reveal-exclude-test");
    spec.displayName = QStringLiteral("Explorer Reveal Exclude Test");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = ws;
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    nextpilot::plotscope::workbench::Workbench wb(spec, settingsDir.filePath(QStringLiteral("settings.json")),
                                                  QString());
    wb.startup();
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);

    auto *tree = wb.findChild<QTreeView *>(QStringLiteral("fileExplorer.tree"));
    REQUIRE(tree != nullptr);
    auto *view = files::activeExplorerView();
    REQUIRE(view != nullptr);

    // 等待模型填充（reveal 依赖模型 index(path) 可解析）。
    QElapsedTimer waiter;
    waiter.start();
    while (waiter.elapsed() < 2000 && tree->model()->rowCount(tree->rootIndex()) < 2)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        while (tree->model()->canFetchMore(tree->rootIndex()))
            tree->model()->fetchMore(tree->rootIndex());
    }

    const auto currentIndexName = [&tree]() {
        const QModelIndex idx = tree->selectionModel()->currentIndex();
        return idx.isValid() ? idx.data(Qt::DisplayRole).toString() : QString();
    };

    // 未排除文件：openFile → reveal/选中（autoReveal 默认 true）。
    CHECK(view->openFile(ws + QStringLiteral("/keep.txt")));
    QElapsedTimer revealWaiter;
    revealWaiter.start();
    while (revealWaiter.elapsed() < 2000 && currentIndexName() != QStringLiteral("keep.txt"))
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    CHECK(currentIndexName() == QStringLiteral("keep.txt"));

    // 默认表命中（**/node_modules）：openFile → 不 reveal/不选中，选中态保持不变。
    CHECK(view->openFile(ws + QStringLiteral("/node_modules/inner.txt")));
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    CHECK(currentIndexName() == QStringLiteral("keep.txt")); // 未被切走

    // 显式反排除（同名 pattern 置 false）：reveal 恢复（文件在默认表之外——用配置表项）。
    auto *services = wb.services();
    REQUIRE(services != nullptr);
    auto *config = services->accessor().get(workbench::Extensions::ConfigSpecs);
    REQUIRE(config != nullptr);
    QJsonObject revealExclude;
    revealExclude.insert(QStringLiteral("**/secret-reveal.txt"), true);
    config->updateValue(QStringLiteral("explorer.autoRevealExclude"), QJsonValue(revealExclude));
    writeFile(ws + QStringLiteral("/secret-reveal.txt"), "s\n");
    // 等待新文件进入模型（异步）。
    QElapsedTimer modelWaiter;
    modelWaiter.start();
    bool found = false;
    while (modelWaiter.elapsed() < 2000 && !found)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        while (tree->model()->canFetchMore(tree->rootIndex()))
            tree->model()->fetchMore(tree->rootIndex());
        for (int r = 0; r < tree->model()->rowCount(tree->rootIndex()); ++r)
            if (tree->model()->index(r, 0, tree->rootIndex()).data(Qt::DisplayRole).toString() ==
                QStringLiteral("secret-reveal.txt"))
                found = true;
    }
    REQUIRE(found);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50); // 配置事件 → 生效

    // pattern→true：排除命中 → 不 reveal，选中态保持 keep.txt。
    CHECK(view->openFile(ws + QStringLiteral("/secret-reveal.txt")));
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    CHECK(currentIndexName() == QStringLiteral("keep.txt"));

    // pattern→false（反排除）：reveal 恢复 → 选中 secret-reveal.txt。
    QJsonObject revealNegated;
    revealNegated.insert(QStringLiteral("**/secret-reveal.txt"), false);
    config->updateValue(QStringLiteral("explorer.autoRevealExclude"), QJsonValue(revealNegated));
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    CHECK(view->openFile(ws + QStringLiteral("/secret-reveal.txt")));
    revealWaiter.restart();
    while (revealWaiter.elapsed() < 2000 && currentIndexName() != QStringLiteral("secret-reveal.txt"))
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    CHECK(currentIndexName() == QStringLiteral("secret-reveal.txt"));
}

TEST_CASE("explorerSettings: openEditors.minVisible 预分配槽位（真实现）")
{
    (void)app();
    QTemporaryDir dir;
    QTemporaryDir settingsDir;
    REQUIRE(dir.isValid());
    REQUIRE(settingsDir.isValid());

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("explorer-minvisible-test");
    spec.displayName = QStringLiteral("Explorer MinVisible Test");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = dir.path();
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    nextpilot::plotscope::workbench::Workbench wb(spec, settingsDir.filePath(QStringLiteral("settings.json")),
                                                  QString());
    wb.startup();
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);

    auto *list = wb.findChild<QListWidget *>(QStringLiteral("openEditors.list"));
    REQUIRE(list != nullptr);

    // 默认 0：动态收缩（最小高度 0，行为不变）。
    CHECK(list->minimumHeight() == 0);

    // 配置 N=5：配置变化事件 → refreshOpenEditors → 最小高度 = 5 × 22（预分配槽位）。
    auto *services = wb.services();
    REQUIRE(services != nullptr);
    auto *config = services->accessor().get(workbench::Extensions::ConfigSpecs);
    REQUIRE(config != nullptr);
    config->updateValue(QStringLiteral("explorer.openEditors.minVisible"), QJsonValue(5.0));
    QElapsedTimer waiter;
    waiter.start();
    while (waiter.elapsed() < 2000 && list->minimumHeight() != 110)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    CHECK(list->minimumHeight() == 110);

    // 回落 0：动态收缩恢复。
    config->updateValue(QStringLiteral("explorer.openEditors.minVisible"), QJsonValue(0.0));
    waiter.restart();
    while (waiter.elapsed() < 2000 && list->minimumHeight() != 0)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    CHECK(list->minimumHeight() == 0);
}

TEST_CASE("explorerSettings: openEditors 列表高度随条目数收缩（对位基准 OpenEditorsView 布局）")
{
    (void)app();
    QTemporaryDir dir;
    QTemporaryDir settingsDir;
    REQUIRE(dir.isValid());
    REQUIRE(settingsDir.isValid());
    QFile f(dir.path() + QStringLiteral("/doc.txt"));
    REQUIRE(f.open(QIODevice::WriteOnly));
    f.write("hello\n");
    f.close();

    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("explorer-oe-height-test");
    spec.displayName = QStringLiteral("Explorer OpenEditors Height Test");
    spec.version = QStringLiteral("0.1.0");
    spec.workspaceFolder = dir.path();
    spec.defaultPanels << nextpilot::plotscope::product::ProductPanelPlacement{
        nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true};

    nextpilot::plotscope::workbench::Workbench wb(spec, settingsDir.filePath(QStringLiteral("settings.json")),
                                                  QString());
    wb.startup();
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);

    auto *list = wb.findChild<QListWidget *>(QStringLiteral("openEditors.list"));
    REQUIRE(list != nullptr);
    auto *services = wb.services();
    REQUIRE(services != nullptr);
    auto *config = services->accessor().get(workbench::Extensions::ConfigSpecs);
    REQUIRE(config != nullptr);

    // 打开 1 个编辑器 → 组模型事件 → 刷新 → 高度 = clamp(1, 0, 9) × 22 = 22。
    auto *editors = wb.editorService();
    REQUIRE(editors != nullptr);
    const QFileInfo info(dir.path() + QStringLiteral("/doc.txt"));
    const workbench::IResourceEditorInput ref{info.absoluteFilePath(), QStringLiteral("text/plain"), info.fileName()};
    const QString viewType = editors->editorViewTypeFor(ref);
    if (!viewType.isEmpty() && editors->openEditor(viewType, ref) != nullptr)
    {
        QElapsedTimer waiter;
        waiter.start();
        while (waiter.elapsed() < 2000 && list->count() != 1)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        REQUIRE(list->count() == 1);
        // 条目少时列表收缩到实际行数（min==max 钉死布局高度，树占满剩余空间），
        // 不再被 Expanding 策略拉伸到 visible 上限（9×22=198）。
        CHECK(list->minimumHeight() == 22);
        CHECK(list->maximumHeight() == 22);
    }

    // minVisible 超配（20 > visible 9）：钳到 maxVisible，预分配上限 = 9 × 22 = 198。
    config->updateValue(QStringLiteral("explorer.openEditors.minVisible"), QJsonValue(20.0));
    QElapsedTimer waiter;
    waiter.start();
    while (waiter.elapsed() < 2000 && list->minimumHeight() != 198)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    CHECK(list->minimumHeight() == 198);
    CHECK(list->maximumHeight() == 198);

    // 回落 0：恢复 1 条目实际行数。
    config->updateValue(QStringLiteral("explorer.openEditors.minVisible"), QJsonValue(0.0));
    waiter.restart();
    while (waiter.elapsed() < 2000 && list->minimumHeight() != 22)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    CHECK(list->minimumHeight() == 22);
    CHECK(list->maximumHeight() == 22);
}

TEST_CASE("configurationRegistry 基准自由函数：覆盖键识别与配置树工具")
{
    namespace cfg = nextpilot::plotscope::workbench;

    // 对位基准 configurationRegistry.ts:1141 overrideIdentifiersFromKey：
    // 只有整个键由 [id] 段组成（OVERRIDE_PROPERTY_PATTERN）才拆出标识符。
    CHECK(cfg::overrideIdentifiersFromKey(QStringLiteral("[python][typescript]")) ==
          QStringList({QStringLiteral("python"), QStringLiteral("typescript")}));
    // 非覆盖键（含零散方括号）基准返回空数组——防止局部匹配回归。
    CHECK(cfg::overrideIdentifiersFromKey(QStringLiteral("foo[bar]")).isEmpty());
    CHECK(cfg::overrideIdentifiersFromKey(QStringLiteral("editor.fontSize")).isEmpty());
    // 往返：keyFromOverrideIdentifiers 是基准 :1156 的 reduce 拼接。
    CHECK(cfg::keyFromOverrideIdentifiers({QStringLiteral("python"), QStringLiteral("c")}) ==
          QStringLiteral("[python][c]"));

    // 对位基准 configuration.ts:240/252/289：点号键写入树、读取、删除空父清理。
    QJsonObject tree;
    cfg::addToValueTree(tree, QStringLiteral("a.b.c"), QJsonValue(1.0));
    cfg::addToValueTree(tree, QStringLiteral("a.b.d"), QJsonValue(2.0));
    cfg::addToValueTree(tree, QStringLiteral("x"), QJsonValue(QStringLiteral("v")));
    CHECK(cfg::getConfigurationValue(tree, QStringLiteral("a.b.c")).toDouble() == 1.0);
    cfg::removeFromValueTree(tree, QStringLiteral("a.b.c"));
    CHECK(tree.value(QStringLiteral("a")).toObject().contains(QStringLiteral("b"))); // d 未删，a.b 仍在
    CHECK(cfg::getConfigurationValue(tree, QStringLiteral("a.b.c"), QJsonValue(-1.0)).toDouble() ==
          -1.0); // 删除后回默认值
    cfg::removeFromValueTree(tree, QStringLiteral("a.b.d"));
    CHECK_FALSE(tree.contains(QStringLiteral("a"))); // 空父 a 一并清理

    // 对位基准 configuration.ts:341 merge：跳过 __proto__，overwrite 控制同名覆盖。
    QJsonObject base;
    base.insert(QStringLiteral("x"), QJsonValue(1.0));
    base.insert(QStringLiteral("nested"), QJsonObject{{QStringLiteral("k"), QJsonValue(1.0)}});
    QJsonObject add;
    add.insert(QStringLiteral("x"), QJsonValue(9.0));
    add.insert(QStringLiteral("nested"), QJsonObject{{QStringLiteral("k"), QJsonValue(2.0)}});
    cfg::merge(base, add, false);
    CHECK(base.value(QStringLiteral("x")).toDouble() == 1.0); // overwrite=false 不覆盖标量
    // 基准 merge 递归时同样传 overwrite，故嵌套标量叶子在 overwrite=false 下也不覆盖。
    CHECK(base.value(QStringLiteral("nested")).toObject().value(QStringLiteral("k")).toDouble() == 1.0);
    cfg::merge(base, add, true);
    CHECK(base.value(QStringLiteral("x")).toDouble() == 9.0); // overwrite=true 覆盖标量
    CHECK(base.value(QStringLiteral("nested")).toObject().value(QStringLiteral("k")).toDouble() == 2.0);
    QJsonObject evil;
    evil.insert(QStringLiteral("__proto__"), QJsonValue(QStringLiteral("evil")));
    cfg::merge(base, evil, true);
    CHECK_FALSE(base.contains(QStringLiteral("__proto__")));
}
