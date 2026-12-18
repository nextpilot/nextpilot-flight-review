#pragma once

// 数据集模型服务实现：对位 VSCode `src/vs/editor/common/services/modelService.ts` 的 ModelService。
//
// 持有会话期模型表（DatasetTable 按 id 保活 Rust PsDataset 句柄），只兑现 IModelService
// 的模型表语义；资源解析、摄取编排、派生计算都不在本类。
//
// 内部面 table() 只给数据引擎实现层用（摄取编排要直接 add/getMutable/syncIdentity，
// 录制回放要 addWithStableId）；业务消费者一律走 IModelService，不拿表。

#include "modelService.h"

#include "DatasetTable.h"

#include <QObject>

#include <memory>

namespace nextpilot::plotscope::dataengine {

class ModelService final : public QObject, public IModelService
{
    Q_OBJECT
public:
    explicit ModelService(QObject *parent = nullptr);
    ~ModelService() override;

    DatasetId createModel(Dataset model) override;
    const Dataset *getModel(DatasetId id) const override;
    QVector<DatasetId> getModels() const override;
    void destroyModel(DatasetId id) override;
    base::Event<DatasetId> onModelAdded() const override;
    base::Event<DatasetId> onModelRemoved() const override;

    // 实现内部面（不进契约）。
    DatasetTable &table() { return m_table; }
    const DatasetTable &table() const { return m_table; }

private:
    DatasetTable m_table;
};

} // namespace nextpilot::plotscope::dataengine
