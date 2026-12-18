// dataset 工作台贡献验收（doctest）：
//   1. 进程级数据中枢可读写入数据集（Rust kernel 门面 + DatasetTable）；
//   2. DataWorkbenchContribution 按 VSCode 机制注册命令与 Ribbon，dispose 精确撤销；
//   3. 数据表格 customEditor provider 识别 dataset:/ 资源；
//   4. 两个贡献经 registerWorkbenchContribution2 进入进程级登记表。

#include "doctest/doctest.h"

#include "DataWorkbenchContribution.h"
#include "DataExplorerContribution.h"
#include "commands/DataImportContribution.h"
#include "DataEngineService.h"
#include "IDataEngineService.h"
#include "DataTableEditorProvider.h"
#include "DataTableModel.h"
#include "Dataset.h"
#include "DatasetTable.h"
#include "ContentFingerprint.h"
#include "platform/actions/common/actions.h"
#include "platform/commands/common/commands.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/instantiation/common/extensions.h"
#include "workbench/common/contributions.h"
#include "workbench/common/views.h"
#include "workbench/services/editor/common/editorService.h"
#include "workbench/services/lifecycle/common/lifecycle.h"
#include "recording/Recorders.h"
#include "recording/RecordingBackend.h"
#include "recording/RecordingFormat.h"

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QTemporaryDir>
#include <QThread>
#include <QSettings>
#include <QUdpSocket>
#include <QTableView>
#include <QTreeWidget>
#include <QUrl>
#include <QVariant>
#include <QVariantMap>
#include <QWidget>

#include <algorithm>
#include <memory>

namespace {

using namespace nextpilot::plotscope;
using nextpilot::plotscope::instantiation::InstantiationService;
using nextpilot::plotscope::instantiation::ServiceCollection;

class FakeCommandService final : public commands::ICommandService
{
public:
    QVariant executeCommand(const QString &id, const QVariantMap &args) override
    {
        auto cmd = commands::commandsRegistry().getCommand(id);
        if (!cmd)
            return QVariant();
        return cmd->handler(services, args);
    }
    instantiation::ServicesAccessor services;
};

const char *const kDataCommandIds[] = {"data.dataset.add", "data.dataset.list", "data.dataset.clear"};

} // namespace

TEST_CASE("dataset: 进程级数据中枢可读写数据集")
{
    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);

    auto ds = dataengine::Dataset::create(QStringLiteral("flight"), QStringLiteral("csv"));
    ds.addTable(QStringLiteral("imu"), QVector<double>{0.0, 1.0, 2.0});
    ds.addF64Column(QStringLiteral("imu"), QStringLiteral("x"), QStringLiteral("m"), QVector<double>{1.0, 2.0, 3.0});
    const dataengine::DatasetId id = models->createModel(std::move(ds));

    const dataengine::Dataset *stored = models->getModel(id);
    REQUIRE(stored != nullptr);
    CHECK(stored->name() == QStringLiteral("flight"));
    CHECK(models->getModels().size() == 1);

    auto channel = stored->channel(QStringLiteral("imu"), QStringLiteral("x"));
    REQUIRE(channel.has_value());
    // clang-tidy 不把 doctest 的 REQUIRE 视为 optional 检查，补显式分支满足分析器。
    if (!channel)
    {
        delete service;
        delete models;
        return;
    }
    const auto &view = channel.value();
    CHECK(view.size() == 3);
    CHECK(view.value[2] == 3.0);

    delete service;
    delete models;
}

TEST_CASE("dataset: DataWorkbenchContribution 按 VSCode 机制注册命令与 Ribbon，dispose 撤销")
{
    FakeCommandService fake;
    auto collection = std::make_shared<ServiceCollection>();
    // 灌入 registerSingleton descriptor（对齐 Workbench::startup），DataEngineService 由容器创建。
    for (const auto &d : instantiation::getSingletonServiceDescriptors())
        d.insert(*collection);
    collection->set(workbench::Extensions::CommandService, static_cast<commands::ICommandService *>(&fake));
    InstantiationService services(collection);
    fake.services = services.accessor();

    QHash<QString, bool> before;
    for (const char *id : kDataCommandIds)
        before[QString::fromLatin1(id)] = commands::commandsRegistry().hasHandler(QString::fromLatin1(id));

    {
        contrib::data::DataWorkbenchContribution contribution(services.accessor());

        for (const char *id : kDataCommandIds)
        {
            const QString qid = QString::fromLatin1(id);
            CHECK(commands::commandsRegistry().hasHandler(qid));
            const auto *meta = commands::commandsRegistry().getCommandPresentation(qid);
            CHECK(meta != nullptr);
            CHECK(meta->provider == QStringLiteral("core.data"));
        }

        // 命令作用于真实数据中枢：add → list → clear。
        auto *dataSvc = fake.services.get(dataengine::kDataEngineServiceId);
        REQUIRE(dataSvc != nullptr);
        auto *dataModels = fake.services.get(dataengine::kModelServiceId);
        REQUIRE(dataModels != nullptr);
        QVariantMap addArgs;
        addArgs.insert(QStringLiteral("name"), QStringLiteral("t1"));
        const QVariant added = fake.executeCommand(QStringLiteral("data.dataset.add"), addArgs);
        CHECK(added.isValid());
        const QVariant listed = fake.executeCommand(QStringLiteral("data.dataset.list"), {});
        CHECK(listed.toStringList().size() == 1);
        fake.executeCommand(QStringLiteral("data.dataset.clear"), {});
        CHECK(dataModels->getModels().isEmpty());

        const auto items =
            workbench::menuRegistry().getMenuItems(workbench::MenuId::menubar(QStringLiteral("ribbon.page.data")));
        CHECK(!items.isEmpty());
    }

    for (const char *id : kDataCommandIds)
    {
        const QString qid = QString::fromLatin1(id);
        CHECK(commands::commandsRegistry().hasHandler(qid) == before[qid]);
    }
    // 命令注册已撤销；数据服务由容器持有、生命周期归容器。
}

TEST_CASE("dataset: 数据表格 provider 识别 dataset:/ 资源")
{
    data::DataTableEditorProvider provider;
    workbench::IResourceEditorInput ref{QStringLiteral("dataset:/1/imu"), QStringLiteral("application/x-dataset-table"),
                                        QStringLiteral("#1/imu")};
    CHECK(provider.canOpen(ref));
    CHECK(provider.readonly());
    CHECK(!provider.isDirty());

    workbench::IResourceEditorInput other{QStringLiteral("file:///tmp/x.csv"), QString(), QStringLiteral("x.csv")};
    CHECK(!provider.canOpen(other));

    // 表名含 URI 保留字符时生成端编码，url.path() 解码回原名，provider 仍能识别。
    const QString special = QStringLiteral("a#b?c");
    const QString encoded = QStringLiteral("dataset:/1/") + QString::fromLatin1(QUrl::toPercentEncoding(special));
    workbench::IResourceEditorInput escaped{encoded, QStringLiteral("application/x-dataset-table"), special};
    CHECK(provider.canOpen(escaped));
    CHECK(QUrl(encoded).path() == QStringLiteral("/1/") + special);
}

TEST_CASE("dataset: 两个贡献进入进程级登记表")
{
    const auto infos = workbench::registeredWorkbenchContributions();
    bool hasData = false;
    bool hasTable = false;
    for (const auto &info : infos)
    {
        if (info.id == QStringLiteral("core.data"))
            hasData = true;
        if (info.id == QStringLiteral("core.dataTable"))
            hasTable = true;
    }
    CHECK(hasData);
    CHECK(hasTable);
}

TEST_CASE("dataset: 真实 CSV 经 data.load 摄取链落库")
{
    using namespace nextpilot::plotscope;
    dataengine::ModelService models;
    dataengine::DataEngineService service(models);

    const QString fixture = QString::fromUtf8(PS_TEST_FIXTURE_DIR) + QStringLiteral("/demo_flight.csv");
    const auto loaded = service.orchestrator().openFile(fixture, QStringList{QStringLiteral("csv")});
    REQUIRE(loaded.ok());

    const auto *ds = models.getModel(loaded.value());
    REQUIRE(ds != nullptr);
    CHECK_FALSE(ds->tableNames().isEmpty());
    // 至少一张表有行与列——证明真的把字节解析成了 typed 数据，不是空壳。
    bool hasData = false;
    for (const QString &table : ds->tableNames())
    {
        const auto *t = ds->table(table);
        if (t && t->rows > 0 && !t->columns.isEmpty())
        {
            hasData = true;
            break;
        }
    }
    CHECK(hasData);
}

