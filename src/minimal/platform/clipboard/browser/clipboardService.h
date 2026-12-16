#pragma once

// 对位 VSCode src/vs/platform/clipboard/browser/clipboardService.ts 的
// BrowserClipboardService（1.148.0 基准只有 browser 侧实现，无 electron-browser 变体）：
// platform 服务的本仓实现（Qt 承载）。
// 承载差异：基准经浏览器 navigator.clipboard / Electron clipboard，本仓走 QClipboard；
// 同步读写（无 Promise），triggerPaste（原生粘贴事件桥）无 Qt 对位物，按需裁剪。

#include "platform/clipboard/common/clipboardService.h"

namespace nextpilot::plotscope::clipboard {

// 对位 BrowserClipboardService（clipboardService.ts:25，platform 层实现，非接口）。
class BrowserClipboardService final : public IClipboardService
{
public:
    BrowserClipboardService() = default;

    QString readText(const QString &type = QString()) override;
    void writeText(const QString &text, const QString &type = QString()) override;
};

} // namespace nextpilot::plotscope::clipboard
