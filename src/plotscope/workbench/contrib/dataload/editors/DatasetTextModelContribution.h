#pragma once

// 数据集资源的内容来源声明：向 ITextModelService 注册 dataset: / file: / stream: / serial:
// 四个 scheme（清单由 dataset 领域导出，见 DatasetTextModel.h 的 datasetTextModelSchemes）。
// scheme 的拥有者注册自己的 content provider，与编辑器声明（contributes.customEditors）无关：
// 表格编辑器不在时，绘图取数仍可用。本类解掉的是「注册挂在 DataTableEditorContribution 上」的
// 运行期耦合，不是把文件搬出编辑器目录。
//
// 承载差异：基准按 scheme 分别注册 provider（file: 在 files 侧、各扩展注册各自 scheme）；
// 本仓四种 origin 共享同一段「按 origin 反查数据集」的解析逻辑，合并为一个 provider。
//
// 位置：与 DatasetTextModel / DatasetTextModelProvider 同目录（editors/，功能内聚，对位 VSCode
// 把 NotebookTextModel 放在 contrib/notebook 下）；workbench/ 只放跨功能装配。
// 命名空间沿用本包 contribution 层口径 contrib::data。

#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/contributions.h"

#include <memory>
#include <vector>

namespace nextpilot::plotscope {
namespace dataengine {
class DatasetTextModelContentProvider;
}
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::contrib::data {

class DatasetTextModelContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                                           public nextpilot::plotscope::base::IDisposable
{
public:
    using ServicesAccessor = nextpilot::plotscope::instantiation::ServicesAccessor;
    explicit DatasetTextModelContribution(const ServicesAccessor &accessor);
    ~DatasetTextModelContribution() override;

    DatasetTextModelContribution(const DatasetTextModelContribution &) = delete;
    DatasetTextModelContribution &operator=(const DatasetTextModelContribution &) = delete;

    void dispose() override;

private:
    std::unique_ptr<nextpilot::plotscope::dataengine::DatasetTextModelContentProvider> m_provider;
    std::vector<std::unique_ptr<nextpilot::plotscope::base::IDisposable>> m_registrations;
    bool m_disposed = false;
};

} // namespace nextpilot::plotscope::contrib::data
