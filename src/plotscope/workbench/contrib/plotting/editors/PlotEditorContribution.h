#pragma once

#include "base/common/lifecycle.h"
#include "workbench/common/contributions.h"
#include "platform/instantiation/common/instantiation.h"

#include <memory>
#include <vector>

namespace nextpilot::plotscope::workbench {
class EditorResolverService;
class IStatusbarService;
class IStatusbarEntryAccessor;
}
namespace nextpilot::plotscope::plot {
class PlotEditorProvider;
}

namespace nextpilot::plotscope::plot {

// 绘图页作为普通 Workbench Contribution 接入：声明 customEditor 并注册 provider，
// 外加本编辑器的语义色与游标状态栏。Ribbon 页/组与绘图命令的注册收敛在
// commands/PlotCommands.cpp（命令层单一入口），本贡献只持有其撤销 token。
// owner 与 contribution id 一致，重复 id 由注册表拒绝。
class PlotEditorContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                                     public nextpilot::plotscope::base::IDisposable
{
public:
    explicit PlotEditorContribution(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    ~PlotEditorContribution() override = default;

    void dispose() override;

private:
    // 绘图语义色：对位 VSCode 内置 contrib（debug/testing/chat）直接调 registerColor
    // 注册自己的 token，dispose 时 deregisterColor 精确撤销。名字用 charts.* 前缀，
    // 对齐官方色卡命名空间；具体 id（cursor/abMeasure）官方色卡没有，是本贡献补的；
    // 网格线走官方 charts.lines，不注册新 token。
    void registerColors();
    void unregisterColors();
    void registerStatusbar();

    nextpilot::plotscope::workbench::EditorResolverService *m_registry = nullptr;
    nextpilot::plotscope::workbench::IStatusbarService *m_statusbar = nullptr;
    nextpilot::plotscope::workbench::IStatusbarEntryAccessor *m_cursorStatus = nullptr;
    std::unique_ptr<PlotEditorProvider> m_provider;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_registration;
    // Ribbon 命令/菜单项注册句柄：按 token 精确撤销（VSCode IDisposable 语义）。
    std::vector<std::unique_ptr<nextpilot::plotscope::base::IDisposable>> m_ribbonDisposables;
    bool m_ribbonRegistered = false;
};

} // namespace nextpilot::plotscope::plot
