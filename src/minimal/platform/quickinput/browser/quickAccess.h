#pragma once

// quickAccess.h —— 对位 VSCode src/vs/platform/quickinput/browser/quickAccess.ts 的
// QuickAccessController：按 value 命中的前缀从 QuickAccessRegistry 取 provider，用 QuickPick
// 呈现候选，accept 后执行候选项动作，hide 后释放 picker。调用方只认 IQuickAccessController 面
// （基准 breadcrumbsControl.ts 的 quickInputService.quickAccess.show(prefix)）。
// C++ 承载：基准 Promise 落成同步 pick()，provider 的 provide(query) 沿用本仓契约。

#include "platform/quickinput/browser/commandsQuickAccess.h"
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
    // 基准 getOrInstantiateProvider：按前缀命中 descriptor，provider 首次命中时建立并缓存。
    workbench::IQuickAccessProvider *providerFor(const QString &value);

    IQuickInputService *m_quickInputService;
    // prefix → provider（基准 mapProviderToDescriptor）：provider 由 descriptor.ctor 建立，控制器持有。
    std::vector<std::pair<QString, std::unique_ptr<workbench::IQuickAccessProvider>>> m_providers;
    std::unique_ptr<IQuickPick> m_picker;           // 当前可见 picker（hide 后下次 show 重建）
    QList<workbench::CommandPalette::Item> m_items; // 当前 picker 的候选，accept 按 id 索引取动作
};

} // namespace nextpilot::plotscope::quickinput
