#pragma once

// 对位 VSCode `src/vs/platform/instantiation/common/extensions.ts`：
// `registerSingleton(id, ctor)` 只把 descriptor 放进全局表；真正实例化发生在
// `Workbench.startup()` → `initServices()` 遍历 `getSingletonServiceDescriptors()` 之后。

#include "../include/IInstantiationService.h"

#include <QString>
#include <QVector>

#include <functional>
#include <memory>

namespace nextpilot::plotscope::instantiation {

struct SingletonServiceDescriptor
{
    // 对位基准 `[ServiceIdentifier, SyncDescriptor]` 的对：表里存"怎么 set 进集合"，
    // 不存擦除后的字符串键，避免拼名字丢失类型。
    std::function<void(ServiceCollection &)> insert;
};

void appendSingletonDescriptor(const SingletonServiceDescriptor &descriptor);

const QVector<SingletonServiceDescriptor> &getSingletonServiceDescriptors();

template <class T> void registerSingleton(const ServiceIdentifier<T> &id, const SyncDescriptor<T> &descriptor)
{
    std::shared_ptr<const IDescriptor> d = std::make_shared<SyncDescriptor<T>>(descriptor);
    appendSingletonDescriptor(
        SingletonServiceDescriptor{[id, d](ServiceCollection &collection) { collection.set(id, d); }});
}

} // namespace nextpilot::plotscope::instantiation
