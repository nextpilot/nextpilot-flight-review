#include "ReportModule.h"

#include "IReportExportHost.h"
#include "platform/actions/common/actions.h"
#include "platform/instantiation/common/instantiationService.h"

namespace nextpilot::plotscope::report {

using nextpilot::plotscope::instantiation::InstantiationService;
using nextpilot::plotscope::workbench::ICommand;
using nextpilot::plotscope::workbench::IExtensionContributions;
using nextpilot::plotscope::workbench::IExtensionDescription;
using nextpilot::plotscope::workbench::IWorkbenchContribution;

namespace {
const QString kReportCommandId = QStringLiteral("report.workbench.export");
const QString kReportPageId = QStringLiteral("ribbon.page.report");
const QString kReportGroupId = QStringLiteral("ribbon.group.report.export");
const QString kReportOwner = QStringLiteral("mod.report");
} // namespace

IExtensionDescription ReportModule::description()
{
    IExtensionDescription d;
    d.identifier = QStringLiteral("mod.report");
    d.name = QStringLiteral("报告模块");
    d.version = QStringLiteral("1.0");
    d.isBuiltin = true;
    d.activationEvents = {QStringLiteral("onStartupFinished")};
    // 声明面只放基准键：命令元数据（contributes.commands）。页/组/菜单项属 MenuRegistry
    // 运行时登记（VSCode 的 MenuId 与 IMenuGroup），在构造里挂，见下。
    IExtensionContributions c;
    ICommand cmd;
    cmd.command = kReportCommandId;
    cmd.title = QStringLiteral("导出报告");
    cmd.category = QStringLiteral("报告");
    cmd.icon = QStringLiteral("file_save");
    c.commands.append(cmd);
    d.contributes = c;
    d.contributes.owner = d.identifier;
    return d;
}

IWorkbenchContribution *ReportModule::create(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    return new ReportModule(accessor);
}

ReportModule::ReportModule(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    // 「报告」页与「导出」组按 VSCode 口径登记到 MenuRegistry：MenuId 是页、IMenuGroup 是组，
    // 按钮是同一张表里的菜单项（large = SARibbon 大按钮，基准无此概念，承载差异）。
    auto &menus = nextpilot::plotscope::workbench::menuRegistry();
    menus.registerMenu(kReportPageId, QStringLiteral("报告"), 7, kReportOwner);
    menus.registerMenuGroup(kReportPageId, kReportGroupId, QStringLiteral("导出"), 0, kReportOwner);
    (void)menus.appendMenuItem(
        nextpilot::plotscope::workbench::MenuId::menubar(kReportPageId),
        nextpilot::plotscope::workbench::RibbonMenuItem(kReportCommandId, kReportGroupId, QString(), QVariant(), 0,
                                                        kReportOwner, QStringLiteral("导出报告"),
                                                        QStringLiteral("file_save"), kReportCommandId, false, true));
    // 原 initialize 逻辑并入构造：headless 没有实现（导出要 Qt Widgets），取不到就跳过：
    // report.export 不出现。
    m_host = accessor.get(kReportExportHostId);
    if (m_host)
        m_host->install();
}

void ReportModule::dispose()
{
    if (m_host)
        m_host->uninstall();
    m_host = nullptr;
    // 菜单面按 owner 整批撤（页/组/菜单项同一 owner）。
    auto &menus = nextpilot::plotscope::workbench::menuRegistry();
    (void)menus.removeMenuItemsByOwner(kReportOwner);
    (void)menus.removeMenuMetadata(kReportOwner);
}

} // namespace nextpilot::plotscope::report
