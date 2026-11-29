#include "StatusbarService.h"

#include "AppContext.h"
#include "parts/ActivitybarPart.h"

namespace nextpilot::plotscope::gui {

StatusbarService::StatusbarService(nextpilot::plotscope::context::AppContext &appCtx, ActivitybarPart *activitybar)
    : m_appCtx(appCtx), m_activitybar(activitybar)
{
}

void StatusbarService::updateEntry(const QString &id, const QString &text)
{
    // 推模式：未声明 id 由 hub 忽略；不节流，限频是生产方的事。
    m_appCtx.status().updateStatus(id, text);
}

void StatusbarService::flash(const QString &text) { m_appCtx.status().flash(text); }

void StatusbarService::setActivityBadge(const QString &activityId, int count)
{
    if (m_activitybar)
        m_activitybar->setBadge(activityId, count);
}

} // namespace nextpilot::plotscope::gui