TEST_CASE("dataset: 表格编辑器渲染真实数据且 clear 后不悬垂")
{
    // 本用例创建 QWidget，需 QApplication（共享 doctest main 不建）；局部构造一次。
    // 进程内显式设 offscreen：不依赖 ctest/调用方的环境注入（headless CI 无 DISPLAY）。
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "dataset_contribution_test";
    static char *argv[] = {arg0};
    QApplication app(argc, argv);

    using namespace nextpilot::plotscope;
    dataengine::ModelService models;
    dataengine::DataEngineService service(models);

    const QString fixture = QString::fromUtf8(PS_TEST_FIXTURE_DIR) + QStringLiteral("/demo_flight.csv");
    const auto loaded = service.orchestrator().openFile(fixture, QStringList{QStringLiteral("csv")});
    REQUIRE(loaded.ok());
    const auto *ds = models.getModel(loaded.value());
    REQUIRE(ds != nullptr);
    REQUIRE_FALSE(ds->tableNames().isEmpty());
    const QString table = ds->tableNames().first();

    // 经 DI 契约注入 DataEngineService：provider 只从 accessor 取数，无全局回退。
    auto providerCollection = std::make_shared<ServiceCollection>();
    providerCollection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(&service));
    providerCollection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(&models));
    InstantiationService providerServices(providerCollection);
    data::DataTableEditorProvider provider(providerServices.accessor());
    workbench::IResourceEditorInput ref{QStringLiteral("dataset:/%1/%2").arg(loaded.value()).arg(table),
                                        QStringLiteral("application/x-dataset-table"), QStringLiteral("t")};
    QWidget *editor = provider.createEditor(ref, nullptr);
    REQUIRE(editor != nullptr);
    auto *view = qobject_cast<QTableView *>(editor);
    REQUIRE(view != nullptr);
    auto *model = qobject_cast<data::DataTableModel *>(view->model());
    REQUIRE(model != nullptr);
    CHECK(model->rowCount() > 0); // 真实数据已渲染进模型

    // 悬垂指针回归：清空模型表后模型必须解绑（rowCount 归零），不得 UAF。
    for (const dataengine::DatasetId id : models.getModels())
        models.destroyModel(id);
    CHECK(model->rowCount() == 0);

    delete editor;
}

TEST_CASE("dataset: UI 视图/加载贡献在 BlockRestore 阶段注册（EditorService 就位后）")
{
    using namespace nextpilot::plotscope;
    // 回归守卫：DataExplorer/DataLoad 构造需 EditorService（build() 内才入 serviceCollection）。
    // 若退回 BlockStartup（Starting，build 之前），构造会拿到 null 而 rollback，
    // 表现为左侧数据源树/活动栏图标不出现，且 --contributions 仍显示 id 已登记（静态登记≠构造成功）。
    const QList<workbench::WorkbenchContributionInfo> infos = workbench::registeredWorkbenchContributions();
    for (const QString &id : {QStringLiteral("core.dataExplorer"), QStringLiteral("core.dataLoad")})
    {
        const auto it = std::find_if(infos.cbegin(), infos.cend(),
                                     [&id](const workbench::WorkbenchContributionInfo &info) { return info.id == id; });
        REQUIRE_MESSAGE(it != infos.cend(), "contribution not registered: ", id.toStdString());
        CHECK_MESSAGE(it->phase == workbench::WorkbenchPhase::BlockRestore, id.toStdString(),
                      " must register at BlockRestore");
    }
}

TEST_CASE("dataset: 数据源树渲染出 source 行与列节点（数据源不丢失）")
{
    // 回归守卫：数据源树（源→表→列）须同时渲染数据源与列节点，堵住数据源条丢失的漏洞。
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "dataset_contribution_test";
    static char *argv[] = {arg0};
    QApplication app(argc, argv);

    using namespace nextpilot::plotscope;
    dataengine::ModelService models;
    dataengine::DataEngineService service(models);

    // 一张含列的表 → 一个数据集 → 挂到一个数据源。
    auto ds = dataengine::Dataset::create(QStringLiteral("flight"), QStringLiteral("csv"));
    ds.addTable(QStringLiteral("imu"), QVector<double>{0.0, 1.0, 2.0});
    ds.addF64Column(QStringLiteral("imu"), QStringLiteral("roll"), QStringLiteral("deg"),
                    QVector<double>{1.0, 2.0, 3.0});
    const dataengine::DatasetId dsId = models.createModel(std::move(ds));

    dataengine::DataSourceInfo info;
    info.name = QStringLiteral("demo_flight.csv");
    info.origin = QStringLiteral("/tmp/demo_flight.csv");
    info.kind = dataengine::SourceKind::File;
    info.state = dataengine::SourceState::Closed;
    info.datasetIds.append(dsId);
    const int sourceId = service.orchestrator().addSource(info);
    REQUIRE(sourceId >= 0);

    // 真实构造数据源树（editors 可空：本用例不双击开表）。
    std::unique_ptr<QWidget> tree(
        contrib::data::createDataSourceTree(nullptr, &service, &models, nullptr, nullptr, nullptr));
    REQUIRE(tree != nullptr);
    auto *view = tree->findChild<QTreeWidget *>(QStringLiteral("dataSourceTree"));
    REQUIRE(view != nullptr);

    // 顶层：一个数据源行，文字含源名 + 状态摘要。
    REQUIRE(view->topLevelItemCount() == 1);
    QTreeWidgetItem *src = view->topLevelItem(0);
    CHECK(src->text(0).contains(QStringLiteral("demo_flight.csv")));
    CHECK(src->text(0).contains(QStringLiteral("已加载")));
    CHECK(src->data(0, Qt::UserRole + 4).toInt() == sourceId); // kRoleSourceId

    // 单表源：dataset/表节点在 UI 透明化，列直接挂源下；列节点可拖拽。
    bool hasColumn = false;
    for (int i = 0; i < src->childCount(); ++i)
    {
        QTreeWidgetItem *child = src->child(i);
        if (child->text(0) == QStringLiteral("roll"))
        {
            hasColumn = true;
            CHECK((child->flags() & Qt::ItemIsDragEnabled) != Qt::ItemFlags());
        }
    }
    CHECK_MESSAGE(hasColumn, "source tree must render channel columns under the source row");

    // 移除数据源后树实时清空（sourceRemoved 信号 → rebuildTree）。
    service.orchestrator().removeSource(sourceId);
    CHECK(view->topLevelItemCount() == 0);

    tree.reset();
}

TEST_CASE("dataset: 数据源树无源时展示空态而非空白树")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "dataset_contribution_test";
    static char *argv[] = {arg0};
    QApplication app(argc, argv);

    using namespace nextpilot::plotscope;
    dataengine::ModelService models;
    dataengine::DataEngineService service(models);

    std::unique_ptr<QWidget> tree(
        contrib::data::createDataSourceTree(nullptr, &service, &models, nullptr, nullptr, nullptr));
    REQUIRE(tree != nullptr);
    auto *view = tree->findChild<QTreeWidget *>(QStringLiteral("dataSourceTree"));
    auto *empty = tree->findChild<QWidget *>(QStringLiteral("dataEmptyState"));
    REQUIRE(view != nullptr);
    REQUIRE(empty != nullptr);
    CHECK(view->topLevelItemCount() == 0);
    CHECK(empty->isVisibleTo(tree.get()));

    tree.reset();
}

namespace {
// 数据源命令测试用最小 EditorService fake：命令执行不依赖真实编辑器，只需非空指针让贡献构造不 rollback。
class StubEditorService final : public workbench::IEditorService
{
public:
    QList<workbench::IWebviewEditor> customEditors() const override { return {}; }
    QString editorViewTypeFor(const workbench::IResourceEditorInput &) const override { return {}; }
    workbench::CustomTextEditorProvider *providerFor(const QString &) const override { return nullptr; }
    QWidget *openEditor(const QString &, const workbench::IResourceEditorInput &) override { return nullptr; }
    bool save(const workbench::EditorInputPtr &) override { return false; }
    workbench::EditorInputPtr saveAs(const workbench::EditorInputPtr &,
                                     const workbench::IResourceEditorInput &) override
    {
        return nullptr;
    }
};
} // namespace

TEST_CASE("dataset: 数据源操作命令真执行（暂停/恢复/重命名/移除）而非 no-op")
{
    // 回归守卫：widget 右键菜单/行内按钮调用的 data.pause/resume/rename/remove 命令
    // 必须真改数据源状态。
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "dataset_contribution_test";
    static char *argv[] = {arg0};
    QApplication app(argc, argv);

    using namespace nextpilot::plotscope;
    FakeCommandService fake;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::CommandService, static_cast<commands::ICommandService *>(&fake));
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();
    fake.services = accessor;

    dataengine::ModelService models;
    dataengine::DataEngineService service(models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(&service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(&models));

    dataengine::DataSourceInfo info;
    info.name = QStringLiteral("log.csv");
    info.origin = QStringLiteral("/tmp/log.csv");
    info.kind = dataengine::SourceKind::Live;
    info.state = dataengine::SourceState::Streaming;
    const int id = service.orchestrator().addSource(info);
    REQUIRE(id >= 0);

    // 构造贡献 → 注册数据命令。
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);

    auto run = [&](const QString &cmd, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(cmd);
        REQUIRE_MESSAGE(c.has_value(), "command not registered: ", cmd.toStdString());
        return c->handler(accessor, args);
    };

    // data.pause → 状态变 Paused。
    CHECK(run(QStringLiteral("data.pause"), {{QStringLiteral("id"), id}}).toBool());
    CHECK(service.orchestrator().sourceInfo(id)->state == dataengine::SourceState::Paused);
    // data.resume → 状态变 Streaming。
    CHECK(run(QStringLiteral("data.resume"), {{QStringLiteral("id"), id}}).toBool());
    CHECK(service.orchestrator().sourceInfo(id)->state == dataengine::SourceState::Streaming);
    // data.source.rename → 显示名改变。
    CHECK(run(QStringLiteral("data.source.rename"),
              {{QStringLiteral("id"), id}, {QStringLiteral("name"), QStringLiteral("renamed.csv")}})
              .toBool());
    CHECK(service.orchestrator().sourceInfo(id)->name == QStringLiteral("renamed.csv"));
    // data.remove → 源消失。
    CHECK(run(QStringLiteral("data.remove"), {{QStringLiteral("id"), id}}).toBool());
    CHECK(service.orchestrator().sourceInfo(id) == nullptr);
    CHECK(service.orchestrator().sourceCount() == 0);

    contribution->dispose();
}

