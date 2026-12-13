#pragma once

// 对位 VSCode src/vs/platform/clipboard/electron-browser/clipboardService.ts 的
// ClipboardService：platform 服务的本仓实现（Qt 承载）。
// 承载差异：基准经 Electron clipboard / 浏览器 navigator.clipboard，本仓走 QClipboard；
// 同步读写（无 Promise），triggerPaste（原生粘贴事件桥）无 Qt 对位物，按需裁剪。

#include "platform/clipboard/common/clipboardService.h"

namespace nextpilot::plotscope::clipboard {

// 对位 ClipboardService（platform 层实现，非接口）。
class ClipboardService final : public IClipboardService
{
public:
    ClipboardService() = default;

    QString readText(const QString &type = QString()) override;
    void writeText(const QString &text, const QString &type = QString()) override;
};

} // namespace nextpilot::plotscope::clipboard
