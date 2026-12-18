#include "DataEngineService.h"

#include "platform/instantiation/common/extensions.h"
#include "recording/Recorders.h"

namespace nextpilot::plotscope::dataengine {

DataEngineService::DataEngineService(nextpilot::plotscope::rec::Recorders *recorders)
    : m_pipeline(m_datasets), m_orchestrator(m_datasets, m_pipeline, recorders)
{
}

DataEngineService::~DataEngineService() = default;

namespace {

// 对位 VSCode：`registerSingleton(IDataEngineService, SyncDescriptor)` —— 容器持有实例、
// 首次 get 时创建（工厂从 accessor 取 recorders 依赖），dispose 时容器 delete。
// 无进程级全局指针/双轨回退；命令 handler 统一 serviceFrom(accessor)=accessor.get。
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
                    // make_unique().release()：构造失败以异常上报（不用裸 new，满足
                    // clang-tidy 23 的 bugprone-unhandled-exception-at-new）。
                    return std::make_unique<DataEngineService>(accessor.get(rec::kRecordersService)).release();
                }));
    }
};
[[maybe_unused]] const DataEngineServiceRegistrar g_dataEngineServiceRegistered;

} // namespace

} // namespace nextpilot::plotscope::dataengine
