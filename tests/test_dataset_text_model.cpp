// dataset → ITextModelService 契约验收：
//   1. dataset:/ URI 解析成虚拟文本文档（逻辑行=t,value，snapshot=LOD 投影）；
//   2. 同 URI 共享一份模型，引用计数按借条归还；
//   3. file:/ 外部资源先挂起借条，数据集被打开后 resolve；
//   4. IFileService 只做 scheme 能力探测；
//   5. resolver 归 minimal、领域 provider 经 registerTextModelContentProvider 贡献——
//      与生产装配（workbench 注册 TextModelResolverService + core.dataset 注册 provider）
//      同一契约形状；
//   6. 内容来源声明归 core.dataset：不装 core.dataTable 也能解析，撤销精确收回四个 scheme。

#include "doctest/doctest.h"

#include "DataEngineService.h"
#include "Dataset.h"
#include "DatasetTable.h"
#include "DatasetTextModel.h"
#include "DatasetTextModelContribution.h"
#include "DatasetTextModelProvider.h"
#include "base/common/lifecycle.h"
#include "platform/files/common/files.h"
#include "platform/files/common/fileService.h"
#include "platform/instantiation/common/extensions.h"
#include "platform/instantiation/common/instantiationService.h"
#include "platform/uriIdentity/common/uriIdentity.h"
#include "workbench/services/textmodelResolver/common/textModelResolverService.h"
#include "workbench/workbench.common.main.h"

using namespace nextpilot::plotscope;

namespace {

struct DataHub
{
    DataHub() : m_models(new dataengine::ModelService()), m_service(new dataengine::DataEngineService(*m_models)) {}
    ~DataHub()
    {
        delete m_service;
        delete m_models;
    }
    dataengine::DataEngineService *operator->() { return m_service; }
    dataengine::DataEngineService *service() { return m_service; }
    dataengine::ModelService *models() { return m_models; }

private:
    dataengine::ModelService *m_models = nullptr;
    dataengine::DataEngineService *m_service = nullptr;
};

// 组合被测契约：minimal resolver + dataset 领域 provider（与生产装配同一形状）。
struct TextModelHub
{
    explicit TextModelHub(dataengine::IModelService *models) : provider(models)
    {
        for (const QString &scheme : dataengine::datasetTextModelSchemes())
            resolver.registerTextModelContentProvider(scheme, &provider);
    }
    dataengine::DatasetTextModelContentProvider provider;
    editor::TextModelResolverService resolver{nullptr, nullptr};
};

dataengine::Dataset makeFlight()
{
    auto dataset = dataengine::Dataset::create(QStringLiteral("flight"), QStringLiteral("csv"));
    dataset.addTable(QStringLiteral("imu"), QVector<double>{0.0, 1.0, 2.0});
    dataset.addF64Column(QStringLiteral("imu"), QStringLiteral("x"), QStringLiteral("m"),
                         QVector<double>{1.0, 2.0, 3.0});
    return dataset;
}

struct FakeFileProvider final : files::IFileSystemProvider
{
    bool stat(const foundation::URI &, files::IStat &out) const override
    {
        out.type = files::FileType::File;
        out.size = 11;
        return true;
    }
};

} // namespace

TEST_CASE("dataset text model: channel URI resolves to virtual text document")
{
    DataHub hub;
    const dataengine::DatasetId id = hub.models()->createModel(makeFlight());
    TextModelHub modelHub(hub.models());
    auto &service = modelHub.resolver;

    const auto uri =
        dataengine::makeDatasetResourceUri(QString::number(id), QStringLiteral("imu"), QStringLiteral("x"));
    auto ticket = service.createModelReference(uri);
    REQUIRE(ticket != nullptr);
    // 数据已在内存：deferred 同步 settle，晚订阅的 onDidResolve 立即重放。
    CHECK(ticket->object() != nullptr);

    int resolved = 0;
    bool resolveObjectOk = false; // 回调内只记录值：MSVC 下 CHECK 宏在 lambda 内会生成无法解析的 doctest Result 符号
    auto subscription =
        ticket->onDidResolve()([&](const base::AsyncResolvedEvent<editor::IResolvedTextEditorModel> &event) {
            ++resolved;
            resolveObjectOk = (event.object != nullptr);
        });
    CHECK(resolved == 1);
    CHECK(resolveObjectOk);
    REQUIRE(ticket->object() != nullptr);

    auto *textModel = ticket->object()->textEditorModel();
    REQUIRE(textModel != nullptr);
    CHECK(textModel->uri().scheme() == QStringLiteral("dataset"));
    CHECK(textModel->getLineCount() == 3);
    CHECK(textModel->getLineContent(1) == QStringLiteral("0,1"));
    CHECK(textModel->getLineContent(3) == QStringLiteral("2,3"));
    CHECK(textModel->isReadonly());

    auto snapshot = ticket->object()->createSnapshot();
    REQUIRE(snapshot != nullptr);
    CHECK(snapshot->read().startsWith(QStringLiteral("x,min,max")));
    CHECK_FALSE(snapshot->read().isEmpty());

    subscription->dispose();
    ticket->dispose();
}

