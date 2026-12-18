#pragma once

// 数据集模型服务契约：对位 VSCode `src/vs/editor/common/services/model.ts` 的 IModelService。
//
// 契约只覆盖"模型表"本身：登记模型、按标识取模型、列出模型、销毁模型、增删事件。
// 资源→模型的解析归 IDataModelService（对位 ITextModelService），摄取编排与派生计算
// 不挂在本契约上——与基准 IModelService 不承担 URI 解析、不承担文本编辑的切分一致。
//
// 承载差异（C++ 与数据侧，登记在 tools/ci/vscode-alignment-baseline.toml）：
//   - 基准 getModel(resource: URI)：数据侧模型标识是会话期 DatasetId（int）；
//     内容身份（sha）归 Rust catalog，不在本契约。
//   - 基准 getModels(): ITextModel[]：C++ 侧返回 DatasetId 列表，取模型再经 getModel(id)。

#include "platform/instantiation/common/instantiation.h"

#include "base/common/event.h"
#include "Dataset.h"

#include <QVector>

#include <memory>

namespace nextpilot::plotscope::dataengine {

class IModelService
{
public:
    virtual ~IModelService() = default;

    // 对位基准 `createModel(value, languageSelection, resource?, isForSimpleWidget?)`：
    // 数据侧模型由解析器/录制产生后登记进表；测试与回放据此造模型。
    virtual DatasetId createModel(Dataset model) = 0;

    // 对位基准 `getModel(resource)`。
    virtual const Dataset *getModel(DatasetId id) const = 0;

    // 对位基准 `getModels()`。
    virtual QVector<DatasetId> getModels() const = 0;

    // 对位基准 `destroyModel(resource)`。
    virtual void destroyModel(DatasetId id) = 0;

    // 对位基准 `onModelAdded` / `onModelRemoved`。
    virtual foundation::Event<DatasetId> onModelAdded() const = 0;
    virtual foundation::Event<DatasetId> onModelRemoved() const = 0;
};

constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<IModelService> kModelServiceId{"modelService"};

} // namespace nextpilot::plotscope::dataengine
