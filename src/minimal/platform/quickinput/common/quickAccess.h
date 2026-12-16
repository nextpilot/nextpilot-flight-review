#pragma once

// 对位 VSCode platform/quickinput/common/quickAccess.ts：
// IQuickAccessProvider / IQuickAccessProviderDescriptor / IQuickAccessRegistry /
// QuickAccessRegistry / Extensions / DefaultQuickAccessFilterValue 集中于此。
// C++ 承载：TS 的 provider ctor 工厂用 LambdaQuickAccessProvider（闭包）适配，
// 属语言差异，不改契约名与机制语义。

#include "base/common/lifecycle.h"
#include "platform/quickinput/common/quickInput.h"

#include <algorithm>
#include <functional>
#include <vector>

namespace nextpilot::plotscope::quickinput {

// 对位基准 quickInput.ts:107 IQuickAccessOptions 的本仓最小面：字段留空时退回 provider 自带文案。
struct IQuickAccessOptions
{
    QString placeholder;
    bool preserveValue = false;
};

// 对位基准 quickAccess.ts:75 IQuickAccessController：快速访问调度面。
// show 只负责打开面板（基准 workbench/browser/parts/editor/breadcrumbsControl.ts 的
// useQuickPick 分支走这里）；pick 返回选中项，取消返回空。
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

// 对位基准 quickAccess.ts:107 DefaultQuickAccessFilterValue。
enum class DefaultQuickAccessFilterValue
{
    PRESERVE = 0,
    LAST = 1
};

// 快速访问 provider（基准 quickAccess.ts:120 IQuickAccessProvider）。
// 同一面板按输入前缀分派数据源；C++ 侧把 provide() 收敛为按 query 产出候选，
// 打分排序仍由 CommandPalette 统一负责。
// 面板持 provider 裸指针，所有权归注册方（Workbench），不随面板析构。
class IQuickAccessProvider
{
public:
    virtual ~IQuickAccessProvider() = default;

    virtual QString prefix() const = 0;
    virtual QString placeholder() const = 0;
    virtual QList<CommandPalette::Item> provide(const QString &query) = 0;
};

// lambda 适配器（语言差异：TS 直接注册 ctor，C++ 用闭包具名化），
// 让工作台以闭包注册 default / > / : 三个 provider，不必各造一个子类。
class LambdaQuickAccessProvider final : public IQuickAccessProvider
{
public:
    LambdaQuickAccessProvider(QString prefix, QString placeholder,
                              std::function<QList<CommandPalette::Item>(const QString &)> provider)
        : m_prefix(std::move(prefix)), m_placeholder(std::move(placeholder)), m_provider(std::move(provider))
    {
    }

    QString prefix() const override { return m_prefix; }
    QString placeholder() const override { return m_placeholder; }
    QList<CommandPalette::Item> provide(const QString &query) override
    {
        return m_provider ? m_provider(query) : QList<CommandPalette::Item>();
    }

private:
    QString m_prefix;
    QString m_placeholder;
    std::function<QList<CommandPalette::Item>(const QString &)> m_provider;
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
