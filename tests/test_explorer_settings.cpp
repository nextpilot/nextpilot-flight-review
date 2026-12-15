// [E3 ③] explorer.* / files.exclude 配置注册与消费验收（schema 逐字对位
// files.contribution.ts:448-684；默认值与基准一致；消费真实影响行为）。

#include "platform/commands/common/commands.h"
#include "platform/configuration/common/configuration.h"
#include "platform/configuration/common/configurationService.h"
#include "platform/configuration/common/configurationRegistry.h"
#include "product.h"
#include "workbench.h"
#include "workbench/contrib/files/browser/explorerFileContrib.h"
#include "workbench/contrib/files/browser/files.contribution.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileSystemModel>
#include <QJsonObject>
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
    const auto *compact = prop(QStringLiteral("explorer.compactFolders"));
    REQUIRE(compact != nullptr);
    CHECK(compact->defaultValue.toBool() == true);
    const auto *order = prop(QStringLiteral("explorer.sortOrder"));
    REQUIRE(order != nullptr);
    CHECK(order->defaultValue.toString() == QStringLiteral("default"));
    CHECK(order->enumValues.size() == 6); // 6 枚举逐字
    const auto *lexico = prop(QStringLiteral("explorer.sortOrderLexicographicOptions"));
    REQUIRE(lexico != nullptr);
    CHECK(lexico->defaultValue.toString() == QStringLiteral("default"));
    CHECK(lexico->enumValues.size() == 4);
    const auto *reverse = prop(QStringLiteral("explorer.sortOrderReverse"));
    REQUIRE(reverse != nullptr);
    CHECK(reverse->defaultValue.toBool() == false);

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
