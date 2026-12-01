#pragma once

#include "IDialogService.h"

namespace nextpilot::plotscope::dialogs {

// headless 默认实现：confirm 恒返回安全默认 false，show/info/warn/error 均为 no-op；
// 不发信号、不碰 UI、不记录请求历史。需要真实弹窗时，在组合阶段注册另一个 IDialogService
// 实现替换（官方通过 DI 换实现，而非给默认实现加 handler setter）。
class HeadlessDialogService final : public IDialogService
{
public:
    bool confirm(const QString &message, const QString &title = QString()) override;
    void show(const QString &message, DialogSeverity severity, const QString &title = QString()) override;
};

} // namespace nextpilot::plotscope::dialogs
