#pragma once

// 报告模块：只声明 Ribbon「报告」页入口（命令声明 + MenuRegistry 菜单项），导出管线在
// 导出实现在产品侧注册的 IReportExportHost。report.export 的 install/uninstall 经该接口：
// 产品入口注册实现，本模块在 initialize 安装、dispose 卸载。
//
// VSCode 扩展模型：description() 是静态 manifest（contributes），
// initialize 只注册运行期行为，不覆写 description/contributes。

#include "workbench/common/contributions.h"
#include "workbench/services/extensions/common/extensionDescriptionRegistry.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

namespace nextpilot::plotscope::report {
class IReportExportHost;

// 对位 HelloExtension 的改造后形态：IWorkbenchContribution 已是 marker interface（无
// initialize/dispose），依赖改为构造期经 ServicesAccessor 注入；清理走 IDisposable::dispose。
class ReportModule final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                           public nextpilot::plotscope::base::IDisposable
{
public:
    static nextpilot::plotscope::workbench::IExtensionDescription description();
    static nextpilot::plotscope::workbench::IWorkbenchContribution *
    create(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);

    explicit ReportModule(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    void dispose() override;

private:
    IReportExportHost *m_host = nullptr;
};

} // namespace nextpilot::plotscope::report
