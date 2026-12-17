#pragma once

// 数据载入贡献：data.load 命令 + 来源画廊 + 加载进度状态栏。
// 对位 VSCode：命令走 CommandsRegistry，菜单/画廊走 MenuRegistry contribution，
// 状态栏走 IStatusbarService，全部 IDisposable 精确撤销。
// 摄取编排复用 ps_context 的 IngestOrchestrator（读字节→扇出解析器→落库），
// 不复活老 host/DataLoadHandler 的 Intent/AppContext 通路。

#include "base/common/lifecycle.h"
#include "platform/progress/common/progress.h"
#include "workbench/common/contributions.h"

#include <QVector>
#include <memory>

namespace nextpilot::plotscope {
namespace commands {
class ICommandService;
}
namespace workbench {
class IEditorService;
class IStatusbarService;
class IStatusbarEntryAccessor;
} // namespace workbench
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::contrib::data {

class DataImportContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                                     public nextpilot::plotscope::base::IDisposable
{
public:
    using ServicesAccessor = nextpilot::plotscope::instantiation::ServicesAccessor;
    explicit DataImportContribution(const ServicesAccessor &accessor);
    ~DataImportContribution() override;

    DataImportContribution(const DataImportContribution &) = delete;
    DataImportContribution &operator=(const DataImportContribution &) = delete;

    void dispose() override;

private:
    void registerCommands();
    void registerSourceGallery();
    void registerProgressStatusbar();
    void unregister();

    ServicesAccessor m_accessor;
    nextpilot::plotscope::commands::ICommandService *m_commands = nullptr;
    nextpilot::plotscope::workbench::IEditorService *m_editors = nullptr;
    nextpilot::plotscope::workbench::IStatusbarService *m_statusbar = nullptr;
    nextpilot::plotscope::workbench::IStatusbarEntryAccessor *m_progressEntry = nullptr;
    // 对位基准 data.load 用 @IProgressService.withProgress 承载长任务进度；
    // 1:1：经服务定位器 accessor.get(kProgressService) 注入，不再自持值成员。
    nextpilot::plotscope::progress::IProgressService *m_progress = nullptr;
    QVector<std::shared_ptr<nextpilot::plotscope::base::IDisposable>> m_disposables;
    bool m_registered = false;
};

} // namespace nextpilot::plotscope::contrib::data
