#pragma once

// 对位 VSCode `src/vs/platform/instantiation/common/instantiationService.ts`：
//   - 持有 `ServiceCollection`（基准 `readonly _services`），构造只
//     `set(IInstantiationService, this)`，一个实例都不提前建。
//   - 取用走 `_getServiceInstanceOrDescriptor`：先查本集合，未命中回父容器。
//   - 命中 descriptor 且尚未实例化时，经 `createRaw(accessor())` 建实例并写回集合，
//     `_activeInstantiations` 防依赖成环。
//   - `dispose()` 释放本容器造出的实例（外部灌入的实例不析构）。
//
// 本仓形式差异：
//   - `accessor()` / `createInstanceRaw`：C++ 无 TS 的 `get()` 全局代理，取用面必须显式。
//   - `diagnostics()`：注册/取用失败的诊断记录，基准无对应，排障用。
//   - 服务标识在集合内以 `id.name()` 为键并保留 `typeTag` 校验，取代 `Map<ServiceIdentifier, any>`。

#include "instantiation.h"

#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include <memory>
#include <stdexcept>
#include <utility>

namespace nextpilot::plotscope::instantiation {

// 对位基准 instantiationService.ts:21 CyclicDependencyError extends Error。
class CyclicDependencyError : public std::runtime_error
{
public:
    explicit CyclicDependencyError(const QString &detail)
        : std::runtime_error("cyclic dependency between services"), m_detail(detail)
    {
    }
    const QString &detail() const { return m_detail; }

private:
    QString m_detail;
};

// 对位基准 instantiationService.ts:399 TraceType（const enum）。
enum class TraceType
{
    None = 0,
    Creation = 1,
    Invocation = 2,
    Branch = 3,
};

// 对位基准 instantiationService.ts:406 Trace（DI 构造/调用追踪）。
// 基准 branch/stop 用于诊断依赖创建链；本仓以其值语义如实承载，供诊断消费。
class Trace
{
public:
    Trace(TraceType type, QString name) : m_type(type), m_name(std::move(name)) {}
    TraceType type() const { return m_type; }
    const QString &name() const { return m_name; }
    void addDependency(const QString &id, bool first) { m_dependencies.append({id, first}); }
    const QVector<QPair<QString, bool>> &dependencies() const { return m_dependencies; }

private:
    TraceType m_type = TraceType::None;
    QString m_name;
    QVector<QPair<QString, bool>> m_dependencies;
};

class InstantiationService final : public IInstantiationService
{
public:
    // 对位基准 `constructor(serviceCollection = new ServiceCollection(), strict = false, parent?)`。
    explicit InstantiationService(std::shared_ptr<ServiceCollection> services = nullptr, bool strict = false,
                                  InstantiationService *parent = nullptr);
    // 对位基准 `dispose()`：释放本容器经 descriptor 造出的实例。
    ~InstantiationService() override;
    InstantiationService(const InstantiationService &) = delete;
    InstantiationService &operator=(const InstantiationService &) = delete;

    ServicesAccessor accessor() const override;
    void *createInstanceRaw(const IDescriptor &descriptor) override;
    // 基准 `createInstance(descriptor)`：工厂拿宿主 accessor 取依赖。
    void *createInstanceRaw(const IDescriptor &descriptor, const ServicesAccessor &accessor);
    std::unique_ptr<IInstantiationService> createChild(const ServiceCollection &services) override;

    void dispose() override;

    // 注册失败 / 取用失败的诊断记录（含 typeTag 不符、递归建实例）。
    QStringList diagnostics() const;

private:
    // 对位基准 `_getOrCreateServiceInstance` + `_safeCreateAndCacheServiceInstance`。
    void *getOrCreateServiceInstance(const QString &id, const QString &typeTag) const;

    void appendDiagnostic(const QString &msg) const; // 可变成员，const 可取用

    std::shared_ptr<ServiceCollection> m_services;
    bool m_strict = false;
    InstantiationService *m_parent = nullptr;
    // 本容器造出的实例：id → (实例, 用来造它的 descriptor)，dispose 时按真实类型释放。
    mutable QHash<QString, std::pair<void *, std::shared_ptr<const IDescriptor>>> m_created;
    // 基准 `_servicesToMaybeDispose` 是 Set（迭代序）；C++ 服务析构带反注册副作用，
    // 故另记创建序，dispose 时逆序释放：后建先销毁，避免析构期访问已释放的依赖服务。
    mutable QStringList m_createdOrder;
    mutable QStringList m_diagnostics;
    // 对位基准 `_activeInstantiations`：同一 id 递归取用时直接拒绝，防依赖成环。
    mutable QSet<QString> m_activeInstantiations;
    bool m_disposed = false;
    // 对位基准 `_children`：dispose 级联子容器；child 析构时自己摘除。
    QVector<InstantiationService *> m_children;
};

} // namespace nextpilot::plotscope::instantiation
