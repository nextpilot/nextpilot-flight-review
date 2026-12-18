#pragma once

// 数据中枢：进程级持有 DatasetTable（保活容器，find 已下沉 Rust）与摄取编排
// （IngestPipeline / IngestOrchestrator；source 运行时数据内联在编排器）与派生宿主。实时连接并入编排器
// （live/file 同一"源+解析绑定+数据集"编排）；录制路归 ps_recording 模块
// （DI 单例 rec::kRecordersService），本中枢只引用、不持有。
//
// 装配形态：DataEngineService 实现 IDataEngineService 契约，由 DI 容器经
// registerSingleton(kDataEngineServiceId, ...) 持有生命周期；调用方统一经
// ServicesAccessor::get(kDataEngineServiceId) 取用，无进程级全局指针/双轨回退。

#include "IDataEngineService.h"

namespace nextpilot::plotscope::dataengine {

class DataEngineService final : public IDataEngineService
{
public:
    // recorders：录制旁路引用（ps_recording DI 单例），可空（独立测试/headless 无录制）。
    explicit DataEngineService(nextpilot::plotscope::rec::Recorders *recorders = nullptr);
    ~DataEngineService() override;

    nextpilot::plotscope::dataengine::DatasetTable &datasets() override { return m_datasets; }
    const nextpilot::plotscope::dataengine::DatasetTable &datasets() const override { return m_datasets; }
    nextpilot::plotscope::context::IngestPipeline &pipeline() override { return m_pipeline; }
    nextpilot::plotscope::context::IngestOrchestrator &orchestrator() override { return m_orchestrator; }
    // 派生序列（data.derive/data.filter/data.state 的会话期结果）：不写回原始
    // dataset，供数据树 data.derive.list 与画布通道名穿透读取。普通运行时容器，
    // 已退役独立 DerivedSeriesStore 类/cpp（配方随 workspace sources 落 IStorageService）。
    DerivedSeriesTable &derived() override { return m_derived; }

private:
    // 声明顺序 = 构造顺序：pipeline 依赖 datasets，orchestrator 依赖前两者。
    nextpilot::plotscope::dataengine::DatasetTable m_datasets;
    DerivedSeriesTable m_derived;
    nextpilot::plotscope::context::IngestPipeline m_pipeline;
    nextpilot::plotscope::context::IngestOrchestrator m_orchestrator;
};

// 命令 handler 取数口：纯 VSCode 契约——只从 ServicesAccessor 取容器服务，
// 无进程级全局指针/双轨回退（那是对位 VSCode 时不该存在的私有机制）。
inline IDataEngineService *serviceFrom(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    return accessor.get(kDataEngineServiceId);
}

} // namespace nextpilot::plotscope::dataengine
