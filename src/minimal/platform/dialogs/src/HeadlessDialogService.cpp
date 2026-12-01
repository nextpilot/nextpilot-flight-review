#include "dialogs/HeadlessDialogService.h"

namespace nextpilot::plotscope::dialogs {

HeadlessDialogService::HeadlessDialogService(int capacity) : m_capacity(capacity > 0 ? capacity : 1) {}

bool HeadlessDialogService::confirm(const QString &message, const QString &title)
{
    bool result = false; // 默认无处理器 → 安全默认 false
    if (m_confirmHandler)
        result = m_confirmHandler(message, title);
    record(message, title, DialogSeverity::Warning, result);
    return result;
}

void HeadlessDialogService::show(const QString &message, DialogSeverity severity, const QString &title)
{
    if (m_showHandler)
        m_showHandler(message, severity, title);
    record(message, title, severity, false);
}

void HeadlessDialogService::record(const QString &message, const QString &title, DialogSeverity severity,
                                   bool confirmed)
{
    DialogRequest req;
    req.message = message;
    req.title = title;
    req.severity = severity;
    req.confirmed = confirmed;
    m_requests.append(req);
    while (m_requests.size() > m_capacity)
        m_requests.removeFirst();
}

} // namespace nextpilot::plotscope::dialogs
