#include "platform/quickinput/browser/quickAccess.h"

using nextpilot::plotscope::foundation::cancellationTokenNone;

namespace nextpilot::plotscope::quickinput {

QuickAccessController::QuickAccessController(IQuickInputService *quickInputService)
    : m_quickInputService(quickInputService)
{
}

QString QuickAccessController::prefixForValue(const QString &value, const IQuickAccessOptions &options) const
{
    // 对位基准 quickAccess.ts:241 getProvider：显式 providerPrefix 优先；否则把**完整 value**
    // 交给 registry，由 getQuickAccessProvider 用 startsWith 匹配最长注册前缀（多字符前缀如
    // "ext install" 必须命中），未命中落 default。不可只取首字符——那样多字符前缀永不命中。
    if (!options.providerPrefix.isEmpty())
        return options.providerPrefix;
    if (value.isEmpty())
        return QString();
    const workbench::IQuickAccessProviderDescriptor *descriptor =
        workbench::QuickAccessRegistry::instance().getQuickAccessProvider(value);
    return descriptor && !descriptor->prefix.isEmpty() ? descriptor->prefix : QString();
}

workbench::IQuickAccessProvider *QuickAccessController::providerForPrefix(const QString &prefix)
{
    // 对位基准 getOrInstantiateProvider：registry 按前缀给出 descriptor（长前缀优先，
    // 空值/未命中落 default），provider 首次命中时经 ctor 建立并缓存复用。
    const workbench::IQuickAccessProviderDescriptor *descriptor =
        workbench::QuickAccessRegistry::instance().getQuickAccessProvider(prefix);
    if (!descriptor || !descriptor->ctor)
        return nullptr;
    for (const auto &entry : m_providers)
        if (entry.first == descriptor->prefix)
            return entry.second.get();
    m_providers.emplace_back(descriptor->prefix, descriptor->ctor());
    return m_providers.back().second.get();
}

void QuickAccessController::provideInto(IQuickPick *picker, workbench::IQuickAccessProvider *provider,
                                        const IQuickAccessProviderRunOptions &runOptions)
{
    if (!picker || !provider)
        return;
    m_providerDisposable.reset();
    m_providedPrefix = provider->prefix();
    m_providerDisposable = provider->provide(picker, cancellationTokenNone(), runOptions);
}

void QuickAccessController::onValueChange(const QString &value)
{
    // 对位基准 onDidChangeValue：前缀切换到别的 provider 时重新 provide，同一 provider
    // 只让 picker 自己按 value 过滤（不重填，避免丢选中项）。
    if (!m_picker)
        return;
    const QString prefix = prefixForValue(value, IQuickAccessOptions{});
    workbench::IQuickAccessProvider *provider = providerForPrefix(prefix);
    if (!provider || provider->prefix() == m_providedPrefix)
        return;
    IQuickAccessProviderRunOptions runOptions;
    runOptions.placeholder = m_picker->placeholder();
    provideInto(m_picker.get(), provider, runOptions);
}

void QuickAccessController::show(const QString &value, const IQuickAccessOptions &options)
{
    if (!m_quickInputService)
        return;

    const QString prefix = prefixForValue(value, options);
    workbench::IQuickAccessProvider *provider = providerForPrefix(prefix);
    if (!provider)
        return;

    // 对位基准 visibleQuickAccess：可见时复用同一 picker，只改 value / placeholder。
    if (!m_picker)
    {
        m_picker = m_quickInputService->createQuickPick(true);
        if (!m_picker)
            return;
        m_picker->onDidChangeValue()([this](const QString &changed) { onValueChange(changed); });
    }
    IQuickPick *picker = m_picker.get();

    picker->setPlaceholder(options.placeholder.isEmpty() ? provider->placeholder() : options.placeholder);

    IQuickAccessProviderRunOptions runOptions = options.providerOptions;
    if (runOptions.placeholder.isEmpty())
        runOptions.placeholder = picker->placeholder();
    if (provider->prefix() != m_providedPrefix)
        provideInto(picker, provider, runOptions);

    if (!options.preserveValue)
        picker->setValue(value);
    picker->show();
}

std::vector<IQuickPickItem> QuickAccessController::pick(const QString &value, const IQuickAccessOptions &options)
{
    std::vector<IQuickPickItem> result;
    if (!m_quickInputService)
        return result;

    const QString prefix = prefixForValue(value, options);
    workbench::IQuickAccessProvider *provider = providerForPrefix(prefix);
    if (!provider)
        return result;

    // 对位基准 pick = show + handleAccept 的 Promise 化：C++ 无 Promise，按 controller 的
    // 同步结算回路取当前活动项（与 QuickInputController::pick 同款时序）。
    std::unique_ptr<IQuickPick> picker = m_quickInputService->createQuickPick(true);
    if (!picker)
        return result;
    picker->setPlaceholder(options.placeholder.isEmpty() ? provider->placeholder() : options.placeholder);
    (void)provider->provide(picker.get(), cancellationTokenNone(), options.providerOptions);
    picker->show();
    result = picker->activeItems();
    picker->hide();
    return result;
}

} // namespace nextpilot::plotscope::quickinput
