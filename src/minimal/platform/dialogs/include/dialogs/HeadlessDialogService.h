#pragma once

#include "IDialogService.h"

#include <QList>
#include <QString>

#include <functional>

namespace nextpilot::plotscope::dialogs {

struct DialogRequest
{
    QString message;
    QString title;
    DialogSeverity severity = DialogSeverity::Info;
    bool confirmed = false; // 该次 confirm 的返回值（便于测试断言）
};

// headless 默认实现：confirm 恒 false、show 只记入有界请求表；不发信号、不碰 UI。
// UI 层可通过 setConfirmHandler / setShowHandler 注入真实呈现逻辑——注入点在组合
// 阶段完成，platform 服务本身不认识 QWidget。
class HeadlessDialogService final : public IDialogService
{
public:
    using ConfirmHandler = std::function<bool(const QString &message, const QString &title)>;
    using ShowHandler = std::function<void(const QString &message, DialogSeverity severity, const QString &title)>;

    explicit HeadlessDialogService(int capacity = 100);

    bool confirm(const QString &message, const QString &title = QString()) override;
    void show(const QString &message, DialogSeverity severity, const QString &title = QString()) override;

    void setConfirmHandler(ConfirmHandler handler) { m_confirmHandler = std::move(handler); }
    void setShowHandler(ShowHandler handler) { m_showHandler = std::move(handler); }

    QList<DialogRequest> requests() const { return m_requests; }
    void clearRequests() { m_requests.clear(); }
    int capacity() const { return m_capacity; }

private:
    void record(const QString &message, const QString &title, DialogSeverity severity, bool confirmed);

    int m_capacity;
    QList<DialogRequest> m_requests;
    ConfirmHandler m_confirmHandler;
    ShowHandler m_showHandler;
};

} // namespace nextpilot::plotscope::dialogs
