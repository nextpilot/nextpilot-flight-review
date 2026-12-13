#pragma once

// 对位 VSCode src/vs/platform/clipboard/common/clipboardService.ts 的 IClipboardService。
// C++ 承载：基准全为 `Promise<T>`（剪贴板可能异步、web 端需用户手势）；Qt 剪贴板
// （QClipboard）同步读写，故返回类型落同步值，属语言/承载差异。方法名逐字对齐。
//
// 本仓只落编辑器命令路径消费的两条：
//   IClipboardService.readText(type?)  → readText()（clipboardService.ts:29）
//   IClipboardService.writeText(text)  → writeText()（clipboardService.ts:24）
// 其余（triggerPaste / readFindText / writeFindText / writeResources / readResources /
// hasResources / readImage / writeImage）无消费者，按需裁剪，不注册空实现。

#include "platform/instantiation/common/instantiation.h"

#include <QString>

namespace nextpilot::plotscope::clipboard {

// 对位 IClipboardService：系统剪贴板契约。
class IClipboardService
{
public:
    virtual ~IClipboardService() = default;

    // 对位 readText(type?): Promise<string>：读纯文本剪贴板内容，空则返回空串。
    virtual QString readText(const QString &type = QString()) = 0;
    // 对位 writeText(text, type?): Promise<void>：把纯文本写进系统剪贴板。
    virtual void writeText(const QString &text, const QString &type = QString()) = 0;
};

} // namespace nextpilot::plotscope::clipboard

namespace nextpilot::plotscope::clipboard::Extensions {
// 对位 createDecorator<IClipboardService>('clipboardService')（clipboardService.ts:12）。
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::clipboard::IClipboardService>
    ClipboardService{"clipboardService"};
} // namespace nextpilot::plotscope::clipboard::Extensions