TEST_CASE("dataset: data.export.csv 真导出文件内容而非 no-op")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "dataset_contribution_test";
    static char *argv[] = {arg0};
    QApplication app(argc, argv);

    using namespace nextpilot::plotscope;
    FakeCommandService fake;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::CommandService, static_cast<commands::ICommandService *>(&fake));
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();
    fake.services = accessor;

    dataengine::ModelService models;
    dataengine::DataEngineService service(models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(&service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(&models));
    auto ds = dataengine::Dataset::create(QStringLiteral("flight"), QStringLiteral("csv"));
    ds.addTable(QStringLiteral("imu"), QVector<double>{0.0, 1.0});
    ds.addF64Column(QStringLiteral("imu"), QStringLiteral("roll"), QStringLiteral("deg"), QVector<double>{1.5, 2.5});
    const dataengine::DatasetId dsId = models.createModel(std::move(ds));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);

    const QString dir = QDir::tempPath() + QStringLiteral("/ps_export_test");
    QDir().mkpath(dir);
    QVariantMap args;
    args.insert(QStringLiteral("id"), static_cast<int>(dsId));
    args.insert(QStringLiteral("dir"), dir);
    const auto cmd = commands::commandsRegistry().getCommand(QStringLiteral("data.export.csv"));
    REQUIRE(cmd.has_value());
    const QVariant result = cmd->handler(accessor, args);
    CHECK(result.toInt() >= 1); // 至少导出 1 张表

    const QString csvPath = dir + QStringLiteral("/%1_imu.csv").arg(dsId);
    QFile f(csvPath);
    REQUIRE(f.open(QIODevice::ReadOnly | QIODevice::Text));
    const QByteArray content = f.readAll();
    f.close();
    CHECK(content.contains("time"));
    CHECK(content.contains("roll"));
    CHECK(content.contains("1.5"));
    CHECK(content.contains("2.5"));
    QFile::remove(csvPath);
    QDir().rmdir(dir);

    contribution->dispose();
}

TEST_CASE("dataset: 缓存与重载命令真执行（clearCache/cache.stats/reload）")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "dataset_contribution_test";
    static char *argv[] = {arg0};
    QApplication app(argc, argv);

    using namespace nextpilot::plotscope;
    FakeCommandService fake;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::CommandService, static_cast<commands::ICommandService *>(&fake));
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();
    fake.services = accessor;

    dataengine::ModelService models;
    dataengine::DataEngineService service(models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(&service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(&models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);

    auto run = [&](const QString &cmd, const QVariantMap &args = {}) {
        const auto c = commands::commandsRegistry().getCommand(cmd);
        REQUIRE_MESSAGE(c.has_value(), "command not registered: ", cmd.toStdString());
        return c->handler(accessor, args);
    };

    // data.cache.stats / data.clearCache：返回统计字典、清零后可再读。
    const QVariantMap stats = run(QStringLiteral("data.cache.stats")).toMap();
    CHECK(stats.contains(QStringLiteral("hits")));
    CHECK(stats.contains(QStringLiteral("misses")));
    CHECK(stats.contains(QStringLiteral("writes")));
    CHECK(run(QStringLiteral("data.clearCache")).toBool());

    // data.reload：加载真实 CSV 建源后，按原 origin 重栽产出新源。
    const QString fixture = QString::fromUtf8(PS_TEST_FIXTURE_DIR) + QStringLiteral("/demo_flight.csv");
    const auto loaded = service.orchestrator().openFile(fixture, QStringList{QStringLiteral("csv")});
    REQUIRE(loaded.ok());
    const int oldId = service.orchestrator().sourceId();
    REQUIRE(service.orchestrator().sourceInfo(oldId) != nullptr);
    const QVariant reloaded = run(QStringLiteral("data.reload"), {{QStringLiteral("id"), oldId}});
    CHECK(reloaded.toInt() > 0);                                // 返回新源 id
    CHECK(service.orchestrator().sourceInfo(oldId) == nullptr); // 旧源已移除
    CHECK(service.orchestrator().sourceCount() == 1);           // 只剩重栽的新源

    contribution->dispose();
}

TEST_CASE("dataset: data.recent 记录并回读最近文件（去重/置顶）")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "dataset_contribution_test";
    static char *argv[] = {arg0};
    QApplication app(argc, argv);

    using namespace nextpilot::plotscope;
    FakeCommandService fake;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::CommandService, static_cast<commands::ICommandService *>(&fake));
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();
    fake.services = accessor;

    dataengine::ModelService models;
    dataengine::DataEngineService service(models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(&service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(&models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);

    auto recent = [&](const QString &path = QString()) {
        const auto c = commands::commandsRegistry().getCommand(QStringLiteral("data.recent"));
        REQUIRE_MESSAGE(c.has_value(), "data.recent not registered");
        QVariantMap args;
        if (!path.isEmpty())
            args.insert(QStringLiteral("path"), path);
        return c->handler(accessor, args).toStringList();
    };

    // 与实现同作用域，先备份键值再清理，测试后恢复用户真实最近文件。
    const QString key = QStringLiteral("data/recentFiles");
    QSettings settings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("NextPilot"),
                       QStringLiteral("PlotScope"));
    const QVariant backup = settings.value(key);
    settings.remove(key);
    settings.sync();

    const QString a = QStringLiteral("/tmp/a.csv");
    const QString b = QStringLiteral("/tmp/b.csv");
    CHECK(recent(a).first() == a);
    CHECK(recent(b).first() == b);
    const QStringList listed = recent();
    CHECK(listed.size() == 2);
    CHECK(listed.first() == b);   // 最新在前
    CHECK(recent(a).size() == 2); // 重复添加去重
    CHECK(recent().first() == a); // 重复项置顶

    if (backup.isValid())
        settings.setValue(key, backup);
    else
        settings.remove(key);
    settings.sync();
    contribution->dispose();
}

TEST_CASE("dataset: 派生/过滤/状态命令落地（datasetService 派生 store 贯通）")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "dataset_derive_test";
    static char *argv[] = {arg0};
    QApplication app(argc, argv);

    using namespace nextpilot::plotscope;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(models));

    // 造一条 imu.x 通道（time 0..4，value 1..5）供派生使用。
    auto ds = dataengine::Dataset::create(QStringLiteral("derive-flight"), QStringLiteral("csv"));
    ds.addTable(QStringLiteral("imu"), QVector<double>{0, 1, 2, 3, 4});
    ds.addF64Column(QStringLiteral("imu"), QStringLiteral("x"), QStringLiteral("m"), QVector<double>{1, 2, 3, 4, 5});
    const dataengine::DatasetId id = models->createModel(std::move(ds));

    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);

    auto cmd = [&](const char *name, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(QString::fromLatin1(name));
        REQUIRE_MESSAGE(c.has_value(), name);
        return c->handler(accessor, args);
    };
    auto channelArgs = [&] {
        QVariantMap a;
        a.insert(QStringLiteral("dataset"), id);
        a.insert(QStringLiteral("table"), QStringLiteral("imu"));
        a.insert(QStringLiteral("column"), QStringLiteral("x"));
        return a;
    };

    // 五个分析命令全部注册。
    CHECK(commands::commandsRegistry().getCommand(QStringLiteral("data.derive")).has_value());
    CHECK(commands::commandsRegistry().getCommand(QStringLiteral("data.filter")).has_value());
    CHECK(commands::commandsRegistry().getCommand(QStringLiteral("data.state")).has_value());
    CHECK(commands::commandsRegistry().getCommand(QStringLiteral("data.derive.list")).has_value());
    CHECK(commands::commandsRegistry().getCommand(QStringLiteral("data.derive.remove")).has_value());

    // data.derive：绝对值算子 → 派生 store 登记一条序列。
    QVariantMap dargs = channelArgs();
    dargs.insert(QStringLiteral("filter"), QStringLiteral("absolute"));
    dargs.insert(QStringLiteral("params"), QVariantMap{});
    const QVariantMap dres = cmd("data.derive", dargs).toMap();
    CHECK(dres.value(QStringLiteral("ok")).toBool());
    CHECK(service->derived().count() == 1);
    CHECK(service->derived().get(QStringLiteral("imu.x[absolute]")) != nullptr);

    // data.derive.list 可枚举（派生名 + 点数）。
    const QVariantList listed = cmd("data.derive.list", channelArgs()).toList();
    CHECK(listed.size() == 1);
    CHECK(listed.first().toMap().value(QStringLiteral("name")).toString() == QStringLiteral("imu.x[absolute]"));

    // data.filter：同一内核，结果只读叠加（过滤用滑动平均），新增一条派生。
    QVariantMap fargs = channelArgs();
    fargs.insert(QStringLiteral("filter"), QStringLiteral("moving_average"));
    fargs.insert(QStringLiteral("params"), QVariantMap{{QStringLiteral("window"), 2}});
    fargs.insert(QStringLiteral("name"), QStringLiteral("imu.x[filter:avg]"));
    const QVariantMap fres = cmd("data.filter", fargs).toMap();
    CHECK(fres.value(QStringLiteral("ok")).toBool());
    CHECK(service->derived().count() == 2);

    // data.state：游程编码（本例值单调变化，每段一个点 → 5 段）。
    const QVariantMap sres = cmd("data.state", channelArgs()).toMap();
    CHECK(sres.value(QStringLiteral("ok")).toBool());
    CHECK(service->derived().get(QStringLiteral("imu.x[state]")) != nullptr);
    CHECK(service->derived().count() == 3);

    // data.derive.remove：按名删除一条。
    QVariantMap rargs = channelArgs();
    rargs.insert(QStringLiteral("name"), QStringLiteral("imu.x[absolute]"));
    CHECK(cmd("data.derive.remove", rargs).toBool());
    CHECK(service->derived().count() == 2);
    CHECK(service->derived().get(QStringLiteral("imu.x[absolute]")) == nullptr);

    contribution->dispose();
    delete service;
    delete models;
}

