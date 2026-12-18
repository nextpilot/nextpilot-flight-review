#include "ModelService.h"

#include "platform/instantiation/common/extensions.h"

namespace nextpilot::plotscope::dataengine {

ModelService::ModelService(QObject *parent) : QObject(parent) {}

ModelService::~ModelService()
{
    // 模型表整体销毁 = 全部模型移除：先按契约发一遍 onModelRemoved，让持裸指针的
    // 视图先解绑，再析构表。
    m_table.clear();
}

DatasetId ModelService::createModel(Dataset model) { return m_table.add(std::move(model)); }

const Dataset *ModelService::getModel(DatasetId id) const { return m_table.get(id); }

QVector<DatasetId> ModelService::getModels() const { return m_table.ids(); }

void ModelService::destroyModel(DatasetId id) { m_table.remove(id); }

foundation::Event<DatasetId> ModelService::onModelAdded() const
{
    return [this](foundation::EventType<DatasetId>::Listener listener) -> std::unique_ptr<base::IDisposable> {
        const QMetaObject::Connection conn =
            QObject::connect(&m_table, &DatasetTable::datasetAdded, const_cast<ModelService *>(this),
                             [listener = std::move(listener)](DatasetId id) { listener(id); });
        return base::toDisposable([conn] { QObject::disconnect(conn); });
    };
}

foundation::Event<DatasetId> ModelService::onModelRemoved() const
{
    return [this](foundation::EventType<DatasetId>::Listener listener) -> std::unique_ptr<base::IDisposable> {
        const QMetaObject::Connection conn =
            QObject::connect(&m_table, &DatasetTable::datasetRemoved, const_cast<ModelService *>(this),
                             [listener = std::move(listener)](DatasetId id) { listener(id); });
        return base::toDisposable([conn] { QObject::disconnect(conn); });
    };
}

namespace {

// 对位 VSCode：`registerSingleton(IModelService, SyncDescriptor)` —— 容器持有实例、
// 首次 get 时创建（无依赖），dispose 时容器 delete。
struct ModelServiceRegistrar
{
    ModelServiceRegistrar() noexcept
    {
        using instantiation::registerSingleton;
        using instantiation::SyncDescriptor;
        registerSingleton(kModelServiceId,
                          SyncDescriptor<IModelService>([](const instantiation::ServicesAccessor &) -> IModelService * {
                              return std::make_unique<ModelService>().release();
                          }));
    }
};
[[maybe_unused]] const ModelServiceRegistrar g_modelServiceRegistered;

} // namespace

} // namespace nextpilot::plotscope::dataengine
