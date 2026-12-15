#pragma once

// markers.contribution.h —— 对位 VSCode `workbench/contrib/markers/browser/markers.contribution.ts`。
// 基准在该文件里注册 problems 配置、视图动作，并在同一文件末尾实现
// `MarkersStatusBarContributions`（markers.contribution.ts:572）：随 marker 统计变化，
// 往状态栏左侧登记常驻 `status.problems` 项（错误/警告/信息计数）。
// 本仓原先落在独立文件 markersStatus.{h,cpp}（基准无此文件），已并回本文件。
//
// 基准以 IMarkerService.getStatistics() 取数、onMarkerChanged 监听刷新，
// 点击走 `workbench.actions.view.toggleProblems` 打开 Problems 视图。
// 本仓对应设施：platform/markers 的 MarkerService（单例，getStatistics + markerChanged 信号），
// 状态栏走 StatusbarService.addEntry（accessor 注入）。条目 id/text/tooltip/command/
// alignment/priority 逐字照基准 1.148.0；priority 50 为基准 Medium Priority 原值。
//
// 基准另有 `status.problemsVisibility`（problems.visibility=false 时的 whole-word 提示项）：
// 本仓设置页未登记 problems.visibility 开关（属"基准有本仓无"的配置裁剪），
// 故不伪造该可见性项，仅登记常驻计数项——能力缺失如实标注，不造假 UI。

#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/contributions.h"

#include <QString>

namespace nextpilot::plotscope::statusbar {
class StatusBarItem;
class StatusbarService;
} // namespace nextpilot::plotscope::statusbar

namespace nextpilot::plotscope::workbench {

// 对位基准 markers.contribution.ts:572 `MarkersStatusBarContributions`。
class MarkersStatusBarContributions final : public IWorkbenchContribution, public base::IDisposable
{
public:
    static constexpr const char *ID = "workbench.contrib.markersStatus";

    explicit MarkersStatusBarContributions(const instantiation::ServicesAccessor &accessor);
    ~MarkersStatusBarContributions() override;

    void dispose() override;

private:
    void refresh();
    QString text() const;
    QString tooltip() const;

    ::nextpilot::plotscope::statusbar::StatusbarService *m_statusbar = nullptr;
    ::nextpilot::plotscope::statusbar::StatusBarItem *m_problems = nullptr;
    QMetaObject::Connection m_markerConnection;
};

} // namespace nextpilot::plotscope::workbench