TEST_CASE("dataset: 实时连接命令落地（data.live.connect/stats/pause/disconnect）")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "dataset_live_test";
    static char *argv[] = {arg0};
    QApplication app(argc, argv);

    using namespace nextpilot::plotscope;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    // 录制路 DI 单例：ps_recording 实现，数据域装配点登记（见 DataWorkbenchContribution.cpp）。
    collection->set(rec::kRecordersService, new rec::Recorders());
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);

    auto cmd = [&](const char *name, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(QString::fromLatin1(name));
        REQUIRE_MESSAGE(c.has_value(), name);
        return c->handler(accessor, args);
    };

    // 四个实时命令全部注册。
    CHECK(commands::commandsRegistry().getCommand(QStringLiteral("data.live.connect")).has_value());
    CHECK(commands::commandsRegistry().getCommand(QStringLiteral("data.live.stats")).has_value());
    CHECK(commands::commandsRegistry().getCommand(QStringLiteral("data.live.pause")).has_value());
    CHECK(commands::commandsRegistry().getCommand(QStringLiteral("data.live.disconnect")).has_value());

    // 无连接时 stats 为空。
    CHECK(cmd("data.live.stats", {}).toList().isEmpty());

    // 显式参数连接 UDP（不弹对话框）。用一个高位端口避免冲突。
    const quint16 port = 45832;
    QVariantMap cargs;
    cargs.insert(QStringLiteral("host"), QStringLiteral("127.0.0.1"));
    cargs.insert(QStringLiteral("port"), port);
    cargs.insert(QStringLiteral("format"), QStringLiteral("csv"));
    const QVariantMap cres = cmd("data.live.connect", cargs).toMap();
    REQUIRE_MESSAGE(cres.value(QStringLiteral("ok")).toBool(), "data.live.connect failed");
    const int sourceId = cres.value(QStringLiteral("sourceId")).toInt();
    CHECK(sourceId >= 0);
    CHECK(cmd("data.live.stats", {}).toList().size() == 1);

    // 发一个 CSV 数据报，等事件循环把数据报送达接收端后再看 stats.packets。
    // 跨平台差异：UDP 经回环送达是异步的，Windows（WinSock 事件投递）上固定 20 次
    // processEvents 空转可能在数据报入队前就结束，故改为有界等待（上限 2s）。
    // 断言不变，只改等待机制。
    QUdpSocket sender;
    REQUIRE(sender.writeDatagram(QByteArray("t,v\n0,1\n1,2\n"), QHostAddress::LocalHost, port) > 0);
    QVariantList stats;
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 2000)
    {
        QApplication::processEvents(QEventLoop::AllEvents, 10);
        stats = cmd("data.live.stats", {}).toList();
        if (stats.size() == 1 && stats.first().toMap().value(QStringLiteral("packets")).toLongLong() >= 1)
            break;
        QThread::msleep(5);
    }
    REQUIRE(stats.size() == 1);
    CHECK(stats.first().toMap().value(QStringLiteral("packets")).toLongLong() >= 1);

    // 暂停 / 恢复 / 断开命令真执行。
    QVariantMap pargs;
    pargs.insert(QStringLiteral("sourceId"), sourceId);
    pargs.insert(QStringLiteral("paused"), true);
    CHECK(cmd("data.live.pause", pargs).toBool());
    pargs.insert(QStringLiteral("paused"), false);
    CHECK(cmd("data.live.pause", pargs).toBool());
    CHECK(cmd("data.live.disconnect", pargs).toBool());
    CHECK(cmd("data.live.stats", {}).toList().isEmpty());

    contribution->dispose();
    delete service;
    delete models;
}

TEST_CASE("dataset: sink 录制命令落地（raw/mcap × file/udp 正交组合）")
{
    rec::Recorders recorders; // 内置格式/后端随构造安装（ps_recording 模块能力）
    using namespace nextpilot::plotscope;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    // 录制路 DI 单例：ps_recording 实现，数据域装配点登记（见 DataWorkbenchContribution.cpp）。
    collection->set(rec::kRecordersService, new rec::Recorders());
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);

    auto cmd = [&](const char *name, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(QString::fromLatin1(name));
        REQUIRE_MESSAGE(c.has_value(), name);
        return c->handler(accessor, args);
    };

    // 四个 sink 命令全部注册。
    for (const char *id : {"data.record.start", "data.record.stop", "data.record.list", "data.record.write"})
        CHECK(commands::commandsRegistry().getCommand(QString::fromLatin1(id)).has_value());

    // 内置格式/后端齐备：raw/mcap × file/udp。
    using namespace nextpilot::plotscope::rec;
    CHECK(RecordingFormatRegistry::ids().size() >= 2);
    CHECK(RecordingFormatRegistry::format(QStringLiteral("raw")) != nullptr);
    CHECK(RecordingFormatRegistry::format(QStringLiteral("mcap")) != nullptr);
    CHECK(RecordingBackendRegistry::ids().size() >= 2);
    CHECK(RecordingBackendRegistry::backend(QStringLiteral("file")) != nullptr);
    CHECK(RecordingBackendRegistry::backend(QStringLiteral("udp")) != nullptr);

    const QString dir = QDir::tempPath();
    const QString rawPath = dir + QStringLiteral("/ps_sink_test.raw");
    QFile::remove(rawPath);

    // raw → file：真实落盘，验证魔数头与字节数。
    QVariantMap startArgs;
    startArgs.insert(QStringLiteral("format"), QStringLiteral("raw"));
    startArgs.insert(QStringLiteral("backend"), QStringLiteral("file"));
    startArgs.insert(QStringLiteral("endpoint"), rawPath);
    const QVariantMap started = cmd("data.record.start", startArgs).toMap();
    REQUIRE_MESSAGE(started.value(QStringLiteral("ok")).toBool(), "raw→file 录制启动失败");
    const int id = started.value(QStringLiteral("id")).toInt();
    CHECK(id >= 0);

    // list 反映进行中的录制。
    const QVariantList during = cmd("data.record.list", {}).toList();
    REQUIRE(during.size() == 1);
    CHECK(during.first().toMap().value(QStringLiteral("format")).toString() == QStringLiteral("raw"));
    CHECK(during.first().toMap().value(QStringLiteral("backend")).toString() == QStringLiteral("file"));

    // 写入原始字节（旁路 sink）。
    QVariantMap writeArgs;
    writeArgs.insert(QStringLiteral("id"), id);
    writeArgs.insert(QStringLiteral("bytes"), QByteArray("t,v\n0,1\n1,2\n"));
    CHECK(cmd("data.record.write", writeArgs).toBool());

    // 停止并验证文件头（PSRAW 魔数）+ 内容。
    QVariantMap stopArgs;
    stopArgs.insert(QStringLiteral("id"), id);
    CHECK(cmd("data.record.stop", stopArgs).toBool());
    CHECK(cmd("data.record.list", {}).toList().isEmpty());
    QFile f(rawPath);
    REQUIRE(f.open(QIODevice::ReadOnly));
    const QByteArray content = f.readAll();
    f.close();
    CHECK(content.startsWith(QByteArray("PSRAW\0\0", 8)));
    CHECK(content.contains("t,v"));

    // mcap → file：真实落盘，验证 MCAP 魔数。
    const QString mcapPath = dir + QStringLiteral("/ps_sink_test.mcap");
    QFile::remove(mcapPath);
    QVariantMap margs;
    margs.insert(QStringLiteral("format"), QStringLiteral("mcap"));
    margs.insert(QStringLiteral("backend"), QStringLiteral("file"));
    margs.insert(QStringLiteral("endpoint"), mcapPath);
    const QVariantMap mstarted = cmd("data.record.start", margs).toMap();
    REQUIRE_MESSAGE(mstarted.value(QStringLiteral("ok")).toBool(), "mcap→file 录制启动失败");
    const int mid = mstarted.value(QStringLiteral("id")).toInt();
    QVariantMap mw;
    mw.insert(QStringLiteral("id"), mid);
    mw.insert(QStringLiteral("payload"), QByteArray("hello").toBase64());
    mw.insert(QStringLiteral("timeNs"), QVariant::fromValue<quint64>(1234));
    CHECK(cmd("data.record.write", mw).toBool());
    QVariantMap mstop;
    mstop.insert(QStringLiteral("id"), mid);
    CHECK(cmd("data.record.stop", mstop).toBool());
    QFile mf(mcapPath);
    REQUIRE(mf.open(QIODevice::ReadOnly));
    const QByteArray mhead = mf.read(8);
    mf.close();
    CHECK(mhead.size() == 8);
    CHECK(static_cast<quint8>(mhead[0]) == 0x89);
    CHECK(mhead.mid(1, 7) == QByteArray("MCAP0\r\n"));

    QFile::remove(rawPath);
    QFile::remove(mcapPath);
    contribution->dispose();
    delete service;
    delete models;
}

