#include "platform/quickinput/browser/helpQuickAccess.h"

#include <utility>
#include <vector>

#include "platform/quickinput/common/quickAccess.h"

namespace nextpilot::plotscope::workbench {

using base::DisposableStore;
using base::IDisposable;
using base::toDisposable;
using quickinput::IQuickAccessProviderRunOptions;
using quickinput::IQuickPick;
using quickinput::IQuickPickDidAcceptEvent;
using quickinput::IQuickPickItem;
using quickinput::QuickPickInput;

QString HelpQuickAccessProvider::placeholder() const
{
    return QStringLiteral("Type '?' and a prefix to see the available quick access commands.");
}

std::unique_ptr<IDisposable> HelpQuickAccessProvider::provide(IQuickPick *picker, const foundation::CancellationToken &,
                                                              const IQuickAccessProviderRunOptions &)
{
    auto *disposables = new DisposableStore();

    picker->setAriaLabel(placeholder());

    // 对位基准 helpQuickAccess：帮助条目来自 QuickAccessRegistry 的 helpEntries，
    // 每项 labels = 前缀 + 说明。
    std::vector<QuickPickInput> picks;
    const QList<IQuickAccessProviderDescriptor> providers = QuickAccessRegistry::instance().getQuickAccessProviders();
    for (const IQuickAccessProviderDescriptor &provider : providers)
    {
        if (provider.prefix.isEmpty())
            continue;
        IQuickPickItem item;
        item.id = provider.prefix;
        item.label = provider.prefix;
        item.description = provider.helpEntries.isEmpty() ? provider.placeholder : provider.helpEntries.first();
        picks.emplace_back(std::move(item));
    }
    picker->setItems(picks);

    // 选中即把该前缀写回输入框（基准：picker.value = prefix），面板不关。
    disposables->add(picker
                         ->onDidAccept()([picker](const IQuickPickDidAcceptEvent &event) {
                             auto items = picker->activeItems();
                             if (items.empty())
                                 items = picker->selectedItems();
                             if (items.empty())
                                 return;
                             const QString prefix = items.front().id;
                             if (!prefix.isEmpty())
                                 picker->setValue(prefix);
                             if (!event.inBackground && prefix.isEmpty())
                                 picker->hide();
                         })
                         .release());

    return std::unique_ptr<IDisposable>(disposables);
}

} // namespace nextpilot::plotscope::workbench
