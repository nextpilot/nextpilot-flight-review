#pragma once

// 对位 VSCode `src/vs/platform/instantiation/common/descriptors.ts`：
// `SyncDescriptor` 只声明"怎么造"，不带实例；`supportsDelayedInstantiation` 只是依赖图
// 展开策略的标记，与"构造期建不建"无关（实例一律在首次取用时创建）。

#include <QString>
#include <functional>
#include <memory>
#include <utility>

namespace nextpilot::plotscope::instantiation {

// ServiceTypeTag 完整定义在 instantiation.h（本头文件由其 include，定义已在先）。
template <class T> struct ServiceTypeTag;

class ServicesAccessor;

class IDescriptor
{
public:
    virtual ~IDescriptor() = default;
    virtual void *createRaw(const ServicesAccessor &accessor) const = 0;
    // 与 createRaw 对称：容器释放 descriptor 造出的实例时按真实类型 delete。
    virtual void destroyRaw(void *instance) const = 0;
    virtual bool supportsDelayedInstantiation() const = 0;
    virtual QString typeTag() const = 0;
};

// 对位基准 `ServiceCollection.set(id, instance)`：格子里放的是外部持有的实例，
// 容器只借不拥有，dispose 时不 delete。用于"实例生命周期由外部装配点管理、但要经
// ServicesAccessor 暴露给契约消费方"的场景（如 data 领域聚合根由 contribution 持有）。
// 与 SyncDescriptor 的区别仅在销毁语义：createRaw 相同，destroyRaw 为空操作。
template <class T> class ExternalDescriptor final : public IDescriptor
{
public:
    using Factory = std::function<T *(const ServicesAccessor &)>;

    explicit ExternalDescriptor(Factory factory) : m_factory(std::move(factory)) {}
    explicit ExternalDescriptor(std::function<T *()> factory)
        : m_factory([f = std::move(factory)](const ServicesAccessor &) { return f ? f() : nullptr; })
    {
    }

    void *createRaw(const ServicesAccessor &accessor) const override
    {
        return m_factory ? m_factory(accessor) : nullptr;
    }
    void destroyRaw(void *) const override {} // 外部所有权：容器不 delete。
    bool supportsDelayedInstantiation() const override { return false; }
    QString typeTag() const override { return ServiceTypeTag<T>::value(); }

private:
    Factory m_factory;
};

// 对位基准 descriptors.ts:19 SyncDescriptor0<T>：无参构造描述符（ctor: new()=>T）。
// clang-format off
template <class T>
struct SyncDescriptor0
// clang-format on
{
    using Factory = std::function<T *()>;
    Factory ctor;
};

// clang-format off
template <class T>
class SyncDescriptor final : public IDescriptor
// clang-format on
{
public:
    // 对位基准 `new SyncDescriptor(Ctor, args)`：构造期只存工厂，实例化时由容器把
    // `ServicesAccessor` 交给工厂（服务依赖经 accessor 取，不在构造参数里逐个传）。
    using Factory = std::function<T *(const ServicesAccessor &)>;

    // 对位基准 `new SyncDescriptor(ctor, args, supportsDelayedInstantiation)`：默认 Eager。
    explicit SyncDescriptor(Factory factory, bool supportsDelayedInstantiation = false)
        : m_factory(std::move(factory)), m_supportsDelayedInstantiation(supportsDelayedInstantiation)
    {
    }

    // 无依赖工厂（注册表/贡献这类不取服务的类型）。
    explicit SyncDescriptor(std::function<T *()> factory, bool supportsDelayedInstantiation = false)
        : m_factory([f = std::move(factory)](const ServicesAccessor &) { return f ? f() : nullptr; }),
          m_supportsDelayedInstantiation(supportsDelayedInstantiation)
    {
    }

    T *create(const ServicesAccessor &accessor) const { return m_factory ? m_factory(accessor) : nullptr; }
    void *createRaw(const ServicesAccessor &accessor) const override { return create(accessor); }
    void destroyRaw(void *instance) const override { delete static_cast<T *>(instance); }
    QString typeTag() const override { return ServiceTypeTag<T>::value(); }
    bool supportsDelayedInstantiation() const override { return m_supportsDelayedInstantiation; }

private:
    Factory m_factory;
    bool m_supportsDelayedInstantiation = false;
};

} // namespace nextpilot::plotscope::instantiation
