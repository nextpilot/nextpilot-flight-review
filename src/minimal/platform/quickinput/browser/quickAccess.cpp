#include "platform/quickinput/browser/quickAccess.h"

namespace nextpilot::plotscope::quickinput {

QuickAccessController::QuickAccessController(IQuickInputService *quickInputService)
    : m_quickInputService(quickInputService)
{
}

workbench::IQuickAccessProvider *QuickAccessController::providerFor(const QString &value)
{
    // 对位基准 quickAccess.ts:300 getOrInstantiateProvider：registry 按前缀给出 descriptor
    // （长前缀优先，空值/未命中落 default），provider 首次命中时经 ctor 建立并缓存复用。
    const workbench::IQuickAccessProviderDescriptor *descriptor =
        workbench::QuickAccessRegistry::instance().getQuickAccessProvider(value);
    if (!descriptor || !descriptor->ctor)
        return nullptr;
    for (const auto &entry : m_providers)
        if (entry.first == descriptor->prefix)
            return entry.second.get();
    m_providers.emplace_back(descriptor->prefix, descriptor->ctor());
    return m_providers.back().second.get();
}

void QuickAccessController::show(const QString &value, const IQuickAccessOptions &options)
{
    if (!m_quickInputService)
        return;
    workbench::IQuickAccessProvider *provider = providerFor(value);
    if (!provider)
        return;

    // 对位基准 visibleQuickAccess 复用分支：同前缀已可见时只改 value，不重建 picker。
    if (m_picker && m_picker->isVisible())
        m_picker->setValue(value);
    else
        m_picker = m_quickInputService->createQuickPick(true);
    IQuickPick *picker = m_picker.get();
    if (!picker)
        return;

    picker->setValue(value);
    picker->setPlaceholder(options.placeholder.isEmpty() ? provider->placeholder() : options.placeholder);

    // provider 填候选：基准 provider.provide(picker, token, options)，本仓 provide(query) 同步返回。
    const auto fill = [this, picker, provider](const QString &query) {
        m_items = provider->provide(query);
        std::vector<QuickPickInput> picks;
        picks.reserve(static_cast<size_t>(m_items.size()));
        for (int i = 0; i < m_items.size(); ++i)
        {
            IQuickPickItem item;
            item.id = QString::number(i);
            item.label = m_items[i].title;
            item.description = m_items[i].category;
            item.detail = m_items[i].keywords;
            item.pickable = m_items[i].reason.isEmpty();
            picks.push_back(item);
        }
        picker->setItems(picks);
    };
    fill(options.preserveValue ? QString() : value);

    // 事件回路：值变化重填（基准 registerPickerListeners），accept 执行候选动作，hide 释放候选。
    picker->onDidChangeValue()([fill](const QString &query) { fill(query); });
    picker->onDidAccept()([this](const IQuickPickItem &accepted) {
        bool ok = false;
        const int index = accepted.id.toInt(&ok);
        if (!ok || index < 0 || index >= m_items.size())
            return;
        if (m_items[index].action)
            m_items[index].action();
    });
    picker->onDidHide()([this]() { m_items.clear(); });

    picker->show();
}

std::vector<IQuickPickItem> QuickAccessController::pick(const QString &value, const IQuickAccessOptions &options)
{
    std::vector<IQuickPickItem> result;
    if (!m_quickInputService)
        return result;
    workbench::IQuickAccessProvider *provider = providerFor(value);
    if (!provider)
        return result;

    const QList<workbench::CommandPalette::Item> items = provider->provide(value);
    std::vector<QuickPickInput> picks;
    picks.reserve(static_cast<size_t>(items.size()));
    for (int i = 0; i < items.size(); ++i)
    {
        IQuickPickItem item;
        item.id = QString::number(i);
        item.label = items[i].title;
        item.description = items[i].category;
        picks.push_back(item);
    }

    IQuickInputService::PickOptions pickOptions;
    pickOptions.placeHolder = options.placeholder.isEmpty() ? provider->placeholder() : options.placeholder;
    const std::vector<IQuickPickItem> chosen = m_quickInputService->pick(picks, pickOptions);
    for (const IQuickPickItem &item : chosen)
    {
        bool ok = false;
        const int index = item.id.toInt(&ok);
        if (ok && index >= 0 && index < items.size())
            result.push_back(item);
    }
    return result;
}

} // namespace nextpilot::plotscope::quickinput
