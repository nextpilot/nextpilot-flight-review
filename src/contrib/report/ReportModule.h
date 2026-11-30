#pragma once

// 报告模块：只声明 Ribbon「报告」页入口（纯数据 UiAction），导出管线在
// gui/ReportExporter。report.export 的 install/uninstall 经 IReportExportHost：
// 产品入口注册实现，本模块在 initialize 安装、dispose 卸载。
//
// VSCode 扩展模型：description() 是静态 manifest（contributes），
// initialize 只注册运行期行为，不覆写 description/contributes。

#include "workbench/common/contributions/IWorkbenchContribution.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"

namespace nextpilot::plotscope::report {
class IReportExportHost;

class ReportModule final : public nextpilot::plotscope::workbench::IWorkbenchContribution
{
public:
    static nextpilot::plotscope::workbench::ExtensionDescription description();
    static nextpilot::plotscope::workbench::IWorkbenchContribution *create();

    void initialize(nextpilot::plotscope::instantiation::InstantiationService &services) override;
    void dispose() override;

private:
    IReportExportHost *m_host = nullptr;
};

} // namespace nextpilot::plotscope::report
