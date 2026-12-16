#pragma once

// 对位 VSCode src/vs/platform/quickinput/browser/helpQuickAccess.ts（1.148.0）
// 的 HelpQuickAccessProvider：'?' 前缀，列出已注册快速访问 provider 的帮助条目；
// 选中某项即把该前缀写进输入框，接着用同一面板继续输入。

#include <QString>

#include "base/common/cancellation.h"
#include "base/common/lifecycle.h"
#include "platform/quickinput/common/quickAccess.h"
#include "platform/quickinput/common/quickInput.h"

namespace nextpilot::plotscope::workbench {

// 对位基准 helpQuickAccess.ts:14 IHelpQuickAccessPickItem extends IQuickPickItem。
struct IHelpQuickAccessPickItem : quickinput::IQuickPickItem
{
    QString prefix;
};

class HelpQuickAccessProvider final : public IQuickAccessProvider
{
public:
    QString prefix() const override { return QStringLiteral("?"); } // 对位 HelpQuickAccessProvider.PREFIX
    QString placeholder() const override;

    std::unique_ptr<base::IDisposable> provide(quickinput::IQuickPick *picker,
                                               const foundation::CancellationToken &token,
                                               const quickinput::IQuickAccessProviderRunOptions &options) override;
};

} // namespace nextpilot::plotscope::workbench
