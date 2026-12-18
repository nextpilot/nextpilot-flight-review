#include "DataEngineService.h"

#include "platform/instantiation/common/extensions.h"
#include "recording/Recorders.h"

namespace nextpilot::plotscope::dataengine {

DataEngineService::DataEngineService(ModelService &models, nextpilot::plotscope::rec::Recorders *recorders)
    : m_pipeline(models.table()), m_orchestrator(models.table(), m_pipeline, recorders)
{
}

DataEngineService::~DataEngineService() = default;

namespace {

// 对位 VSCode：`registerSingleton(IDataEngineService, SyncDescriptor)` —— 容器持有实例、
// 首次 get 时创建（工厂从 accessor 取模型表与 recorders 依赖），dispose 时容器 delete。
//
// 自注册 TU：静态对象在加载期把 descriptor 塞进容器（对位 VSCode 模块副作用导入）。
// 构造函数标 noexcept 满足 clang-tidy 23 的 bugprone-throwing-static-initialization。
struct DataEngineServiceRegistrar
{
    DataEngineServiceRegistrar() noexcept
    {
        using instantiation::registerSingleton;
        using instantiation::ServicesAccessor;
        registerSingleton(
            kDataEngineServiceId,
            instantiation::SyncDescriptor<IDataEngineService>(
                [](const ServicesAccessor &accessor) -> IDataEngineService * {
                    // 模型表是容器里已注册的单例；本类只借其表，不接管生命周期。
                    auto *models = static_cast<ModelService *>(accessor.get(kModelServiceId));
                    // make_unique().release()：构造失败以异常上报（不用裸 new，满足
                    // clang-tidy 23 的 bugprone-unhandled-exception-at-new）。
                    return std::make_unique<DataEngineService>(*models, accessor.get(rec::kRecordersService)).release();
                }));
    }
};
[[maybe_unused]] const DataEngineServiceRegistrar g_dataEngineServiceRegistered;

} // namespace

} // namespace nextpilot::plotscope::dataengine
