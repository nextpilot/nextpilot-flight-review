#include "ReportModule.h"

#include "IReportExportHost.h"
#include "InstantiationService.h"

namespace nextpilot::plotscope::report {

using nextpilot::plotscope::instantiation::InstantiationService;
using nextpilot::plotscope::workbench::ContributesDoc;
using nextpilot::plotscope::workbench::ExtensionDescription;
using nextpilot::plotscope::workbench::IWorkbenchContribution;
using nextpilot::plotscope::workbench::RibbonGroupDescriptor;
using nextpilot::plotscope::workbench::RibbonPageDescriptor;
using nextpilot::plotscope::workbench::UiAction;

ExtensionDescription ReportModule::description()
{
    ExtensionDescription d;
    d.identifier = QStringLiteral("mod.report");
    d.name = QStringLiteral("报告模块");
    d.version = QStringLiteral("1.0");
    d.isBuiltin = true;
    d.activationEvents = {QStringLiteral("onStartupFinished")};
    // A8b-M2：声明式数据（单一通道）。「报告」页 = "导出"组：一键导出 PDF。
    ContributesDoc c;
    c.ribbonPages.append(RibbonPageDescriptor{QStringLiteral("ribbon.page.report"), QStringLiteral("报告"), 7});
    c.ribbonGroups.append(RibbonGroupDescriptor{QStringLiteral("ribbon.group.report.export"), QStringLiteral("导出"),
                                                QStringLiteral("ribbon.page.report"), 0});
    UiAction a;
    a.id = QStringLiteral("report.workbench.export");
    a.label = QStringLiteral("导出报告");
    a.slotId = QStringLiteral("ribbon.group.report.export");
    a.icon = QStringLiteral("file_save");
    a.large = true;
    a.order = 0;
    c.actions.append(a);
    d.contributes = c;
    d.contributes.owner = d.identifier;
    return d;
}

IWorkbenchContribution *ReportModule::create() { return new ReportModule(); }

void ReportModule::initialize(InstantiationService &services)
{
    // headless 没有实现（导出要 Qt Widgets），取不到就跳过：report.export 不出现。
    m_host = services.accessor().get(kReportExportHostId);
    if (m_host)
        m_host->install();
}

void ReportModule::dispose()
{
    if (m_host)
        m_host->uninstall();
    m_host = nullptr;
}

} // namespace nextpilot::plotscope::report
