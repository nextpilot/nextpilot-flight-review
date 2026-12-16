#pragma once

// 扩展服务抽象。对位 VSCode `src/vs/workbench/services/extensions/common/extensionService.ts`
// 的 `class ExtensionService implements IExtensionService`；activationEvents 的编排细节
// 对位 `src/vs/workbench/services/extensions/common/extensionsActivator.ts`（ExtensionsActivator）。
//
// minimal 实现：workbench/services/extensions/browser/ExtensionService；调用方（工作台/组合根/测试）
// 只持抽象指针。激活/反激活/拓扑/实例归属全部归实现方。

#include "workbench/services/extensions/common/extensionDescriptionRegistry.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/contributions.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workbench {

// 方法名对齐 VSCode IExtensionService 语义：
//   activateByEvent        ↔ ExtensionService.activateByEvent(activationEvent)
//   deactivateExtension    ↔ ExtensionService.deactivateExtension(extension)
//   isActivated            ↔ ExtensionService.isActivated(extensionId)
//   getActivatedExtensions ↔ ExtensionService 内部已激活扩展表的读面
//   getExtensions          ↔ ExtensionService.getExtensions()
class IExtensionService
{
public:
    virtual ~IExtensionService() = default;

    // 对位 VSCode `IExtensionService.initialize()`：扫描扩展目录并登记候选扩展，
    // 供 activateByEvent 使用。minimal 是同步实现（无 extension host 握手/端口协商）。
    virtual void initialize() = 0;

    // 按 activationEvent 激活匹配的内置扩展；disabledIds 排除；失败隔离，
    // 返回被跳过的扩展及原因。扩展在 initialize 里自取服务，不需要额外 UI 上下文。
    virtual QHash<QString, QString> activateByEvent(const QString &activationEvent, const QStringList &disabledIds) = 0;

    // 反激活一个扩展：命令/菜单/视图/状态整批撤，无悬空。
    virtual bool deactivateExtension(const QString &extensionId) = 0;

    // 彻底移除已登记扩展（卸载/重装路径）；deactivate 只反激活、保留登记。
    virtual bool unregisterExtension(const QString &extensionId) = 0;

    virtual bool isActivated(const QString &extensionId) const = 0;
    virtual QStringList getActivatedExtensions() const = 0;

    // 已登记（静态表）的扩展描述，供诊断/CLI 枚举。
    virtual QList<nextpilot::plotscope::workbench::IExtensionDescription> getExtensions() const = 0;

    // ── 以下三项是仓内扩展面（基准 `IExtensionService` 无对应方法）──────────────
    // 数据格式发现（contributes.datatypes）的唯一索引：manifest 声明与内置解析器元数据
    // 都汇总到这一份，业务侧不再自建第二张后缀表。登记。
    virtual const DatatypesRegistry &datatypesRegistry() const = 0;
    // 运行期声明数据格式（不伪装成扩展）：dataload 把内置解析器的运行期元数据投影进来。
    virtual void declareDatatypes(const QString &owner,
                                  const QList<nextpilot::plotscope::workbench::ILanguageContribution> &datatypes) = 0;
    virtual void undeclareDatatypes(const QString &owner) = 0;
};

} // namespace nextpilot::plotscope::workbench

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::workbench::IExtensionService>
    ExtensionService{"extensionService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
