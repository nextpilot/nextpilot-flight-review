#pragma once

// 对位 VSCode `src/vs/platform/instantiation/common/instantiation.ts`：
// `ServicesAccessor` 是取服务的唯一入口，`IInstantiationService` 只声明
// createInstance / invokeFunction / createChild / dispose。

#include <QString>

#include <memory>
#include <typeinfo>
#include <utility>

namespace nextpilot::plotscope::instantiation {

// 服务类型 → 规范 typeTag。默认用 RTTI 名；各服务接口可在自己的头文件里做
// 全特化给出稳定可读 tag（如 "contextService"）。
// 对位基准 instantiation.ts:31 BrandedService = { _serviceBrand: undefined }。
// 服务类的品牌标记：C++ 以空标记基类承载（供 DI 约束识别"这是服务类"）。
struct BrandedService
{
};

// 对位基准 instantiation.ts:33 IConstructorSignature<T, Args>：构造签名契约。
// C++ 以模板 struct 承载构造签名（T 为产出类型，Args 为显式构造参数包）。
// clang-format off
template <class T, class... Args>
struct IConstructorSignature
// clang-format on
{
};

template <class T> struct ServiceTypeTag
{
    static QString value() { return QString::fromLatin1(typeid(T).name()); }
};

// clang-format off
template <class T>
class ServiceIdentifier
// clang-format on
{
public:
    constexpr explicit ServiceIdentifier(const char *name) : m_name(name) {}

    QString name() const { return QString::fromLatin1(m_name); }
    QString typeTag() const { return ServiceTypeTag<T>::value(); }
    const char *rawName() const { return m_name; }

    bool operator==(const ServiceIdentifier &other) const { return QString::compare(name(), other.name()) == 0; }
    bool operator!=(const ServiceIdentifier &other) const { return !(*this == other); }

private:
    const char *m_name;
};

} // namespace nextpilot::plotscope::instantiation

#include "descriptors.h"
#include "serviceCollection.h"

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
    auto invokeFunction(Fn &&fn,
                        Args &&...args) -> decltype(fn(std::declval<ServicesAccessor &>(), std::declval<Args>()...))
    {
        ServicesAccessor a = accessor();
        return fn(a, std::forward<Args>(args)...);
    }
};

// 容器自身也是服务（基准 `serviceCollection.set(IInstantiationService, this)`）。
inline constexpr ServiceIdentifier<IInstantiationService> kInstantiationServiceId{"instantiationService"};

} // namespace nextpilot::plotscope::instantiation
