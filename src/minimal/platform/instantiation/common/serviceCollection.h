#pragma once

// 对位 VSCode `src/vs/platform/instantiation/common/serviceCollection.ts`：
// 一格存"实例或描述符"，`set` 覆盖并返回旧值，`clone` 复制一格条目表。

#include "descriptors.h"

#include <QHash>
#include <QString>

#include <memory>
#include <utility>

namespace nextpilot::plotscope::instantiation {

class InstantiationService;

class ServiceCollection
{
public:
    // 对位基准 `_entries: Map<ServiceIdentifier, T | SyncDescriptor>`：一格存实例或描述符。
    struct Entry
    {
        void *instance = nullptr;
        std::shared_ptr<const IDescriptor> descriptor;
        QString typeTag;

        bool isDescriptor() const { return descriptor != nullptr; }
    };

    ServiceCollection() = default;
    // 对位基准 `constructor(...entries)`：先把条目灌进新集合。
    explicit ServiceCollection(const ServiceCollection &other) : m_entries(other.m_entries) {}

    template <class T> Entry set(const ServiceIdentifier<T> &id, T *instance)
    {
        Entry previous = peek(id.name());
        Entry e;
        e.instance = instance;
        e.typeTag = id.typeTag();
        m_entries.insert(id.name(), e);
        return previous;
    }

    template <class T> Entry set(const ServiceIdentifier<T> &id, const SyncDescriptor<T> &descriptor)
    {
        Entry previous = peek(id.name());
        Entry e;
        e.descriptor = std::make_shared<SyncDescriptor<T>>(descriptor);
        e.typeTag = id.typeTag();
        m_entries.insert(id.name(), e);
        return previous;
    }

    // descriptor 已擦除类型的入口：外部表（`registerSingleton`）逐条灌入时用。
    template <class T> Entry set(const ServiceIdentifier<T> &id, std::shared_ptr<const IDescriptor> descriptor)
    {
        Entry previous = peek(id.name());
        Entry e;
        e.descriptor = std::move(descriptor);
        e.typeTag = id.typeTag();
        m_entries.insert(id.name(), e);
        return previous;
    }

    template <class T> bool has(const ServiceIdentifier<T> &id) const { return m_entries.contains(id.name()); }

    // 对位基准 `get<T>(id)`：命中的格（实例或描述符），未命中为 nullptr。
    template <class T> Entry *get(const ServiceIdentifier<T> &id)
    {
        return const_cast<Entry *>(static_cast<const ServiceCollection &>(*this).get(id));
    }
    template <class T> const Entry *get(const ServiceIdentifier<T> &id) const
    {
        auto it = m_entries.constFind(id.name());
        return it == m_entries.cend() ? nullptr : &it.value();
    }

    ServiceCollection clone() const { return ServiceCollection(*this); }

private:
    // 对位基准 `set` 返回旧值：`const result = this._entries.get(id); this._entries.set(id, ...); return result`。
    Entry peek(const QString &name) const
    {
        auto it = m_entries.constFind(name);
        return it == m_entries.cend() ? Entry{} : it.value();
    }

    // 对位基准同文件内 `this._services._entries` 的直接访问：格读写只在本模块内。
    friend class InstantiationService;

    QHash<QString, Entry> m_entries;
};

} // namespace nextpilot::plotscope::instantiation
