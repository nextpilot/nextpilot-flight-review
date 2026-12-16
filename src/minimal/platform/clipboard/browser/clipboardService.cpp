// clipboardService.cpp —— 对位 VSCode src/vs/platform/clipboard/electron-browser/clipboardService.ts。
// Qt 承载：QClipboard 的文本通道（clipboard/text selection 两类）。基准的 find pasteboard
// （macOS 特有）与资源/图片通道本仓无消费者，不实现。

#include "platform/clipboard/browser/clipboardService.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QString>

namespace nextpilot::plotscope::clipboard {

namespace {

// 对位基准 type 参数语义：undefined 走普通剪贴板；'selection' 走 Linux 的 primary selection。
QClipboard::Mode modeFor(const QString &type)
{
    return type == QLatin1String("selection") ? QClipboard::Selection : QClipboard::Clipboard;
}

} // namespace

QString BrowserClipboardService::readText(const QString &type)
{
    QClipboard *clipboard = QGuiApplication::clipboard();
    if (clipboard == nullptr)
        return QString();
    return clipboard->text(modeFor(type));
}

void BrowserClipboardService::writeText(const QString &text, const QString &type)
{
    QClipboard *clipboard = QGuiApplication::clipboard();
    if (clipboard == nullptr)
        return;
    clipboard->setText(text, modeFor(type));
}

} // namespace nextpilot::plotscope::clipboard
