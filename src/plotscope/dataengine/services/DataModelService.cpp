#include "DataModelService.h"

#include "IDataEngineService.h"
#include "IngestOrchestrator.h"
// 实现头（内部面 static_cast 取模型表用）；它自身 include 了契约头 modelService.h。
// 不在此再写 "modelService.h"：Windows 文件系统不分大小写，两个写法命中同一文件。
#include "ModelService.h"

#include "DataFormatRegistry.h"

#include "platform/instantiation/common/extensions.h"

#include <memory>

namespace nextpilot::plotscope::dataengine {

namespace {

QString resourceKey(const foundation::URI &resource) { return resource.toString(); }

} // namespace

DataModelService::DataModelService(IDataEngineService *engine, IModelService *models)
    : m_engine(engine), m_models(models)
{
}

DataModelService::~DataModelService() = default;

bool DataModelService::canHandleResource(const foundation::URI &resource) const
{
    const QString scheme = resource.scheme();
    if (m_providers.contains(scheme))
        return true;
    if (scheme != QStringLiteral("file"))
        return false;
    // 内置来源：后缀命中已声明格式即认；首行嗅探要读字节，属解析期判定，不在这里做。
    return !DataFormatRegistry::instance().formatForPath(resource.path()).isEmpty();
}

bool DataModelService::hasModel(const foundation::URI &resource) const
{
    return m_modelsByResource.contains(resourceKey(resource));
}

const Dataset *DataModelService::openFileResource(const foundation::URI &resource)
{
    auto opened = m_engine->orchestrator().openFile(resource.path());
    if (!opened.ok())
        return nullptr;
    const Dataset *model = m_models->getModel(opened.value());
    if (!model)
        return nullptr;
    m_modelsByResource.insert(resourceKey(resource), opened.value());
    return model;
}

const Dataset *DataModelService::openProvidedResource(const foundation::URI &resource)
{
    IDataModelContentProvider *provider = m_providers.value(resource.scheme());
    if (!provider)
        return nullptr;
    QString error;
    const Dataset provided = provider->provideModelContent(resource, &error);
    if (provided.isNull())
        return nullptr;
    const DatasetId id = m_models->createModel(provided);
    m_modelsByResource.insert(resourceKey(resource), id);
    return m_models->getModel(id);
}

std::unique_ptr<base::IReference<const Dataset>> DataModelService::createModelReference(const foundation::URI &resource)
{
    const Dataset *model = nullptr;

    // 缓存命中：同一资源重复打开借出同一模型（对位基准 ModelService 的按资源查表）。
    const QString key = resourceKey(resource);
    const auto known = m_modelsByResource.constFind(key);
    if (known != m_modelsByResource.constEnd())
    {
        model = m_models->getModel(known.value());
        if (!model)
            m_modelsByResource.erase(known); // 模型已被销毁：缓存失效，按新资源重新解析
    }

    if (!model)
    {
        model =
            resource.scheme() == QStringLiteral("file") ? openFileResource(resource) : openProvidedResource(resource);
    }
    if (!model)
        return nullptr;

    // 借条只管"借出期间可用"：模型所有权在模型表，释放时无动作
    // （基准的引用计数销毁语义由 IModelService::destroyModel 显式承载）。
    return std::make_unique<base::Reference<const Dataset>>(model, [] {});
}

std::unique_ptr<base::IDisposable> DataModelService::registerModelContentProvider(const QString &scheme,
                                                                                  IDataModelContentProvider *provider)
{
    if (scheme.isEmpty() || !provider)
        return base::toDisposable([] {});
    m_providers.insert(scheme, provider);
    return base::toDisposable([this, scheme, provider] {
        if (m_providers.value(scheme) == provider)
            m_providers.remove(scheme);
    });
}

} // namespace nextpilot::plotscope::dataengine

namespace {

// 对位 VSCode：`registerSingleton(IDataModelService, SyncDescriptor)` —— 容器持有实例、
// 首次 get 时创建；依赖从 accessor 取，dispose 时容器 delete。
struct DataModelServiceRegistrar
{
    DataModelServiceRegistrar() noexcept
    {
        using nextpilot::plotscope::dataengine::IDataModelService;
        using nextpilot::plotscope::dataengine::kDataEngineServiceId;
        using nextpilot::plotscope::dataengine::kDataModelServiceId;
        using nextpilot::plotscope::dataengine::kModelServiceId;
        using nextpilot::plotscope::instantiation::registerSingleton;
        using nextpilot::plotscope::instantiation::ServicesAccessor;
        using nextpilot::plotscope::instantiation::SyncDescriptor;

        registerSingleton(
            kDataModelServiceId,
            SyncDescriptor<IDataModelService>([](const ServicesAccessor &accessor) -> IDataModelService * {
                auto *models =
                    static_cast<nextpilot::plotscope::dataengine::ModelService *>(accessor.get(kModelServiceId));
                return std::make_unique<nextpilot::plotscope::dataengine::DataModelService>(
                           accessor.get(kDataEngineServiceId), models)
                    .release();
            }));
    }
};
[[maybe_unused]] const DataModelServiceRegistrar g_dataModelServiceRegistered;

} // namespace
