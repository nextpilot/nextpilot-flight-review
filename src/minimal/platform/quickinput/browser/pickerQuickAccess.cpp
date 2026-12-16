#include "platform/quickinput/browser/pickerQuickAccess.h"

#include <algorithm>

namespace nextpilot::plotscope::quickinput {

namespace {

// 对位基准 item.buttons.indexOf(button)：本仓按钮没有对象身份，按图标与提示文案定位（语言差异）。
int buttonIndexOf(const std::vector<IQuickInputButton> &buttons, const IQuickInputButton &button)
{
    for (int index = 0; index < static_cast<int>(buttons.size()); ++index)
    {
        if (buttons[index].iconClass == button.iconClass && buttons[index].tooltip == button.tooltip &&
            buttons[index].label == button.label)
            return index;
    }
    return -1;
}

} // namespace

PickerQuickAccessProvider::PickerQuickAccessProvider(QString prefix, IPickerQuickAccessProviderOptions options)
    : m_prefix(std::move(prefix)), m_options(std::move(options))
{
}

std::unique_ptr<IDisposable> PickerQuickAccessProvider::provide(IQuickPick *picker, const CancellationToken &,
                                                                const IQuickAccessProviderRunOptions &runOptions)
{
    auto store = std::make_unique<base::DisposableStore>();
    if (!picker)
        return store;

    // 对位基准 provide() 开头：透传 canAcceptInBackground，关掉 picker 自带的匹配与排序，
    // 候选与顺序完全由 provider 决定。
    picker->setCanAcceptInBackground(m_options.canAcceptInBackground);
    picker->setMatchOnLabel(false);
    picker->setMatchOnDescription(false);
    picker->setMatchOnDetail(false);
    picker->setSortByLabel(false);
    // 对位基准 picker.filterValue：把本 provider 的前缀从过滤值里去掉。
    const QString prefix = m_prefix;
    picker->setFilterValue(
        [prefix](const QString &value) { return value.startsWith(prefix) ? value.mid(prefix.size()) : value; });

    const auto updatePickerItems = std::make_shared<std::function<void()>>([this, picker, runOptions]() {
        QString filter = picker->value();
        if (filter.startsWith(m_prefix))
            filter = filter.mid(m_prefix.size());
        if (!m_options.shouldSkipTrimPickFilter)
            filter = filter.trimmed();

        Picks provided = getPicks(filter, runOptions);

        std::vector<QuickPickInput> items;
        for (const auto &entry : provided)
        {
            if (std::holds_alternative<IQuickPickSeparator>(entry) && !picker->useSeparators())
                continue;
            items.push_back(entry);
        }

        // 对位基准：有输入（或输入框隐藏）且没结果时给占位项，避免完全空面板。
        if (items.empty() && (filter.length() > 0 || picker->hideInput()))
        {
            if (m_options.noResultsPickFn)
                items.push_back(m_options.noResultsPickFn(filter));
            else if (m_options.noResultsPick)
                items.push_back(*m_options.noResultsPick);
        }

        picker->setItems(items);
    });

    (*updatePickerItems)();
    store->add(picker->onDidChangeValue()([updatePickerItems](const QString &) { (*updatePickerItems)(); }).release());

    store->add(picker
                   ->onDidAccept()([picker, runOptions](const IQuickPickDidAcceptEvent &event) {
                       // 对位基准：接受项取当前活动项（无活动项时退回选中项）。
                       std::vector<IQuickPickItem> accepted = picker->activeItems();
                       if (accepted.empty())
                           accepted = picker->selectedItems();
                       if (accepted.empty())
                           return;
                       const IQuickPickItem item = accepted.front();
                       // 对位基准：本次打开专属的 handleAccept 优先，先 hide() 再交出去。
                       if (runOptions.handleAccept)
                       {
                           picker->hide();
                           runOptions.handleAccept(item, event.inBackground);
                           return;
                       }
                       // 对位基准：accept 先 hide()（inBackground 除外），再执行项自带的 accept。
                       if (!item.accept)
                           return;
                       picker->hide();
                       item.accept();
                   })
                   .release());

    store->add(picker
                   ->onDidTriggerItemButton()([picker, updatePickerItems](const IQuickPickItemButtonEvent &event) {
                       if (!event.item.trigger)
                           return;
                       const int buttonIndex = buttonIndexOf(event.item.buttons, event.button);
                       if (buttonIndex < 0)
                           return;
                       switch (event.item.trigger(buttonIndex))
                       {
                           case TriggerAction::CLOSE_PICKER: picker->hide(); break;
                           case TriggerAction::REFRESH_PICKER: (*updatePickerItems)(); break;
                           case TriggerAction::REMOVE_ITEM: {
                               std::vector<QuickPickInput> items = picker->items();
                               items.erase(std::remove_if(items.begin(), items.end(),
                                                          [&event](const QuickPickInput &entry) {
                                                              const auto *item = std::get_if<IQuickPickItem>(&entry);
                                                              return item != nullptr && item->id == event.item.id;
                                                          }),
                                           items.end());
                               picker->setItems(items);
                               break;
                           }
                           case TriggerAction::NO_ACTION:
                           default: break;
                       }
                   })
                   .release());

    return store;
}

LambdaPickerQuickAccessProvider::LambdaPickerQuickAccessProvider(QString prefix, QString placeholder,
                                                                 PickerPicksFn getPicks)
    : PickerQuickAccessProvider(std::move(prefix)), m_placeholder(std::move(placeholder)),
      m_getPicks(std::move(getPicks))
{
}

Picks LambdaPickerQuickAccessProvider::getPicks(const QString &filter, const IQuickAccessProviderRunOptions &options)
{
    if (m_getPicks)
        return m_getPicks(filter, options);
    return {};
}

} // namespace nextpilot::plotscope::quickinput
