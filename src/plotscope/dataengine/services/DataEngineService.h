#pragma once

// 数据引擎的编排面：摄取编排（IngestPipeline / IngestOrchestrator，source 运行时数据
// 内联在编排器）与派生宿主。模型表不在这里——数据集由 ModelService 兑现 IModelService。
// 实时连接并入编排器（live/file 同一"源+解析绑定+数据集"编排）；录制路归 ps_recording
// 模块（DI 单例 rec::kRecordersService），本类只引用、不持有。
//
// 装配形态：DataEngineService 实现 IDataEngineService 契约，由 DI 容器经
// registerSingleton(kDataEngineServiceId, ...) 持有生命周期；模型表经
// accessor.get(kModelServiceId) 取用。

#include "IDataEngineService.h"

#include "ModelService.h"

namespace nextpilot::plotscope::dataengine {

class DataEngineService final : public IDataEngineService
{
public:
    // models：模型表宿主（容器单例，本类只借表不拥有）；recorders：录制旁路引用，可空。
    explicit DataEngineService(ModelService &models, nextpilot::plotscope::rec::Recorders *recorders = nullptr);
    ~DataEngineService() override;

    nextpilot::plotscope::context::IngestPipeline &pipeline() override { return m_pipeline; }
    nextpilot::plotscope::context::IngestOrchestrator &orchestrator() override { return m_orchestrator; }
    // 派生序列（data.derive/data.filter/data.state 的会话期结果）：不写回原始
    // dataset，供数据树 data.derive.list 与画布通道名穿透读取。普通运行时容器，
    // 已退役独立 DerivedSeriesStore 类/cpp（配方随 workspace sources 落 IStorageService）。
    DerivedSeriesTable &derived() override { return m_derived; }

private:
    // 声明顺序 = 构造顺序：pipeline 绑定模型表，orchestrator 依赖 pipeline。
    DerivedSeriesTable m_derived;
    nextpilot::plotscope::context::IngestPipeline m_pipeline;
    nextpilot::plotscope::context::IngestOrchestrator m_orchestrator;
};

// 命令 handler 取数口：纯 VSCode 契约——只从 ServicesAccessor 取服务，
// 无进程级全局指针/双轨回退。
inline IDataEngineService *serviceFrom(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    return accessor.get(kDataEngineServiceId);
}

inline IModelService *modelsFrom(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    return accessor.get(kModelServiceId);
}

} // namespace nextpilot::plotscope::dataengine
