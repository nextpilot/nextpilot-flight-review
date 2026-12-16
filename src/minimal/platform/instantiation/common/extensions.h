#pragma once

// 对位 VSCode `src/vs/platform/instantiation/common/extensions.ts`：
// `registerSingleton(id, ctor)` 只把 descriptor 放进全局表；真正实例化发生在
// `Workbench.startup()` → `initServices()` 遍历 `getSingletonServiceDescriptors()` 之后。

#include "instantiation.h"

#include <QString>
#include <QVector>

#include <functional>
#include <memory>

namespace nextpilot::plotscope::instantiation {

// 对位基准 extensions.ts:11 InstantiationType（const enum）：服务实例化时机。
enum class InstantiationType
{
    Eager = 0,   // 消费方依赖时立即实例化
    Delayed = 1, // 首次使用时才实例化（推荐）
};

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

// 擦除类型的注册口：供"外部所有权".descriptor（如 ExternalDescriptor）把实例经契约暴露，
// 而不让容器接管生命周期。对位基准 ServiceCollection.set(id, instance) 的借出语义。
template <class T> void registerSingleton(const ServiceIdentifier<T> &id, std::shared_ptr<const IDescriptor> descriptor)
{
    appendSingletonDescriptor(SingletonServiceDescriptor{
        [id, descriptor](ServiceCollection &collection) { collection.set(id, descriptor); }});
}

} // namespace nextpilot::plotscope::instantiation
