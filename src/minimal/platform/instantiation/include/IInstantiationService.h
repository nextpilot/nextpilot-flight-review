#pragma once

// VSCode `IInstantiationService` / `ServiceCollection` / `SyncDescriptor` 的 C++ 对位。
//
// 语义：
//   - `ServiceCollection` 只声明“这个标识对应实例还是描述符”，不拥有实例。
//   - `createInstance(descriptor)` 按描述符造一个新实例；调用方负责生命周期。
//   - `createChild(collection)` 建子作用域：先查子项，未命中再查父项；子项覆盖父项。
//     descriptor 在 child 构造期立即实例化，实例归 child，析构时经 `destroyRaw` 释放。
//   - `invokeFunction(fn)` 只把类型化 `ServicesAccessor` 交给回调，不暴露字符串 locator。
//   - `accessor()` 借用宿主生命周期；不得保存到超出 InstantiationService 的作用域。

#include "ServiceIdentifier.h"

#include <QHash>
#include <QString>

#include <functional>
#include <memory>
#include <utility>

namespace nextpilot::plotscope::instantiation {

class IDescriptor
{
public:
    virtual ~IDescriptor() = default;
    virtual void *createRaw() const = 0;
    // 与 createRaw 对称：容器释放 descriptor 造出的实例时按真实类型 delete。
    virtual void destroyRaw(void *instance) const = 0;
    virtual bool supportsDelayedInstantiation() const = 0;
    virtual QString typeTag() const = 0;
};

template <class T> class SyncDescriptor final : public IDescriptor
{
public:
    using Factory = std::function<T *()>;

    explicit SyncDescriptor(Factory factory, bool supportsDelayedInstantiation = false)
        : m_factory(std::move(factory)), m_supportsDelayedInstantiation(supportsDelayedInstantiation)
    {
    }

    T *create() const { return m_factory ? m_factory() : nullptr; }
    void *createRaw() const override { return create(); }
    void destroyRaw(void *instance) const override { delete static_cast<T *>(instance); }
    QString typeTag() const override { return ServiceTypeTag<T>::value(); }
    bool supportsDelayedInstantiation() const override { return m_supportsDelayedInstantiation; }

private:
    Factory m_factory;
    bool m_supportsDelayedInstantiation = false;
};

class ServiceCollection
{
public:
    struct Entry
    {
        void *instance = nullptr;
        std::shared_ptr<const IDescriptor> descriptor;
        QString typeTag;

        bool isDescriptor() const { return descriptor != nullptr; }
    };

    template <class T> void set(const ServiceIdentifier<T> &id, T *instance)
    {
        Entry e;
        e.instance = instance;
        e.typeTag = id.typeTag();
        m_entries.insert(id.name(), e);
    }

    template <class T> void set(const ServiceIdentifier<T> &id, const SyncDescriptor<T> &descriptor)
    {
        Entry e;
        e.descriptor = std::make_shared<SyncDescriptor<T>>(descriptor);
        e.typeTag = id.typeTag();
        m_entries.insert(id.name(), e);
    }

    template <class T> bool has(const ServiceIdentifier<T> &id) const { return m_entries.contains(id.name()); }

    const Entry *find(const QString &id) const
    {
        auto it = m_entries.constFind(id);
        return it == m_entries.cend() ? nullptr : &it.value();
    }

    const QHash<QString, Entry> &entries() const { return m_entries; }
    int size() const { return m_entries.size(); }
    bool isEmpty() const { return m_entries.isEmpty(); }
    void clear() { m_entries.clear(); }

private:
    QHash<QString, Entry> m_entries;
};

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

    virtual ServicesAccessor accessor() const = 0;
    virtual void *createInstanceRaw(const IDescriptor &descriptor) = 0;
    virtual std::unique_ptr<IInstantiationService> createChild(const ServiceCollection &services) = 0;

    template <class T> T *createInstance(const SyncDescriptor<T> &descriptor)
    {
        return static_cast<T *>(createInstanceRaw(descriptor));
    }

    template <class Fn> auto invokeFunction(Fn &&fn) -> decltype(fn(std::declval<ServicesAccessor &>()))
    {
        ServicesAccessor a = accessor();
        return fn(a);
    }
};

} // namespace nextpilot::plotscope::instantiation
