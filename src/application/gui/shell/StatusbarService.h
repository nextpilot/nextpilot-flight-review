#pragma once

// 状态栏写入面（VSCode 对位 `IStatusbarService` 壳内实现）：
// 条目真源在 AppContext::status()（libs/context），徽标落 ActivitybarPart。

#include "IStatusbarService.h"

namespace nextpilot::plotscope::context {
class AppContext;
}

namespace nextpilot::plotscope::gui {

class ActivitybarPart;

class StatusbarService final : public nextpilot::plotscope::workbench::IStatusbarService
{
public:
    StatusbarService(nextpilot::plotscope::context::AppContext &appCtx, ActivitybarPart *activitybar);

    void updateEntry(const QString &id, const QString &text) override;
    void flash(const QString &text) override;
    void setActivityBadge(const QString &activityId, int count) override;

private:
    nextpilot::plotscope::context::AppContext &m_appCtx;
    ActivitybarPart *m_activitybar = nullptr; // 借用
};

} // namespace nextpilot::plotscope::gui
