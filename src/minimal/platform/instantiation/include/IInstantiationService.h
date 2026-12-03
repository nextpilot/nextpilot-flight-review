#pragma once

// 对位 VSCode `src/vs/platform/instantiation/common/instantiation.ts`：
// `ServicesAccessor` 是取服务的唯一入口，`IInstantiationService` 只声明
// createInstance / invokeFunction / createChild / dispose。

#include "../common/descriptors.h"
#include "../common/serviceCollection.h"

#include <QString>

#include <memory>
#include <utility>

namespace nextpilot::plotscope::instantiation {

class ServicesAccessor
{
public:
    using Lookup = std::function<void *(const QString &, const QString &)>;

    explicit ServicesAccessor(Lookup lookup = {}) : m_lookup(std::move(lookup)) {}

    template <class T> T *get(const ServiceIdentifier<T> &id) const
    {
        return m_lookup ? static_cast<T *>(m_lookup(id.name(), id.typeTag())) : nullptr;
    }

private:
    Lookup m_lookup;
};

class IInstantiationService
{
public:
    virtual ~IInstantiationService() = default;

    // 对位基准 `IInstantiationService.dispose()`：释放本容器造出的实例，级联子容器。
    virtual void dispose() = 0;

    virtual ServicesAccessor accessor() const = 0;
    virtual void *createInstanceRaw(const IDescriptor &descriptor) = 0;
    virtual std::unique_ptr<IInstantiationService> createChild(const ServiceCollection &services) = 0;

    template <class T> T *createInstance(const SyncDescriptor<T> &descriptor)
    {
        return static_cast<T *>(createInstanceRaw(descriptor));
    }

    template <class Fn, class... Args>
    auto invokeFunction(Fn &&fn, Args &&...args)
        -> decltype(fn(std::declval<ServicesAccessor &>(), std::declval<Args>()...))
    {
        ServicesAccessor a = accessor();
        return fn(a, std::forward<Args>(args)...);
    }
};

// 容器自身也是服务（基准 `serviceCollection.set(IInstantiationService, this)`）。
inline constexpr ServiceIdentifier<IInstantiationService> kInstantiationServiceId{"instantiation.service"};

} // namespace nextpilot::plotscope::instantiation