TEST_CASE("dataset text model: same URI shares one model until last reference released")
{
    DataHub hub;
    const dataengine::DatasetId id = hub.models()->createModel(makeFlight());
    TextModelHub modelHub(hub.models());
    auto &service = modelHub.resolver;
    const auto uri =
        dataengine::makeDatasetResourceUri(QString::number(id), QStringLiteral("imu"), QStringLiteral("x"));

    auto first = service.createModelReference(uri);
    auto second = service.createModelReference(uri);
    REQUIRE(first->object() != nullptr);
    CHECK(second->object() == first->object());

    first->dispose();
    CHECK(second->object() != nullptr);
    CHECK(second->object()->textEditorModel()->getLineCount() == 3);
    second->dispose();
}

TEST_CASE("dataset text model: file URI waits until dataset is opened")
{
    DataHub hub;
    TextModelHub modelHub(hub.models());
    auto &service = modelHub.resolver;
    const auto uri = foundation::URI::parse(QStringLiteral("file:/tmp/flight.ulg?table=imu&column=x"));

    auto ticket = service.createModelReference(uri);
    REQUIRE(ticket != nullptr);
    CHECK(ticket->object() == nullptr); // ulg 还没打开：借条挂着，不 reject

    int resolved = 0;
    int rejected = 0;
    auto resolveSub =
        ticket->onDidResolve()([&](const base::AsyncResolvedEvent<editor::IResolvedTextEditorModel> &) { ++resolved; });
    auto rejectSub = ticket->onDidReject()([&](const QString &) { ++rejected; });

    hub.models()->createModel(makeFlight()); // 用户打开 ulg → 摄取完成 → datasetAdded
    CHECK(resolved == 1);
    CHECK(rejected == 0);
    REQUIRE(ticket->object() != nullptr);
    CHECK(ticket->object()->textEditorModel()->getLineCount() == 3);

    resolveSub->dispose();
    rejectSub->dispose();
    ticket->dispose();
}

TEST_CASE("dataset text model: IFileService probes file scheme capability only")
{
    files::FileService fileService;
    FakeFileProvider provider;
    auto registration = fileService.registerProvider(QStringLiteral("file"), &provider);
    REQUIRE(registration != nullptr);

    editor::TextModelResolverService service(&fileService, nullptr);
    CHECK(service.canHandleResource(foundation::URI::parse(QStringLiteral("file:/tmp/flight.ulg"))));
    CHECK_FALSE(service.canHandleResource(foundation::URI::parse(QStringLiteral("bogus:/x"))));

    files::IStat stat;
    CHECK(fileService.resolve(foundation::URI::parse(QStringLiteral("file:/tmp/flight.ulg")), stat));
    CHECK(stat.size == 11);

    registration->dispose();
}

TEST_CASE("dataset text model: createSyntheticDocument produces in-memory document consumable via snapshot")
{
    DataHub hub;
    TextModelHub modelHub(hub.models());
    auto &service = modelHub.resolver;

    auto ticket =
        service.createSyntheticDocument(QStringLiteral("通道解析失败：列不存在"), QStringLiteral("plaintext"));
    REQUIRE(ticket != nullptr);
    // 合成文档同步 resolve：object() 立即可用，snapshot.read() 回读初始文本。
    REQUIRE(ticket->object() != nullptr);
    auto snapshot = ticket->object()->createSnapshot();
    REQUIRE(snapshot != nullptr);
    CHECK(snapshot->read() == QStringLiteral("通道解析失败：列不存在"));

    int resolved = 0;
    ticket->onDidResolve()([&](const base::AsyncResolvedEvent<editor::IResolvedTextEditorModel> &) { ++resolved; });
    CHECK(resolved == 1); // 晚订阅重放：对位已 settle 的 Promise.then
    ticket->dispose();
}

