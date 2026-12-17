#pragma once

// 对位 VSCode platform/quickinput/common/quickAccess.ts：
// IQuickAccessProviderRunOptions / IQuickAccessOptions / IQuickAccessController /
// IQuickAccessProvider / IQuickAccessProviderDescriptor / IQuickAccessRegistry /
// QuickAccessRegistry / Extensions / DefaultQuickAccessFilterValue 集中于此。
// C++ 承载：TS 的 provider ctor 工厂用 LambdaQuickAccessProvider（闭包）适配，
// 属语言差异，不改契约名与机制语义。

#include "base/common/cancellation.h"
#include "base/common/lifecycle.h"
#include "platform/quickinput/common/quickInput.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::quickinput {

// 对位基准 quickAccess.ts:23 IQuickAccessProviderRunOptions：本次打开专属的配置。
struct IQuickAccessProviderRunOptions
{
    QString from;
    QString placeholder;
    // 对位基准 handleAccept(item, isBackgroundAccept)：本次打开接受的项回调。
    std::function<void(const IQuickPickItem &item, bool isBackgroundAccept)> handleAccept;
};

// 对位基准 quickAccess.ts:31 AnythingQuickAccessProviderRunOptions extends IQuickAccessProviderRunOptions。
struct AnythingQuickAccessProviderRunOptions : IQuickAccessProviderRunOptions
{
    std::optional<bool> includeHelp;
    std::function<bool(const QVariant &)> filter; // (IQuickPickItem | IQuickPickSeparator) => boolean
    QVariant additionPicks;                       // QuickPickItem[]
};

// 对位基准 quickAccess.ts:150 IQuickAccessProviderHelp。
struct IQuickAccessProviderHelp
{
    std::optional<QString> prefix;
    QString description;
    std::optional<QString> commandId;
    std::optional<int> commandCenterOrder;
    std::optional<QString> commandCenterLabel;
};

// 对位基准 quickAccess.ts:59 IQuickAccessOptions 的本仓最小面：留空的字段退回 provider 自带文案。
struct IQuickAccessOptions
{
    // 对位基准 providerPrefix：无视输入值强制指定 provider 前缀。
    QString providerPrefix;
    bool preserveValue = false;
    QString placeholder;
    IQuickAccessProviderRunOptions providerOptions;
};

// 对位基准 quickAccess.ts:96 IQuickAccessController：快速访问调度面。
// show 打开面板（基准 breadcrumbsControl.ts 的 useQuickPick 分支走这里）；pick 返回选中项，取消返回空。
class IQuickAccessController
{
public:
    virtual ~IQuickAccessController() = default;

    virtual void show(const QString &value = QString(), const IQuickAccessOptions &options = IQuickAccessOptions{}) = 0;
    virtual std::vector<IQuickPickItem> pick(const QString &value = QString(),
                                             const IQuickAccessOptions &options = IQuickAccessOptions{}) = 0;
};

} // namespace nextpilot::plotscope::quickinput

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::base::IDisposable;
using nextpilot::plotscope::foundation::CancellationToken;
using nextpilot::plotscope::quickinput::IQuickAccessProviderRunOptions;
using nextpilot::plotscope::quickinput::IQuickPick;
using nextpilot::plotscope::quickinput::IQuickPickItem;

// 对位基准 quickAccess.ts:107 DefaultQuickAccessFilterValue。
enum class DefaultQuickAccessFilterValue
{
    PRESERVE = 0,
    LAST = 1
};

// 快速访问 provider（基准 quickAccess.ts:120 IQuickAccessProvider）。
// 同一 picker 按输入前缀分派数据源：provider 自行把候选填进 picker，并在 picker 上注册
// accept 派发（基准 provide(picker, token, options)），返回值在 picker 关闭/替换时释放。
class IQuickAccessProvider
{
public:
    virtual ~IQuickAccessProvider() = default;

    virtual QString prefix() const = 0;
    virtual QString placeholder() const = 0;
    virtual std::unique_ptr<IDisposable> provide(IQuickPick *picker, const CancellationToken &token,
                                                 const IQuickAccessProviderRunOptions &options) = 0;
};