TEST_CASE("dataset: data.time.align 五模式落地（迁移核对补测）")
{
    using namespace nextpilot::plotscope;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);
    auto cmd = [&](const char *name, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(QString::fromLatin1(name));
        REQUIRE_MESSAGE(c.has_value(), name);
        return c->handler(accessor, args);
    };

    CHECK(commands::commandsRegistry().getCommand(QStringLiteral("data.time.align")).has_value());

    // 两个源：源 A 时间 [0,10]，源 B 时间 [100,110]（单位 ns，加表时传入秒）。
    auto makeSource = [service, models](const QString &name, double t0, double t1, int *dsOut) {
        auto ds = dataengine::Dataset::create(name, QStringLiteral("csv"));
        ds.addTable(QStringLiteral("imu"), QVector<double>{t0, t1});
        ds.addF64Column(QStringLiteral("imu"), QStringLiteral("x"), QStringLiteral(""), QVector<double>{1.0, 2.0});
        const dataengine::DatasetId dsId = models->createModel(std::move(ds));
        dataengine::DataSourceInfo info;
        info.name = name;
        info.origin = QStringLiteral("/tmp/%1").arg(name);
        info.kind = dataengine::SourceKind::File;
        info.state = dataengine::SourceState::Closed;
        info.datasetIds.append(dsId);
        *dsOut = service->orchestrator().addSource(info);
    };
    int dsA = -1, dsB = -1;
    makeSource(QStringLiteral("a"), 0.0, 10.0, &dsA);
    makeSource(QStringLiteral("b"), 100.0, 110.0, &dsB);
    REQUIRE(dsA >= 0);
    REQUIRE(dsB >= 0);

    // start：A 起点对齐到 B 起点 → offset = 100s。
    QVariantMap args;
    args.insert(QStringLiteral("mode"), QStringLiteral("start"));
    args.insert(QStringLiteral("source"), dsA);
    args.insert(QStringLiteral("base"), dsB);
    const QVariantMap r = cmd("data.time.align", args).toMap();
    CHECK(r.value(QStringLiteral("ok")).toBool());
    CHECK(std::abs(r.value(QStringLiteral("offsetNs")).toLongLong() - 100000000000LL) < 1000);

    // reset：归零。
    args.insert(QStringLiteral("mode"), QStringLiteral("reset"));
    CHECK(cmd("data.time.align", args).toMap().value(QStringLiteral("offsetNs")).toLongLong() == 0);

    // base：归零且 ok。
    args.insert(QStringLiteral("mode"), QStringLiteral("base"));
    CHECK(cmd("data.time.align", args).toMap().value(QStringLiteral("ok")).toBool());

    // 非法 mode 拒绝。
    args.insert(QStringLiteral("mode"), QStringLiteral("bogus"));
    CHECK_FALSE(cmd("data.time.align", args).toMap().value(QStringLiteral("ok")).toBool());

    contribution->dispose();
    delete service;
    delete models;
}

TEST_CASE("dataset: data.exportSnapshot xlsx 真落盘（迁移核对补测）")
{
    using namespace nextpilot::plotscope;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);
    auto cmd = [&](const char *name, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(QString::fromLatin1(name));
        REQUIRE_MESSAGE(c.has_value(), name);
        return c->handler(accessor, args);
    };
    CHECK(commands::commandsRegistry().getCommand(QStringLiteral("data.exportSnapshot")).has_value());

    auto ds = dataengine::Dataset::create(QStringLiteral("flight"), QStringLiteral("csv"));
    ds.addTable(QStringLiteral("imu"), QVector<double>{0.0, 1.0, 2.0});
    ds.addF64Column(QStringLiteral("imu"), QStringLiteral("roll"), QStringLiteral("deg"),
                    QVector<double>{1.5, 2.5, 3.5});
    const dataengine::DatasetId dsId = models->createModel(std::move(ds));

    const QString path = QDir::tempPath() + QStringLiteral("/ps_export_snapshot_test.xlsx");
    QFile::remove(path);
    QVariantMap args;
    args.insert(QStringLiteral("datasets"), QVariantList{dsId});
    args.insert(QStringLiteral("format"), QStringLiteral("xlsx"));
    args.insert(QStringLiteral("path"), path);
    const QVariantMap r = cmd("data.exportSnapshot", args).toMap();
    REQUIRE_MESSAGE(r.value(QStringLiteral("ok")).toBool(),
                    r.value(QStringLiteral("error")).toString().toUtf8().constData());
    CHECK(r.value(QStringLiteral("table_count")).toInt() == 1);
    CHECK(r.value(QStringLiteral("rows")).toLongLong() == 3);

    // xlsx = ZIP：PK 魔数 + 内含 workbook.xml / sheet1.xml。
    QFile f(path);
    REQUIRE(f.open(QIODevice::ReadOnly));
    const QByteArray content = f.readAll();
    f.close();
    CHECK(content.startsWith("PK\x03\x04"));
    CHECK(content.contains("[Content_Types].xml"));
    CHECK(content.contains("xl/worksheets/sheet1.xml"));
    CHECK(content.contains("xl/workbook.xml"));
    QFile::remove(path);

    contribution->dispose();
    delete service;
    delete models;
}

TEST_CASE("dataset: 录制路按源关联（sourceId 落到 list）")
{
    rec::Recorders recorders; // 录制路归 ps_recording：本地实例直测模块能力
    using namespace nextpilot::plotscope;
    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    using namespace nextpilot::plotscope::rec;
    QString err;
    const QString path = QDir::tempPath() + QStringLiteral("/ps_rec_scope_test.raw");
    QFile::remove(path);
    int id = recorders.start(QStringLiteral("raw"), QStringLiteral("file"), path, QStringLiteral("/data"), &err, 42);
    REQUIRE(id >= 0);
    const auto rows = recorders.list();
    REQUIRE(rows.size() == 1);
    CHECK(rows.first().toMap().value(QStringLiteral("sourceId")).toInt() == 42);
    // 旁路只喂匹配源：源 7 不应写入（bytes 保持 0）；源 42 写入后 bytes > 0。
    CHECK(recorders.writeForSource(7, QByteArray("no"), 0) == 0);
    CHECK(recorders.writeForSource(42, QByteArray("yes"), 0) == 1);
    CHECK(recorders.info(id)->bytes > 0);
    recorders.stop(id);
    QFile::remove(path);
    delete service;
    delete models;
}

TEST_CASE("dataset: 老命令面剩余项全部注册（迁移核对补测）")
{
    using namespace nextpilot::plotscope;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);

    // 老 DataCommandsHandler 剩余命令必须逐条注册到 commandsRegistry。
    const char *ids[] = {"data.params",         "data.source.list",       "data.config",          "data.rate.set",
                         "data.derive.refresh", "data.transform.set",     "data.transform.clear", "data.workspace.list",
                         "data.workspace.save", "data.workspace.restore", "data.connect",         "data.disconnect",
                         "data.reconnect"};
    for (const char *id : ids)
        CHECK_MESSAGE(commands::commandsRegistry().getCommand(QString::fromLatin1(id)).has_value(), id);

    contribution->dispose();
    delete service;
    delete models;
}