TEST_CASE("dataset text model: unresolved dataset channel rejects with reason on onDidReject")
{
    DataHub hub; // 空数据服务：dataset scheme 有 provider 但解析不到数据集 → reject
    TextModelHub modelHub(hub.models());
    auto &service = modelHub.resolver;
    const auto uri = foundation::URI(QStringLiteral("dataset"), {}, QStringLiteral("/ghost/imu/x"));

    auto ticket = service.createModelReference(uri);
    REQUIRE(ticket != nullptr);
    CHECK(ticket->object() == nullptr);

    int rejected = 0;
    QString reason;
    auto sub = ticket->onDidReject()([&](const QString &r) {
        ++rejected;
        reason = r;
    });
    CHECK(rejected == 1); // 同步 reject 晚订阅重放
    CHECK(reason.contains(QStringLiteral("cannot resolve resource")));

    sub->dispose();
    ticket->dispose();
}

TEST_CASE("dataset text model: IUriIdentityService/ITextModelService 经 registerWorkbenchServices 由容器装配")
{
    // 复现 Workbench.startup → registerWorkbenchServices：全局 descriptor 表 →
    // ServiceCollection → InstantiationService。证明 IFileService/IUriIdentityService/
    // ITextModelService 由 minimal workbench 注册（contrib 不自注册），按 id 取用。
    workbench::registerWorkbenchServices();

    auto collection = std::make_shared<instantiation::ServiceCollection>();
    for (const auto &descriptor : instantiation::getSingletonServiceDescriptors())
        descriptor.insert(*collection);

    instantiation::InstantiationService services(collection);
    auto *fileService = services.accessor().get(files::kFileService);
    REQUIRE(fileService != nullptr);
    auto *uriIdentity = services.accessor().get(uriIdentity::kUriIdentityService);
    REQUIRE(uriIdentity != nullptr);
    auto *textModels = services.accessor().get(editor::kTextModelService);
    REQUIRE(textModels != nullptr);

    // IUriIdentityService 实例可用：canonical 化在注入实例上真实生效。
    auto canonical = uriIdentity->asCanonicalUri(foundation::URI::parse(QStringLiteral("dataset:/a/../b")));
    CHECK(canonical.scheme() == QStringLiteral("dataset"));

    // ITextModelService 是同一个 TextModelResolverService 实例：合成文档经契约取用。
    auto ticket = textModels->createSyntheticDocument(QStringLiteral("注入 OK"), QStringLiteral("plaintext"));
    REQUIRE(ticket != nullptr);
    REQUIRE(ticket->object() != nullptr);
    CHECK(ticket->object()->createSnapshot()->read() == QStringLiteral("注入 OK"));
    ticket->dispose();
}

TEST_CASE("dataset text model: 内容来源归 core.dataset，表格编辑器不装也能解析")
{
    // 解耦验收：四个 scheme 的注册属数据集领域，plot 取数不依赖 core.dataTable 是否加载。
    DataHub hub;
    const dataengine::DatasetId id = hub.models()->createModel(makeFlight());

    auto collection = std::make_shared<instantiation::ServiceCollection>();
    editor::TextModelResolverService resolver{nullptr, nullptr};
    editor::ITextModelService *textModels = &resolver;
    collection->set(editor::kTextModelService, textModels);
    collection->set(dataengine::kModelServiceId, static_cast<dataengine::IModelService *>(hub.models()));
    instantiation::InstantiationService services(collection);

    const auto uri =
        dataengine::makeDatasetResourceUri(QString::number(id), QStringLiteral("imu"), QStringLiteral("x"));
    {
        // 只装 core.dataset 这一个 contribution，装配面上不出现任何 editor contribution。
        contrib::data::DatasetTextModelContribution contribution(services.accessor());
        auto ticket = resolver.createModelReference(uri);
        REQUIRE(ticket != nullptr);
        REQUIRE(ticket->object() != nullptr);
        CHECK(ticket->object()->textEditorModel()->getLineCount() == 3);
        CHECK(ticket->object()->textEditorModel()->getLineContent(1) == QStringLiteral("0,1"));
        ticket->dispose();
    }

    // dispose 精确收回四个 scheme：来源消失后是 reject（object 为空），不是静默留下旧 provider。
    auto after = resolver.createModelReference(uri);
    REQUIRE(after != nullptr);
    CHECK(after->object() == nullptr);
    after->dispose();
}
