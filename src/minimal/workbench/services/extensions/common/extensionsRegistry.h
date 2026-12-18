#pragma once

// 对位 VSCode `src/vs/workbench/services/extensions/common/extensionsRegistry.ts`：
// 扩展点注册机制。使用方登记扩展点（id + handler），扩展在 manifest 的
// `contributes.<extensionPoint>` 下写声明；机制把声明原样收集成 IExtensionPointUser
// （description + value + collector）交给该点的 handler，**机制不认识任何键的字段语义**。
//
// 语义归声明方：例如数据格式声明由数据引擎的 DataFormatRegistry 解释
// （对位基准 workbench 的 `languagesExtensionPoint.ts` + `LanguagesRegistry`）。
//
// 承载差异（登记于 docs/design/vscode-alignment.md）：
//   - 声明值泛型 `T` 收敛为 `QJsonValue`：机制层只收 manifest 里的原始 JSON，
//     字段语义由声明方解释（本仓无 manifest 结构化解释器）。
//   - `IExtensionPoint.defaultExtensionKind` / `canHandleResolver` 依赖 ExtensionKind 与
//     extension host 进程概念，本仓只有同进程内置扩展，不提供。
//   - `IExtensionPointDescriptor.jsonSchema` 与 `activationEventsGenerator` 分别依赖
//     JSON Schema 引擎与 ImplicitActivationEvents 生成器，本仓两者都没有，不提供。

#include "base/common/lifecycle.h"
#include "base/common/severity.h"
#include "platform/extensions/common/extensions.h"
#include "workbench/services/extensions/common/extensions.h"

#include <QJsonValue>
#include <QList>
#include <QString>

#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::workbench {

// extensionsRegistry.ts:23 `ExtensionMessageCollector`：声明方对某条声明报诊断的出口，
// 消息带扩展 id 与扩展点 id，由扩展服务统一落日志。
class ExtensionMessageCollector
{
public:
    ExtensionMessageCollector(std::function<void(const IMessage &)> messageHandler,
                              const IExtensionDescription &extension, const QString &extensionPointId);

    void error(const QString &message) { msg(foundation::Severity::Error, message); }
    void warn(const QString &message) { msg(foundation::Severity::Warning, message); }
    void info(const QString &message) { msg(foundation::Severity::Info, message); }

private:
    void msg(foundation::Severity type, const QString &message);

    std::function<void(const IMessage &)> m_messageHandler;
    IExtensionDescription m_extension;
    QString m_extensionPointId;
};

// extensionsRegistry.ts:61 `IExtensionPointUser<T>`：一条已收集的声明。
struct IExtensionPointUser
{
    IExtensionPointUser(IExtensionDescription description, QJsonValue value, ExtensionMessageCollector collector)
        : description(std::move(description)), value(std::move(value)), collector(std::move(collector))
    {
    }

    IExtensionDescription description;
    QJsonValue value;
    ExtensionMessageCollector collector;
};

class ExtensionPointUserDelta;

// extensionsRegistry.ts:67 `IExtensionPointHandler<T>`：handler 收到全量与「本次增删」。
using IExtensionPointHandler =
    std::function<void(const QList<IExtensionPointUser> &extensions, const ExtensionPointUserDelta &delta)>;

// extensionsRegistry.ts:69 `IExtensionPoint<T>`。
class IExtensionPoint
{
public:
    virtual ~IExtensionPoint() = default;

    virtual QString name() const = 0;
    // 基准返回 IDisposable（dispose 即摘 handler）；重复设置抛错。
    virtual std::unique_ptr<base::IDisposable> setHandler(IExtensionPointHandler handler) = 0;
};

// extensionsRegistry.ts:76 `ExtensionPointUserDelta<T>`：按扩展 id 求本次新增/移除。
class ExtensionPointUserDelta
{
public:
    // 基准 :86 `compute(previous: readonly IExtensionPointUser<T>[] | null, current)`：
    // previous 为 null 表示该点还没有过声明（首次全量都算新增）。
    static ExtensionPointUserDelta compute(const QList<IExtensionPointUser> *previous,
                                           const QList<IExtensionPointUser> &current);

    ExtensionPointUserDelta(QList<IExtensionPointUser> added, QList<IExtensionPointUser> removed)
        : m_added(std::move(added)), m_removed(std::move(removed))
    {
    }

    const QList<IExtensionPointUser> &added() const { return m_added; }
    const QList<IExtensionPointUser> &removed() const { return m_removed; }

private:
    static ExtensionIdentifierSet toSet(const QList<IExtensionPointUser> &users);

    QList<IExtensionPointUser> m_added;
    QList<IExtensionPointUser> m_removed;
};

// extensionsRegistry.ts:109 `ExtensionPoint<T>`：一个扩展点。
class ExtensionPoint final : public IExtensionPoint
{
public:
    explicit ExtensionPoint(QString name) : m_name(std::move(name)) {}

    QString name() const override { return m_name; }
    std::unique_ptr<base::IDisposable> setHandler(IExtensionPointHandler handler) override;

    // 基准 :142 `acceptUsers(users)`：整表替换该点的声明集，算出 delta 后回调 handler。
    void acceptUsers(const QList<IExtensionPointUser> &users);

private:
    void handle();

    QString m_name;
    std::optional<IExtensionPointHandler> m_handler;
    std::optional<QList<IExtensionPointUser>> m_users;
    std::optional<ExtensionPointUserDelta> m_delta;
};

// extensionsRegistry.ts:663 `IExtensionPointDescriptor<T>`：登记扩展点时的描述。
// 基准的 jsonSchema / defaultExtensionKind / canHandleResolver / activationEventsGenerator
// 见文件头承载差异。
struct IExtensionPointDescriptor
{
    QString extensionPoint;
    QList<const IExtensionPoint *> deps;
};

// extensionsRegistry.ts:676 `ExtensionsRegistryImpl`：扩展点表。
class ExtensionsRegistryImpl
{
public:
    // 默认构造 noexcept：成员只有 vector（默认构造不抛）。进程级常量在静态存储期构造，
    // 显式 noexcept 让 clang-tidy 的 bugprone-throwing-static-initialization 可静态证明不抛。
    ExtensionsRegistryImpl() noexcept = default;

    // 基准 :680 `registerExtensionPoint<T>(desc)`：重复登记抛错。
    ExtensionPoint *registerExtensionPoint(const IExtensionPointDescriptor &desc);
    // 基准 :696 `getExtensionPoints()`：按登记序返回。
    QList<ExtensionPoint *> getExtensionPoints() const;

private:
    // 登记序即返回序（基准 Map 的值序）；扩展点是个位数，按名查找线性即可。
    std::vector<std::unique_ptr<ExtensionPoint>> m_extensionPoints;
};

// extensionsRegistry.ts:705 `export const ExtensionsRegistry`：进程一份的扩展点表。
// 只供运行期取用（扩展服务、声明方 handler），不在静态初始化期登记扩展点。
extern ExtensionsRegistryImpl &ExtensionsRegistry;

} // namespace nextpilot::plotscope::workbench