// lambda 适配器（语言差异：基准 quickAccess.ts:188 的 `IQuickAccessProviderDescriptor.ctor` 直接收
// 类构造器，全树没有闭包适配器这一具名结构，故此处无基准名可对位），
// 让工作台以闭包注册各前缀 provider，不必各造一个子类。
// 闭包返回的 IDisposable 就是基准 provide 的返回值：picker 关闭/换 provider 时释放，
// provider 在 picker 上挂的监听（onDidChangeValue / onDidAccept）随它一起收。
using QuickAccessProvideFn = std::function<std::unique_ptr<IDisposable>(
    IQuickPick *picker, const CancellationToken &token, const IQuickAccessProviderRunOptions &options)>;

class LambdaQuickAccessProvider final : public IQuickAccessProvider
{
public:
    LambdaQuickAccessProvider(QString prefix, QString placeholder, QuickAccessProvideFn provider)
        : m_prefix(std::move(prefix)), m_placeholder(std::move(placeholder)), m_provider(std::move(provider))
    {
    }

    QString prefix() const override { return m_prefix; }
    QString placeholder() const override { return m_placeholder; }

    // 对位基准 provide()：provider 填 picker，picker 的 show 由调用方触发；
    // 返回句柄在 picker 关闭时释放，闭包不持资源时给空句柄。
    std::unique_ptr<IDisposable> provide(IQuickPick *picker, const CancellationToken &token,
                                         const IQuickAccessProviderRunOptions &options) override
    {
        if (m_provider)
            return m_provider(picker, token, options);
        return nextpilot::plotscope::base::toDisposable([] {});
    }

private:
    QString m_prefix;
    QString m_placeholder;
    QuickAccessProvideFn m_provider;
};

// 对位基准 quickAccess.ts:182 IQuickAccessProviderDescriptor。
// ctor 在基准是 provider 构造器；C++ 侧用工厂函数承载（语言差异），when 用可空谓词
// 代 ContextKeyExpression（避免 quickinput 层依赖 contextkey 服务，headless 可链）。
struct IQuickAccessProviderDescriptor
{
    std::function<std::unique_ptr<IQuickAccessProvider>()> ctor;
    QString prefix;
    QString placeholder;
    QStringList helpEntries;
    QString contextKey;
    std::function<bool()> when;
};

// 对位基准 quickAccess.ts:212 Extensions.Quickaccess。
struct QuickAccessExtensions
{
    static constexpr const char *Quickaccess = "workbench.contributions.quickaccess";
};

// 对位基准 quickAccess.ts:222 IQuickAccessRegistry。
class IQuickAccessRegistry
{
public:
    virtual ~IQuickAccessRegistry() = default;
    virtual std::unique_ptr<IDisposable>
    registerQuickAccessProvider(const IQuickAccessProviderDescriptor &provider) = 0;
    virtual QList<IQuickAccessProviderDescriptor> getQuickAccessProviders() = 0;
    virtual const IQuickAccessProviderDescriptor *getQuickAccessProvider(const QString &prefix) = 0;
    virtual void clear() = 0;
};

// 对位基准 quickAccess.ts:242 QuickAccessRegistry（C++ 轻量实现，单例，headless 可链）：
// default provider（空前缀）单列，其余按前缀长度降序排，长前缀优先（基准同款语义）。
class QuickAccessRegistry final : public IQuickAccessRegistry
{
public:
    static QuickAccessRegistry &instance();

    std::unique_ptr<IDisposable> registerQuickAccessProvider(const IQuickAccessProviderDescriptor &provider) override;
    QList<IQuickAccessProviderDescriptor> getQuickAccessProviders() override;
    const IQuickAccessProviderDescriptor *getQuickAccessProvider(const QString &prefix) override;
    void clear() override;

private:
    QuickAccessRegistry() = default;
    QList<IQuickAccessProviderDescriptor> m_providers;
    IQuickAccessProviderDescriptor m_defaultProvider;
    bool m_hasDefault = false;
};

} // namespace nextpilot::plotscope::workbench
