#pragma once

// quickAccess.h —— 对位 VSCode src/vs/platform/quickinput/browser/quickAccess.ts 的
// QuickAccessController：按输入值命中的前缀从 QuickAccessRegistry 取 provider，用
// quickInputService.createQuickPick() 建 picker 交给 provider 填候选，accept 由 provider
// 自己注册的派发完成。调用方只认 IQuickAccessController 面（基准 breadcrumbsControl.ts
// 的 quickInputService.quickAccess.show(prefix)）。

#include "base/common/cancellation.h"
#include "base/common/lifecycle.h"
#include "platform/quickinput/common/quickAccess.h"
#include "platform/quickinput/common/quickInput.h"

#include <QString>
#include <memory>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::quickinput {

// 对位基准 quickAccess.ts:130 QuickAccessController。
class QuickAccessController final : public IQuickAccessController
{
public:
    explicit QuickAccessController(IQuickInputService *quickInputService);

    void show(const QString &value = QString(), const IQuickAccessOptions &options = IQuickAccessOptions{}) override;
    std::vector<IQuickPickItem> pick(const QString &value = QString(),
                                     const IQuickAccessOptions &options = IQuickAccessOptions{}) override;

private:
    // 对位基准 getProvider：输入值命中的前缀（空值/未命中落 default）。
    QString prefixForValue(const QString &value, const IQuickAccessOptions &options) const;
    // 对位基准 getOrInstantiateProvider：descriptor.ctor 建实例并缓存。
    workbench::IQuickAccessProvider *providerForPrefix(const QString &prefix);
    // 对位基准 updatePickerItems：provider 换人时重新 provide（同 provider 不重填）。
    void provideInto(IQuickPick *picker, workbench::IQuickAccessProvider *provider,
                     const IQuickAccessProviderRunOptions &runOptions);
    void onValueChange(const QString &value);

    IQuickInputService *m_quickInputService;
    // prefix → provider（基准 mapProviderToDescriptor）：provider 由 descriptor.ctor 建立，控制器持有。
    std::vector<std::pair<QString, std::unique_ptr<workbench::IQuickAccessProvider>>> m_providers;
    std::unique_ptr<IQuickPick> m_picker;                    // 当前 picker（hide 后可复用）
    std::unique_ptr<base::IDisposable> m_providerDisposable; // provider 的 provide 句柄
    QString m_providedPrefix;                                // 已 provide 进当前 picker 的 provider 前缀
};

} // namespace nextpilot::plotscope::quickinput
