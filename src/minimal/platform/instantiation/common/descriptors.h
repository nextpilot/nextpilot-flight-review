#pragma once

// 对位 VSCode `src/vs/platform/instantiation/common/descriptors.ts`：
// `SyncDescriptor` 只声明"怎么造"，不带实例；`supportsDelayedInstantiation` 只是依赖图
// 展开策略的标记，与"构造期建不建"无关（实例一律在首次取用时创建）。

#include "ServiceIdentifier.h"

#include <QString>
#include <functional>
#include <memory>
#include <utility>

namespace nextpilot::plotscope::instantiation {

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

template <class T> class SyncDescriptor final : public IDescriptor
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
