#pragma once

// 对位 VSCode `src/vs/workbench/services/extensions/common/extensionDescriptionRegistry.ts`：
// 扩展描述集合，外加「激活事件 → 扩展」反向索引，支持整表 set、增量 deltaExtensions 与快照。
//
// 承载差异（登记于 docs/design/vscode-alignment.md）：
//   - `ExtensionDescriptionRegistry.isHostExtension` 依赖 IExtensionDescription 的 main/browser/api，
//     属 extension host 进程概念；本仓只有同进程内置扩展，无此判定，不提供。
//   - `LockableExtensionDescriptionRegistry` 系列依赖 Promise 异步锁（acquire 返回 Promise），
//     本仓无 Promise 运行期，且没有并发改写描述的客户，不提供。
//   - `extensionCmp` 的第三桶（under development）与目录名排序依赖 isUnderDevelopment /
//     extensionLocation，IExtensionDescription 视图未带；本仓只分内置/用户两桶，同桶按 identifier 排序。

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "platform/extensions/common/extensions.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>
#include <utility>

namespace nextpilot::plotscope::workbench {

// extensionDescriptionRegistry.ts:16 `DeltaExtensionsResult`。
struct DeltaExtensionsResult
{
    DeltaExtensionsResult(int versionId, QList<IExtensionDescription> removedDueToLooping)
        : versionId(versionId), removedDueToLooping(std::move(removedDueToLooping))
    {
    }

    int versionId;
    QList<IExtensionDescription> removedDueToLooping;
};

// extensionDescriptionRegistry.ts:258 `IActivationEventsReader`：
// 由调用方决定一条描述贡献哪些激活事件（基准由 package.json 解释器实现）。
class IActivationEventsReader
{
public:
    virtual ~IActivationEventsReader() = default;
    virtual QStringList readActivationEvents(const IExtensionDescription &extensionDescription) const = 0;
};

// extensionDescriptionRegistry.ts:22 `IReadOnlyExtensionDescriptionRegistry`。
class IReadOnlyExtensionDescriptionRegistry
{
public:
    virtual ~IReadOnlyExtensionDescriptionRegistry() = default;

    virtual bool containsActivationEvent(const QString &activationEvent) const = 0;
    virtual bool containsExtension(const QString &extensionId) const = 0;
    virtual QList<IExtensionDescription>
    getExtensionDescriptionsForActivationEvent(const QString &activationEvent) const = 0;
    virtual QList<IExtensionDescription> getAllExtensionDescriptions() const = 0;
    virtual std::optional<IExtensionDescription> getExtensionDescription(const QString &extensionId) const = 0;
    virtual std::optional<IExtensionDescription> getExtensionDescriptionByUUID(const QString &uuid) const = 0;
    virtual std::optional<IExtensionDescription>
    getExtensionDescriptionByIdOrUUID(const QString &extensionId, const std::optional<QString> &uuid) const = 0;
};

// extensionDescriptionRegistry.ts:251 `ExtensionDescriptionRegistrySnapshot`。
struct ExtensionDescriptionRegistrySnapshot
{
    ExtensionDescriptionRegistrySnapshot(int versionId, QList<IExtensionDescription> extensions)
        : versionId(versionId), extensions(std::move(extensions))
    {
    }

    int versionId;
    QList<IExtensionDescription> extensions;
};

// extensionDescriptionRegistry.ts:395 `SortBucket`：描述按来源分桶，桶内再按名字排序。
enum class SortBucket
{
    Builtin = 0,
    User = 1,
    Dev = 2
};

// extensionDescriptionRegistry.ts:391 `extensionCmp`。
int extensionCmp(const IExtensionDescription &a, const IExtensionDescription &b);

// extensionDescriptionRegistry.ts:414 `removeExtensions`。
QList<IExtensionDescription> removeExtensions(const QList<IExtensionDescription> &arr, const QStringList &toRemove);

// extensionDescriptionRegistry.ts:34 `ExtensionDescriptionRegistry`。
class ExtensionDescriptionRegistry : public base::Disposable, public IReadOnlyExtensionDescriptionRegistry
{
public:
    explicit ExtensionDescriptionRegistry(const IActivationEventsReader &activationEventsReader,
                                          QList<IExtensionDescription> extensionDescriptions = {});
    ~ExtensionDescriptionRegistry() override = default;

    ExtensionDescriptionRegistry(const ExtensionDescriptionRegistry &) = delete;
    ExtensionDescriptionRegistry &operator=(const ExtensionDescriptionRegistry &) = delete;

    // 整表替换，versionId 自增并触发 onDidChange；返回新的 versionId。
    int set(QList<IExtensionDescription> extensionDescriptions);

    // 先删后加，再剔除依赖成环的扩展（基准 :103）。
    DeltaExtensionsResult deltaExtensions(const QList<IExtensionDescription> &toAdd, const QStringList &toRemove);

    ExtensionDescriptionRegistrySnapshot getSnapshot() const;

    // 基准 `onDidChange`：描述表每次变化后触发。
    foundation::Event<void> onDidChange() const { return m_onDidChange.event(); }

    bool containsActivationEvent(const QString &activationEvent) const override;
    bool containsExtension(const QString &extensionId) const override;
    QList<IExtensionDescription>
    getExtensionDescriptionsForActivationEvent(const QString &activationEvent) const override;
    QList<IExtensionDescription> getAllExtensionDescriptions() const override;
    std::optional<IExtensionDescription> getExtensionDescription(const QString &extensionId) const override;
    std::optional<IExtensionDescription> getExtensionDescriptionByUUID(const QString &uuid) const override;
    std::optional<IExtensionDescription>
    getExtensionDescriptionByIdOrUUID(const QString &extensionId, const std::optional<QString> &uuid) const override;

private:
    void initialize();
    // 依赖成环的扩展整批剔除：反复剔掉「依赖全部可用」的节点，剩下的即环上节点（基准 :118）。
    static QList<IExtensionDescription>
    findLoopingExtensions(const QList<IExtensionDescription> &extensionDescriptions);

    const IActivationEventsReader &m_activationEventsReader;
    foundation::Emitter<void> m_onDidChange;
    int m_versionId = 0;
    QList<IExtensionDescription> m_extensionDescriptions;
    ExtensionIdentifierMap<IExtensionDescription> m_extensionsMap;
    QList<IExtensionDescription> m_extensionsArr;
    QHash<QString, QList<IExtensionDescription>> m_activationMap;
};

} // namespace nextpilot::plotscope::workbench