TEST_CASE("dataset: data.params 读 Text 参数表（迁移核对补测）")
{
    using namespace nextpilot::plotscope;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);
    auto cmd = [&](const char *name, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(QString::fromLatin1(name));
        REQUIRE_MESSAGE(c.has_value(), name);
        return c->handler(accessor, args);
    };

    auto ds = dataengine::Dataset::create(QStringLiteral("flight"), QStringLiteral("csv"));
    ds.addTable(QStringLiteral("params"), QVector<double>{0.0, 1.0});
    const QByteArray k0 = "SYS_ID", k1 = "FW_VER", v0 = "42", v1 = "1.2.3";
    const QVector<const char *> keys{k0.constData(), k1.constData()};
    const QVector<const char *> vals{v0.constData(), v1.constData()};
    ds.addColumnTyped(QStringLiteral("params"), QStringLiteral("key"), QStringLiteral(""), dataengine::ValueType::Text,
                      static_cast<const void *>(keys.constData()), nullptr, 2);
    ds.addColumnTyped(QStringLiteral("params"), QStringLiteral("value"), QStringLiteral(""),
                      dataengine::ValueType::Text, static_cast<const void *>(vals.constData()), nullptr, 2);
    const dataengine::DatasetId dsId = models->createModel(std::move(ds));

    QVariantMap args;
    args.insert(QStringLiteral("dataset"), static_cast<qlonglong>(dsId));
    const auto result = cmd("data.params", args).toMap();
    CHECK(result.value(QStringLiteral("ok")).toBool());
    CHECK(result.value(QStringLiteral("count")).toInt() == 2);
    const auto items = result.value(QStringLiteral("items")).toList();
    REQUIRE(items.size() == 2);
    CHECK(items.first().toMap().value(QStringLiteral("name")).toString() == QStringLiteral("SYS_ID"));
    CHECK(items.first().toMap().value(QStringLiteral("value")).toString() == QStringLiteral("42"));

    contribution->dispose();
    delete service;
    delete models;
}

TEST_CASE("dataset: data.rate.set 范围校验与 config 隔离（迁移核对补测）")
{
    using namespace nextpilot::plotscope;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);
    auto cmd = [&](const char *name, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(QString::fromLatin1(name));
        REQUIRE_MESSAGE(c.has_value(), name);
        return c->handler(accessor, args);
    };

    // 非法 hz 拒绝。
    QVariantMap bad;
    bad.insert(QStringLiteral("hz"), 0);
    CHECK_FALSE(cmd("data.rate.set", bad).toMap().value(QStringLiteral("ok")).toBool());
    bad.insert(QStringLiteral("hz"), 300);
    CHECK_FALSE(cmd("data.rate.set", bad).toMap().value(QStringLiteral("ok")).toBool());
    // 合法 hz 生效。
    QVariantMap good;
    good.insert(QStringLiteral("hz"), 120);
    const auto r = cmd("data.rate.set", good).toMap();
    CHECK(r.value(QStringLiteral("ok")).toBool());
    CHECK(r.value(QStringLiteral("hz")).toInt() == 120);
    CHECK(r.value(QStringLiteral("interval_ms")).toInt() == 8);

    // config：缺 value 拒绝；未知 key 拒绝。
    QVariantMap cfgBad;
    cfgBad.insert(QStringLiteral("key"), QStringLiteral("bufferBytes"));
    CHECK_FALSE(cmd("data.config", cfgBad).toMap().value(QStringLiteral("ok")).toBool());
    QVariantMap cfgUnknown;
    cfgUnknown.insert(QStringLiteral("key"), QStringLiteral("bogus"));
    cfgUnknown.insert(QStringLiteral("value"), 100);
    CHECK_FALSE(cmd("data.config", cfgUnknown).toMap().value(QStringLiteral("ok")).toBool());

    contribution->dispose();
    delete service;
    delete models;
}

TEST_CASE("dataset: data.transform.set/clear 与 workspace 存取（迁移核对补测）")
{
    using namespace nextpilot::plotscope;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);
    auto cmd = [&](const char *name, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(QString::fromLatin1(name));
        REQUIRE_MESSAGE(c.has_value(), name);
        return c->handler(accessor, args);
    };

    // 构造一个带 origin 的源，transform 用 origin 定位。
    auto ds = dataengine::Dataset::create(QStringLiteral("flight"), QStringLiteral("csv"));
    ds.addTable(QStringLiteral("imu"), QVector<double>{0.0, 1.0, 2.0});
    ds.addF64Column(QStringLiteral("imu"), QStringLiteral("roll"), QStringLiteral("deg"),
                    QVector<double>{1.0, 2.0, 3.0});
    const dataengine::DatasetId dsId = models->createModel(std::move(ds));
    dataengine::DataSourceInfo info;
    info.name = QStringLiteral("flight");
    info.origin = QStringLiteral("/tmp/ps_transform_test.csv");
    info.kind = dataengine::SourceKind::File;
    info.state = dataengine::SourceState::Closed;
    info.datasetIds.append(dsId);
    const int srcId = service->orchestrator().addSource(info);
    REQUIRE(srcId >= 0);

    // transform.set 缺 table/column 拒绝；缺 descriptorId 拒绝。
    CHECK_FALSE(cmd("data.transform.set", QVariantMap{}).toMap().value(QStringLiteral("ok")).toBool());
    QVariantMap noDesc;
    noDesc.insert(QStringLiteral("dataset"), static_cast<qlonglong>(dsId));
    noDesc.insert(QStringLiteral("table"), QStringLiteral("imu"));
    noDesc.insert(QStringLiteral("column"), QStringLiteral("roll"));
    noDesc.insert(QStringLiteral("transform"), QVariantMap{{QStringLiteral("kind"), QStringLiteral("builtin")}});
    CHECK_FALSE(cmd("data.transform.set", noDesc).toMap().value(QStringLiteral("ok")).toBool());

    // 完整请求成功。
    QVariantMap ok;
    ok = noDesc;
    ok.insert(QStringLiteral("transform"),
              QVariantMap{{QStringLiteral("descriptorId"), QStringLiteral("builtin.scale")},
                          {QStringLiteral("kind"), QStringLiteral("builtin")}});
    CHECK(cmd("data.transform.set", ok).toMap().value(QStringLiteral("ok")).toBool());
    CHECK(cmd("data.transform.clear", ok).toMap().value(QStringLiteral("removed")).toBool());

    // workspace.save 落盘 → list 可读（不依赖真实文件加载）。
    const auto saved = cmd("data.workspace.save", QVariantMap{}).toMap();
    CHECK(saved.value(QStringLiteral("ok")).toBool());
    CHECK(saved.value(QStringLiteral("sources")).toInt() >= 1);
    const QString listed = cmd("data.workspace.list", QVariantMap{}).toString();
    CHECK(listed.contains(QStringLiteral("origin")));

    contribution->dispose();
    delete service;
    delete models;
}

TEST_CASE("dataset: TCP/串口实时后端连接（迁移核对补测）")
{
    using namespace nextpilot::plotscope;
    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);

    // TCP 监听模式：建源成功，mode=listen，连接存在。
    QString err, mode;
    const int sid = service->orchestrator().connectTcp(QStringLiteral("0.0.0.0"), 0, QStringList{QStringLiteral("csv")},
                                                       QString(), &err, &mode);
    // 端口 0 被显式拒绝（与老 connectTcp 口径一致：端口必须有效）。
    CHECK(sid < 0);
    CHECK_FALSE(err.isEmpty());

    const int sid2 = service->orchestrator().connectTcp(QStringLiteral("0.0.0.0"), 45678,
                                                        QStringList{QStringLiteral("csv")}, QString(), &err, &mode);
    CHECK(sid2 >= 0);
    CHECK(mode == QStringLiteral("listen"));
    CHECK(service->orchestrator().connection(sid2) != nullptr);
    CHECK(service->orchestrator().sourceInfo(sid2) != nullptr);
    CHECK(service->orchestrator().disconnect(sid2));

    // 串口：非法波特率拒绝（不依赖真实设备）。
    const int sid3 = service->orchestrator().connectSerial(QStringLiteral("/dev/null"), 12345,
                                                           QStringList{QStringLiteral("csv")}, QString(), &err);
    CHECK(sid3 < 0);
    CHECK_FALSE(err.isEmpty());

    delete service;
    delete models;
}

