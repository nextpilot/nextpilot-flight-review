// IDataModelService 契约验收（doctest，对位 VSCode ITextModelService）：
//   1. file: 资源可判定、可解析，重复打开借出同一模型；
//   2. 未声明后缀的资源不接管，解析返回 nullptr；
//   3. 外置 provider 按 scheme 注册，撤销后不再生效。

#include "doctest/doctest.h"

#include "DataEngineService.h"
#include "DataFormatRegistry.h"
#include "Dataset.h"
#include "IDataEngineService.h"
#include "base/common/uri.h"
#include "dataengine/common/services/dataModelService.h"
#include "platform/instantiation/common/extensions.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/instantiation/common/instantiationService.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QString>

#include <memory>

namespace {

using nextpilot::plotscope::dataengine::Dataset;
using nextpilot::plotscope::dataengine::IDataModelContentProvider;
using nextpilot::plotscope::dataengine::modelResolverFrom;
using nextpilot::plotscope::foundation::URI;
using nextpilot::plotscope::instantiation::getSingletonServiceDescriptors;
using nextpilot::plotscope::instantiation::InstantiationService;
using nextpilot::plotscope::instantiation::ServiceCollection;

// 测试用外置提供者：只记调用次数，可选地拒收。
class FakeContentProvider final : public IDataModelContentProvider
{
public:
    Dataset provideModelContent(const URI &resource, QString *error) override
    {
        Q_UNUSED(resource)
        ++calls;
        if (fail)
        {
            if (error)
                *error = QStringLiteral("测试拒收");
            return {};
        }
        return Dataset::create(QStringLiteral("自定义源"), QStringLiteral("demo"));
    }

    int calls = 0;
    bool fail = false;
};

} // namespace

TEST_CASE("dataModelService: file 资源解析并重复借出同一模型")
{
    // 格式身份表是"某后缀能不能打开"的唯一真相：本用例显式声明 csv。
    auto &formats = nextpilot::plotscope::dataengine::DataFormatRegistry::instance();
    formats.clear();
    QJsonObject csv;
    csv.insert(QStringLiteral("id"), QStringLiteral("csv"));
    csv.insert(QStringLiteral("extensions"), QJsonArray{QStringLiteral(".csv")});
    REQUIRE(formats.declare(QStringLiteral("data-model-service-test"), csv));

    auto collection = std::make_shared<ServiceCollection>();
    for (const auto &descriptor : getSingletonServiceDescriptors())
        descriptor.insert(*collection);
    InstantiationService services(collection);
    auto accessor = services.accessor();

    auto *resolver = modelResolverFrom(accessor);
    REQUIRE(resolver != nullptr);

    const QString fixture = QString::fromUtf8(PS_TEST_FIXTURE_DIR) + QStringLiteral("/demo_flight.csv");
    const URI resource = URI::file(fixture);

    CHECK(resolver->canHandleResource(resource));
    CHECK_FALSE(resolver->hasModel(resource));

    auto loaded = resolver->createModelReference(resource);
    REQUIRE(loaded != nullptr);
    REQUIRE(loaded->object() != nullptr);
    CHECK(resolver->hasModel(resource));

    // 重复打开：同一资源借出同一模型，不重复解析。
    auto again = resolver->createModelReference(resource);
    REQUIRE(again != nullptr);
    CHECK(again->object() == loaded->object());

    formats.clear();
}

TEST_CASE("dataModelService: 未声明后缀的资源不接管")
{
    nextpilot::plotscope::dataengine::DataFormatRegistry::instance().clear();

    auto collection = std::make_shared<ServiceCollection>();
    for (const auto &descriptor : getSingletonServiceDescriptors())
        descriptor.insert(*collection);
    InstantiationService services(collection);
    auto accessor = services.accessor();

    auto *resolver = modelResolverFrom(accessor);
    REQUIRE(resolver != nullptr);

    const URI unknown = URI::file(QStringLiteral("/tmp/未声明格式.zzz"));
    CHECK_FALSE(resolver->canHandleResource(unknown));
    CHECK(resolver->createModelReference(unknown) == nullptr);
    CHECK_FALSE(resolver->hasModel(unknown));
}

TEST_CASE("dataModelService: 外置 provider 注册后接管，撤销后不再接管")
{
    auto collection = std::make_shared<ServiceCollection>();
    for (const auto &descriptor : getSingletonServiceDescriptors())
        descriptor.insert(*collection);
    InstantiationService services(collection);
    auto accessor = services.accessor();

    auto *resolver = modelResolverFrom(accessor);
    REQUIRE(resolver != nullptr);

    const URI stream = URI(QStringLiteral("custom"), {}, QStringLiteral("/stream"));
    CHECK_FALSE(resolver->canHandleResource(stream));

    FakeContentProvider provider;
    auto subscription = resolver->registerModelContentProvider(QStringLiteral("custom"), &provider);
    REQUIRE(subscription != nullptr);
    CHECK(resolver->canHandleResource(stream));

    auto loaded = resolver->createModelReference(stream);
    REQUIRE(loaded != nullptr);
    REQUIRE(loaded->object() != nullptr);
    CHECK(provider.calls == 1);

    subscription->dispose();
    CHECK_FALSE(resolver->canHandleResource(stream));
}