TEST_CASE("dataset: data.source.properties 属性详情（迁移核对补测）")
{
    using namespace nextpilot::plotscope;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);
    auto cmd = [&](const char *name, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(QString::fromLatin1(name));
        REQUIRE_MESSAGE(c.has_value(), name);
        return c->handler(accessor, args);
    };

    auto ds = dataengine::Dataset::create(QStringLiteral("flight"), QStringLiteral("csv"));
    ds.addTable(QStringLiteral("imu"), QVector<double>{0.0, 1.0, 2.0});
    ds.addF64Column(QStringLiteral("imu"), QStringLiteral("roll"), QStringLiteral("deg"),
                    QVector<double>{1.0, 2.0, 3.0});
    const dataengine::DatasetId dsId = models->createModel(std::move(ds));
    dataengine::DataSourceInfo info;
    info.name = QStringLiteral("flight");
    info.origin = QStringLiteral("/tmp/flight.csv");
    info.kind = dataengine::SourceKind::File;
    info.state = dataengine::SourceState::Closed;
    info.formatHint = QStringLiteral("csv");
    info.datasetIds.append(dsId);
    const int srcId = service->orchestrator().addSource(info);

    // 源属性：名称/路径/格式/数据集数。
    QVariantMap srcArgs;
    srcArgs.insert(QStringLiteral("source"), srcId);
    srcArgs.insert(QStringLiteral("nodeKind"), QStringLiteral("source"));
    const auto srcSchema = QJsonObject::fromVariantMap(
        cmd("data.source.properties", srcArgs).toMap().value(QStringLiteral("schema")).toMap());
    CHECK(srcSchema.value(QStringLiteral("title")).toString() == QStringLiteral("flight"));
    const auto srcObjects = srcSchema.value(QStringLiteral("objects")).toArray();
    REQUIRE(srcObjects.size() == 1);
    const auto srcRows = srcObjects.first().toObject().value(QStringLiteral("rows")).toArray();
    CHECK_FALSE(srcRows.isEmpty());

    // 列属性：单位/类型/行数。
    QVariantMap colArgs = srcArgs;
    colArgs.insert(QStringLiteral("nodeKind"), QStringLiteral("column"));
    colArgs.insert(QStringLiteral("dataset"), static_cast<qlonglong>(dsId));
    colArgs.insert(QStringLiteral("table"), QStringLiteral("imu"));
    colArgs.insert(QStringLiteral("column"), QStringLiteral("roll"));
    const auto colSchema = QJsonObject::fromVariantMap(
        cmd("data.source.properties", colArgs).toMap().value(QStringLiteral("schema")).toMap());
    const auto colObjects = colSchema.value(QStringLiteral("objects")).toArray();
    const auto colRows = colObjects.first().toObject().value(QStringLiteral("rows")).toArray();
    CHECK_FALSE(colRows.isEmpty());

    contribution->dispose();
    delete service;
    delete models;
}

TEST_CASE("dataset: data.series/export/marker 脚本数据出口（迁移核对补测）")
{
    using namespace nextpilot::plotscope;
    workbench::ViewProviderService providers;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::ViewProviderService, &providers);
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService instantiation(collection);
    const auto accessor = instantiation.accessor();

    auto *models = new dataengine::ModelService();
    auto *service = new dataengine::DataEngineService(*models);
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(service));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(models));
    auto contribution = std::make_unique<contrib::data::DataExplorerContribution>(accessor);
    auto cmd = [&](const char *name, const QVariantMap &args) {
        const auto c = commands::commandsRegistry().getCommand(QString::fromLatin1(name));
        REQUIRE_MESSAGE(c.has_value(), name);
        return c->handler(accessor, args);
    };
    for (const char *id : {"data.series", "data.export", "data.marker"})
        CHECK(commands::commandsRegistry().getCommand(QString::fromLatin1(id)).has_value());

    auto ds = dataengine::Dataset::create(QStringLiteral("flight"), QStringLiteral("csv"));
    ds.addTable(QStringLiteral("imu"), QVector<double>{0.0, 1.0, 2.0});
    ds.addF64Column(QStringLiteral("imu"), QStringLiteral("roll"), QStringLiteral("deg"),
                    QVector<double>{10.0, 20.0, 30.0});
    const dataengine::DatasetId dsId = models->createModel(std::move(ds));

    QVariantMap args;
    args.insert(QStringLiteral("dataset"), static_cast<qlonglong>(dsId));
    args.insert(QStringLiteral("table"), QStringLiteral("imu"));
    args.insert(QStringLiteral("column"), QStringLiteral("roll"));
    const auto series = cmd("data.series", args).toMap();
    CHECK(series.value(QStringLiteral("ok")).toBool());
    CHECK(series.value(QStringLiteral("count")).toInt() == 3);
    CHECK(series.value(QStringLiteral("t")).toList().size() == 3);
    CHECK(series.value(QStringLiteral("v")).toList().at(2).toDouble() == 30.0);

    // 缺列拒绝。
    QVariantMap bad = args;
    bad.insert(QStringLiteral("column"), QString());
    CHECK_FALSE(cmd("data.series", bad).toMap().value(QStringLiteral("ok")).toBool());

    // marker：无 Luau 引擎、无派生源时明确失败（不假装成功）。
    QVariantMap markerArgs;
    markerArgs.insert(QStringLiteral("name"), QStringLiteral("nonexistent"));
    CHECK_FALSE(cmd("data.marker", markerArgs).toMap().value(QStringLiteral("ok")).toBool());

    contribution->dispose();
    delete service;
    delete models;
}

// 解析参数（parserOptions）经 IngestOptions 透传到解析器 configure。
// 用分号分隔的 CSV：默认按逗号解析时每列都不是合法数值（无有效表），传 delimiter=";"
// 后 configure 生效 → 正确解析出数值列。借此证明 options 没在编排层被丢弃。
TEST_CASE("dataset: parserOptions 透传 configure 改变解析结果")
{
    using namespace nextpilot::plotscope;
    using namespace nextpilot::plotscope::dataengine;
    using namespace nextpilot::plotscope::context;
    using nextpilot::plotscope::dataengine::Dataset;
    using nextpilot::plotscope::dataengine::Table;

    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString csv = dir.path() + QStringLiteral("/semicolon.csv");
    {
        QFile f(csv);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write("time;roll;pitch\n0;1.0;2.0\n1;3.0;4.0\n");
    }

    ModelService configuredModels;
    DataEngineService configured(configuredModels);
    IngestOptions opt;
    opt.parserOptions = R"({"delimiter":";"})";
    const auto configuredResult =
        configured.orchestrator().openFile(csv, QStringList{QStringLiteral("csv")}, QString(), opt);
    REQUIRE(configuredResult.ok());
    const Dataset *configuredDs = configuredModels.getModel(configuredResult.value());
    REQUIRE(configuredDs != nullptr);
    REQUIRE_FALSE(configuredDs->tableNames().isEmpty());
    const Table *configuredTable = configuredDs->table(configuredDs->tableNames().first());
    REQUIRE(configuredTable != nullptr);
    // 首列 time 作时间轴，余下两列（roll/pitch）为数据列；默认逗号解析时整行非数值、无有效表。
    CHECK(configuredTable->columns.size() == 2);
    CHECK(configuredTable->rows == 2);
}

// 内容寻址指纹（身份与句柄分离）：DatasetId 仍是进程内 int 句柄，内容指纹才是跨进程身份。
// 验证：与文件名无关、内容敏感、大文件采样头部敏感；端到端相同内容（不同文件名）复用 id。
TEST_CASE("dataset: 内容指纹与去重（文件名无关/内容敏感/相同内容复用 id）")
{
    using namespace nextpilot::plotscope::dataengine;
    using namespace nextpilot::plotscope::context;

    QTemporaryDir dir;
    REQUIRE(dir.isValid());

    // 1) 同一文件两次指纹一致；同内容不同文件名 → 同指纹（与文件名无关）。
    const QString a = dir.path() + QStringLiteral("/a.bin");
    const QString b = dir.path() + QStringLiteral("/b.bin");
    {
        QFile fa(a), fb(b);
        REQUIRE(fa.open(QIODevice::WriteOnly));
        REQUIRE(fb.open(QIODevice::WriteOnly));
        fa.write(QByteArray("same-content"));
        fb.write(QByteArray("same-content"));
    }
    const QString shaA = contentFingerprint(a);
    CHECK(shaA.size() == 64); // SHA256 hex
    CHECK(shaA == contentFingerprint(b));
    CHECK(shaA == contentFingerprint(a));

    // 同名不同内容 → 不同指纹（内容敏感，同长度防止只按 size 判定）。
    {
        QFile fb(b);
        REQUIRE(fb.open(QIODevice::WriteOnly));
        fb.write(QByteArray("different-cnt"));
    }
    CHECK(contentFingerprint(b) != shaA);

    // 2) 大文件采样：头部（采样窗内）改动 → 指纹必变；读取量与文件大小无关。
    const QString big = dir.path() + QStringLiteral("/big.bin");
    QByteArray bigData(1024 * 1024, 'x');
    {
        QFile f(big);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write(bigData);
    }
    const QString shaBig = contentFingerprint(big);
    CHECK(shaBig.size() == 64);
    bigData[0] = 'y';
    {
        QFile f(big);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write(bigData);
    }
    CHECK(contentFingerprint(big) != shaBig);

    // 3) 端到端去重：同一 registry，相同内容不同文件名 → 复用同一 DatasetId。
    nextpilot::plotscope::dataengine::ModelService models;
    nextpilot::plotscope::dataengine::DataEngineService service(models);
    IngestOptions opt;
    opt.useCache = false; // 内容去重不依赖缓存开关
    const QString csvA = dir.path() + QStringLiteral("/same1.csv");
    const QString csvB = dir.path() + QStringLiteral("/same2.csv");
    {
        QFile ca(csvA), cb(csvB);
        REQUIRE(ca.open(QIODevice::WriteOnly));
        REQUIRE(cb.open(QIODevice::WriteOnly));
        ca.write("time,roll\n0,1.0\n1,2.0\n");
        cb.write("time,roll\n0,1.0\n1,2.0\n");
    }
    const auto r1 = service.orchestrator().openFile(csvA, QStringList{QStringLiteral("csv")}, QString(), opt);
    REQUIRE(r1);
    const int id1 = r1.value();
    const Dataset *d1 = models.getModel(id1);
    REQUIRE(d1 != nullptr);
    CHECK(!d1->contentSha256().isEmpty()); // 真解析数据集写入了内容身份
    CHECK(models.getModels().size() == 1);

    const auto r2 = service.orchestrator().openFile(csvB, QStringList{QStringLiteral("csv")}, QString(), opt);
    REQUIRE(r2);
    CHECK(r2.value() == id1);              // 相同内容（不同文件名）复用同一 id
    CHECK(models.getModels().size() == 1); // 未新建数据集
    {
        // 内容寻址在 Rust catalog：模型契约不承担身份查询，直接问内核。
        const QByteArray sha = d1->contentSha256().toUtf8();
        const QByteArray fmt = QByteArrayLiteral("csv");
        CHECK(ps_catalog_find_sha(sha.constData(), fmt.constData()) == id1);
    }

    // 4) 不同内容 → 不同 id（身份不串味）。
    const QString csvC = dir.path() + QStringLiteral("/other.csv");
    {
        QFile cc(csvC);
        REQUIRE(cc.open(QIODevice::WriteOnly));
        cc.write("time,roll\n0,9.9\n1,8.8\n");
    }
    const auto r3 = service.orchestrator().openFile(csvC, QStringList{QStringLiteral("csv")}, QString(), opt);
    REQUIRE(r3);
    CHECK(r3.value() != id1);
    CHECK(models.getModels().size() == 2);
}

// psc 缓存与 dataset 身份共用内容指纹：缓存键只有内容指纹，size/mtime 已从
// saveCache/loadCache 接口移除、根本不参与。内容变了即使字节数相同，缓存也必须失效。
TEST_CASE("dataset: psc 缓存按内容指纹失效（同长度改写也重解析）")
{
    using namespace nextpilot::plotscope;
    using namespace nextpilot::plotscope::dataengine;
    using namespace nextpilot::plotscope::context;
    using namespace nextpilot::plotscope::dataengine;

    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString csv = dir.path() + QStringLiteral("/cache.csv");
    const QString psc = csv + QStringLiteral(".csv.psc");

    // 两次内容严格等长：只改数字值，不改行数/列宽，保证 size 恒定。
    const QByteArray v1 = "time,roll\n0,1.0\n1,2.0\n";
    const QByteArray v2 = "time,roll\n0,9.0\n1,8.0\n";
    REQUIRE(v1.size() == v2.size());

    auto writeCsv = [&](const QByteArray &data) {
        QFile f(csv);
        REQUIRE(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(data);
    };

    IngestOptions opt;
    opt.useCache = true;
    // 不设 bypassContentDedup：那样会跳过指纹计算、连带跳过缓存。
    // 两次加载各用全新 registry，内容去重自然不会命中，缓存路径独自承担失效判断。

    // 1) 首次加载：真解析 + 写 .psc，记录 v1 指纹。
    QFile::remove(psc);
    writeCsv(v1);
    const QString sha1 = contentFingerprint(csv);
    REQUIRE(!sha1.isEmpty());

    ModelService firstModels;
    DataEngineService first(firstModels);
    const auto r1 = first.orchestrator().openFile(csv, QStringList{QStringLiteral("csv")}, QString(), opt);
    REQUIRE(r1);
    REQUIRE(QFileInfo::exists(psc)); // 缓存确实落盘

    // 2) 单元级：缓存以内容指纹为键——同指纹命中，异指纹不命中。
    //    size/mtime 根本不在接口上，天然不可能误命中。
    const auto hit = Dataset::loadCache(psc, sha1);
    REQUIRE(hit.has_value());
    CHECK_FALSE(Dataset::loadCache(psc, QString(64, QLatin1Char('0'))).has_value());
    CHECK_FALSE(Dataset::loadCache(psc, QString()).has_value()); // 空指纹拒绝命中

    // 3) 改成等长的新内容：size 不变，指纹必变。
    writeCsv(v2);
    const QFileInfo fi2(csv);
    CHECK(fi2.size() == v1.size());
    const QString sha2 = contentFingerprint(csv);
    CHECK(sha2 != sha1);

    // 4) 全新 registry 重载：缓存里是 sha1、当前是 sha2 → 失效重解析，读到 v2 的 9.0。
    ModelService secondModels;
    DataEngineService second(secondModels);
    const auto r2 = second.orchestrator().openFile(csv, QStringList{QStringLiteral("csv")}, QString(), opt);
    REQUIRE(r2);
    const Dataset *d2 = secondModels.getModel(r2.value());
    REQUIRE(d2 != nullptr);
    CHECK(d2->contentSha256() == sha2); // 身份随内容更新

    const auto channels = d2->allChannels(16);
    const ChannelView *roll = nullptr;
    for (const auto &c : channels)
        if (c.column == QStringLiteral("roll"))
            roll = &c;
    REQUIRE(roll != nullptr);
    REQUIRE(roll->size() >= 2);
    CHECK(roll->value.at(0) == 9.0); // 旧 size+mtime 方案会错误命中缓存 → 这里会是 1.0 而失败
}

TEST_CASE("dataset: IDataEngineService 经 registerSingleton 由容器创建并持有（纯 VSCode 契约）")
{
    using namespace nextpilot::plotscope;

    // 建一份干净容器，把所有 registerSingleton descriptor 灌进去（对齐 Workbench::startup）。
    auto collection = std::make_shared<ServiceCollection>();
    for (const auto &d : instantiation::getSingletonServiceDescriptors())
        d.insert(*collection);
    InstantiationService services(collection);
    const instantiation::ServicesAccessor accessor = services.accessor();

    // 经契约取：容器首次 get 时由 SyncDescriptor 工厂创建 DataEngineService（含 recorders 依赖）。
    dataengine::IDataEngineService *viaContract = accessor.get(dataengine::kDataEngineServiceId);
    REQUIRE(viaContract != nullptr);
    // 同一容器再取：同一实例（容器持有、缓存语义）。
    CHECK(accessor.get(dataengine::kDataEngineServiceId) == viaContract);
    // 经契约访问真实能力，证明接口不是空壳。
    dataengine::IModelService *models = accessor.get(dataengine::kModelServiceId);
    REQUIRE(models != nullptr);
    CHECK(models->getModels().isEmpty());
}

TEST_CASE("dataset: serviceFrom 纯契约取数（无全局回退）")
{
    using namespace nextpilot::plotscope;

    // 容器内放一个契约服务实例（栈对象，容器只借不拥有）。
    dataengine::ModelService containerModels;
    dataengine::DataEngineService containerService(containerModels);
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(dataengine::kDataEngineServiceId, static_cast<dataengine::IDataEngineService *>(&containerService));
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(&containerModels));
    InstantiationService services(collection);
    const instantiation::ServicesAccessor accessor = services.accessor();

    dataengine::IDataEngineService *viaHelper = dataengine::serviceFrom(accessor);
    REQUIRE(viaHelper != nullptr);
    CHECK(viaHelper == static_cast<dataengine::IDataEngineService *>(&containerService));

    // 无服务的空 accessor：纯契约返回 nullptr，不再回退全局寄存器。
    const instantiation::ServicesAccessor empty;
    CHECK(dataengine::serviceFrom(empty) == nullptr);
}

TEST_CASE("dataset: data.load.pick 贡献到命令面板（GUI 导入入口可达）")
{
    using namespace nextpilot::plotscope;

    FakeCommandService fake;
    StubEditorService editors;
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::CommandService, static_cast<commands::ICommandService *>(&fake));
    collection->set(workbench::Extensions::EditorService, static_cast<workbench::IEditorService *>(&editors));
    InstantiationService services(collection);
    const auto accessor = services.accessor();
    fake.services = accessor;

    const QString pick = QStringLiteral("data.load.pick");
    auto hasPickInPalette = [&]() {
        for (const auto &item : workbench::menuRegistry().getMenuItems(workbench::MenuId::commandPalette()))
            if (item.command == pick)
                return true;
        return false;
    };
    CHECK_FALSE(hasPickInPalette()); // 构造前不在

    {
        contrib::data::DataImportContribution contribution(accessor);
        CHECK(commands::commandsRegistry().hasHandler(pick));
        const auto *meta = commands::commandsRegistry().getCommandPresentation(pick);
        REQUIRE(meta != nullptr);
        CHECK(meta->title == QStringLiteral("打开数据文件…"));
        // 核心断言：命令面板贡献点能搜到导入入口，对位 registerAction2 f1=true。
        CHECK(hasPickInPalette());
    }

    CHECK_FALSE(hasPickInPalette()); // dispose 后撤销
}
