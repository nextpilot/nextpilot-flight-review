#pragma once

// commands.h —— 对位 VSCode src/vs/platform/commands/common/commands.ts（1:1）。
//
// 该文件在基准同时定义 ICommandService(commands.ts:22) / ICommand(commands.ts:33) /
// ICommandMetadata(commands.ts:39) / ICommandRegistry(commands.ts:58) / CommandsRegistry(commands.ts:67)。
// 本仓按管理员 52586169 第1步把 CommandsRegistry.h 并入此处，不另立文件。
// 类名/方法签名保持 PascalCase；语义、字段、契约逐条对位基准，不保留自造简化物。
//
// === 对位关系（commands.ts 行号）===
//   ICommandService.executeCommand        → commands.ts:22-27
//   ICommandHandler                        → commands.ts:31
//   ICommand { id, handler, metadata }     → commands.ts:33-37
//   ICommandMetadata { description,args,returns } → commands.ts:39-56
//   ICommandRegistry.onDidRegisterCommand  → commands.ts:59
//   ICommandRegistry.registerCommand(id,handler) → commands.ts:60
//   ICommandRegistry.registerCommand(ICommand)   → commands.ts:61
//   ICommandRegistry.registerCommandAlias  → commands.ts:62
//   ICommandRegistry.getCommand            → commands.ts:63
//   ICommandRegistry.getCommands           → commands.ts:64
//   CommandsRegistry                       → commands.ts:67-147
//
// === 语言差异 / 合法豁免（在对齐表单点登记）===
//   - ICommandMetadata.description：基准 ILocalizedString|string → QString（C++ 无本地化对象）。
//   - args[].constraint：基准 TypeConstraint(string|Function) → QString（类型名，执行期不宜传函数）。
//   - args[].schema：基准 IJSONSchema → QJsonObject。
//   - 参数校验 validateConstraints：基准在 registerCommand 内包装 handler；本仓在注册时
//     把校验编进 handler（见 commands.cpp），语义一致。
//   - 展示元数据（title/icon/when/shortcut/...）：基准不在本文件，分散在
//     contributes.commands/menus/keybindings，由 MenuRegistry/KeybindingsRegistry 承载；
//     本仓为 Ribbon + 命令面板呈现聚合成 CommandPresentation（SARibbon 合法豁免），
//     与基准 ICommandMetadata（参数校验）彻底分离，不再同名异义。

#include "base/common/errors.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"
// 本仓 when 求值基础设施（contextKeyService 单例）的承载点；历史由本头文件提供，
// 大量工作台代码依赖此传递 include。非基准契约，属 C++ 承载语言差异。
#include "platform/contextkey/common/contextkey.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include <functional>
#include <memory>
#include <optional>
#include <utility>

namespace nextpilot::plotscope::commands {

// 对位基准 ICommandEvent（commands.ts:17）：命令执行事件的数据契约（commandId + args）。
// 基准由 ICommandService 的 onWillExecuteCommand / onDidExecuteCommand 两个事件使用；
// 本仓命令服务只承载 executeCommand（13 处消费者均只用执行面），两个事件面无使用者，
// 未展开 emitter 实现，只保留基准数据形状，供后续事件面对位直接取用。
struct ICommandEvent
{
    QString commandId;
    QList<QVariant> args; // 对位 unknown[]：QVariant 承载任意实参
};

// 对位基准 `ICommandHandler = (accessor, ...args) => R`（commands.ts:31）：
// handler 首参是 ServicesAccessor，供 registerAction2 注册的 action.run(accessor, args) 取服务。
// C++ 同步承载：返回 QVariant（invalid 对位基准 undefined），失败抛 std::exception。
using ICommandHandler = std::function<QVariant(const ::nextpilot::plotscope::instantiation::ServicesAccessor &accessor,
                                               const QVariantMap &args)>;

// 便捷形态：无 accessor 的 handler（本仓大量注册点用不到服务）。对位基准
// `registerCommand(id, handler)` 的 handler 同样首参 accessor，这里在注册时补一个忽略
// accessor 的包装，统一存成 ICommandHandler。
// 判据：基准 commands.ts 只有首参 accessor 的 ICommandHandler（:31），没有无 accessor 形态；
// 全树同名 CommandHandler 只出现在 workbench/api/common/extHostCommands.ts:35 的私有接口里
// （扩展主机侧的记录结构，不同职责），属本仓注册便利位，保留本名。
using CommandHandler = std::function<QVariant(const QVariantMap &args)>;

// 对位基准 `ICommandMetadata.args[]` 的单个参数描述（commands.ts:45-54）。
// 判据：基准该处是 ICommandMetadata.args 的**内联匿名对象类型**（ReadonlyArray<{...}>），
// 1.148.0 全库零个具名 ICommandArgument；本仓为让它能被校验逻辑单独引用而具名，属承载差异，保留本名。
struct ICommandArgument
{
    QString name;
    bool isOptional = false;
    QString description;
    QString constraint; // 对位 TypeConstraint（string|Function）→ 类型名字符串（语言差异）
    QJsonObject schema; // 对位 IJSONSchema → QJsonObject
};

// 对位基准 `ICommandMetadata`（commands.ts:39-56）：命令的**参数校验元数据**，
// 不是展示元数据。基准用途：API 命令、键位提示、命令面板搜索的语义描述。
struct ICommandMetadata
{
    QString description;          // ILocalizedString|string → QString
    QList<ICommandArgument> args; // 可选；非空时注册期包装 handler 做参数校验
    QString returns;
};

// 对位基准 `ICommand`（commands.ts:33-37）：id + handler + 可选 metadata 合一。
struct ICommand
{
    QString id;
    ICommandHandler handler;
    std::shared_ptr<const ICommandMetadata> metadata; // metadata?: ICommandMetadata | null
};

// 对位基准 `ICommandsMap = Map<string, ICommand>`（commands.ts:29）。
// C++ 用 QMap 承载，键为 command id。
using ICommandsMap = QMap<QString, ICommand>;

// 对位基准 `ICommandService`（commands.ts:22-27）：命令执行服务。
// 注册/元数据/列表都归 CommandsRegistry（模块级单例，基准同口径），服务接口只有执行。
// C++ 无 Promise，同步承载为返回 QVariant：成功是有效值；未注册/异常返回 invalid
// QVariant（对位 reject/undefined），异常经 foundation::onUnexpectedError 上报。
class ICommandService
{
public:
    virtual ~ICommandService() = default;
    virtual QVariant executeCommand(const QString &id, const QVariantMap &args) = 0;
};

// 对位基准 commands.ts:58 ICommandRegistry（命令登记接口）。
// CommandsRegistry 是它的具体实现，显式继承使基准接口在公共面有具名承载者。
class ICommandRegistry
{
public:
    virtual ~ICommandRegistry() = default;
    using CommandListener = std::function<void(const QString &commandId)>;
    virtual std::unique_ptr<base::IDisposable> onDidRegisterCommand(CommandListener listener) = 0;
    virtual std::unique_ptr<base::IDisposable> registerCommand(const QString &id, CommandHandler handler) = 0;
    virtual std::unique_ptr<base::IDisposable> registerCommand(const ICommand &command) = 0;
    virtual std::unique_ptr<base::IDisposable> registerCommandAlias(const QString &oldId, const QString &newId) = 0;
    virtual std::optional<ICommand> getCommand(const QString &id) const = 0;
    virtual ICommandsMap getCommands() const = 0;
};

} // namespace nextpilot::plotscope::commands

// workbench 侧命令面：基准只认 commands.ts:22 ICommandService 一个命令服务接口，
// 工作台部件与模块一律写 commands::ICommandService（原 ICommands 别名已删除）。
namespace nextpilot::plotscope::workbench {

// 服务标识（对位 VSCode commands.ts 内 Extensions 常量；去 k 前缀）。
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::commands::ICommandService>
    CommandService{"commandService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::commands {

// === SARibbon / 命令面板呈现豁免（详见文件头）===
// 基准命令的 title/category/icon 来自 contributes.commands，when 来自 contributes.menus，
// shortcut 来自 contributes.keybindings，分三处声明；本仓 C++ 无 package.json，命令由代码
// 注册，故把命令的"呈现面"聚合为一条独立记录，与基准 ICommandMetadata（参数校验）分离。
// 该类型与下面四个 API 属 SARibbon 合法豁免，登记见本文件头。
struct CommandPresentation
{
    QString id;
    QString title;
    QString category;
    QString icon;
    QString when;
    QString shortcut;
    QString provider;       // 声明者归属（卸载按 provider 整批撤销）
    bool checkable = false; // 切换态按钮（网格/边框/图例/工具模式）
    bool large = false;     // 显式主入口（Ribbon 大按钮）
    QString galleryGroup;   // 非空则进图库，按组名聚合
    std::function<QString()> disabledReason;
    // 切换态按钮的真实状态来源（对位基准菜单项 checked 由上下文求值）：
    // 状态存在业务控件里，命令层只回答"现在是什么"，壳在分派后按它回写按钮勾选态，
    // 不靠按钮自己记、也不靠命令 handler 反推。空表示该命令不参与回写。
    std::function<bool()> checkedState;
    // 命令是否可执行的真实状态来源（对位基准菜单项 enabled 由上下文求值）：
    // 空表示始终可执行；壳在分派后/重建后按它置按钮 enabled，
    // 禁用时把 disabledReason() 拼进 tooltip 说明原因。
    std::function<bool()> enabledState;
};

// 对位基准 `ICommandRegistry`（commands.ts:58-65）+ `CommandsRegistry`（commands.ts:67-147）。
// 内部用 QHash<id, QList<Entry>> 承载基准 LinkedList<ICommand>：registerCommand 用 prepend
// （对位 unshift = 后注册优先），dispose 只移除本次注册的那一条（对位 removeFn），空链表删 key。
class CommandsRegistry : public ICommandRegistry
{
public:
    // 对位基准 `onDidRegisterCommand: Event<string>`（commands.ts:59,71-72）。
    // 注册命令时 fire(id)。返回 IDisposable，dispose 撤销该监听。
    using CommandListener = std::function<void(const QString &commandId)>;
    std::unique_ptr<base::IDisposable> onDidRegisterCommand(CommandListener listener) override;

    // 对位基准 `registerCommand(id, handler): IDisposable`（commands.ts:60）。
    // 便捷形态：handler 无 accessor，注册时包装成 ICommand。
    std::unique_ptr<base::IDisposable> registerCommand(const QString &id, CommandHandler handler) override;
    // 对位基准 `registerCommand(id, handler)` 的 accessor 形态（本仓补充，供 registerAction2）。
    std::unique_ptr<base::IDisposable> registerCommand(const QString &id, ICommandHandler handler);
    // 对位基准 `registerCommand(command: ICommand): IDisposable`（commands.ts:61）。
    // metadata.args 非空时在注册期包装 handler 做参数校验（对位 commands.ts:87-98）。
    std::unique_ptr<base::IDisposable> registerCommand(const ICommand &command) override;

    // 对位基准 `registerCommandAlias(oldId, newId): IDisposable`（commands.ts:62,125-127）：
    // 注册 oldId 的 handler，转发到 newId —— 基准经 accessor.get(ICommandService).executeCommand。
    std::unique_ptr<base::IDisposable> registerCommandAlias(const QString &oldId, const QString &newId) override;

    // 对位基准 `getCommand(id): ICommand | undefined`（commands.ts:63,129-135）：取最近注册的一条。
    std::optional<ICommand> getCommand(const QString &id) const override;
    // 对位基准 `getCommands(): ICommandsMap`（commands.ts:64,137-146）：每个 id 取其最近一条。
    ICommandsMap getCommands() const override;

    // ---- 以下为 C++ 承载的执行面（基准归在 ICommandService，本仓 registry 内实现同口径）----

    // 组合根注入：执行 accessor handler 时用它构造 ServicesAccessor（对位基准
    // 命令执行时从 InstantiationService 拿 accessor）。旧 CommandHandler 不需要它。
    using AccessorProvider = std::function<::nextpilot::plotscope::instantiation::ServicesAccessor()>;
    void setAccessorProvider(AccessorProvider provider) { m_accessorProvider = std::move(provider); }

    // 对位基准 `_tryExecuteCommand`（commandService.ts:92-105）：返回 handler 的结果；
    // 未注册或抛异常返回 invalid QVariant，并用 QString* 带回诊断消息（C++ 承载）。
    QVariant executeById(const QString &id, const QVariantMap &args, QString *error = nullptr) const;

    // 是否已注册 handler（对位基准 `getCommand(id) !== undefined`）。
    bool hasHandler(const QString &id) const { return getCommand(id).has_value(); }
    // 已登记 handler 的 id，排序后返回（对位 getCommands().keys()）。
    QStringList commandIds() const;

    // 只执行 handler（对位基准：命令表不求值 when、不持有上下文）。
    // 可见性/条件由命令元数据在工作台入口经 contextKeyService() 求值。
    bool execute(const QString &id, QString *error = nullptr);

    // ---- SARibbon / 命令面板呈现豁免 API（详见 CommandPresentation）----
    bool addCommandPresentation(const CommandPresentation &presentation);
    int removeCommandPresentations(const QString &provider);
    const CommandPresentation *getCommandPresentation(const QString &id) const;
    QList<CommandPresentation> commandPresentations() const { return m_presentations; }

private:
    struct Entry
    {
        quint64 token = 0;
        ICommand command;
    };
    QHash<QString, QList<Entry>> m_commands; // 对位 LinkedList<ICommand>，prepend = 后注册优先
    quint64 m_nextToken = 1;
    AccessorProvider m_accessorProvider;

    struct ListenerEntry
    {
        quint64 token = 0;
        CommandListener listener;
    };
    QList<ListenerEntry> m_didRegisterListeners;
    quint64 m_nextListenerToken = 1;

    QList<CommandPresentation> m_presentations; // 呈现豁免表

    // 参数校验（对位 commands.ts:87-98 的 validateConstraints 包装）。
    static ICommandHandler withArgumentValidation(ICommandHandler handler, const ICommandMetadata &metadata);
};

// 对位 VSCode `export const CommandsRegistry`：模块级单例，不是服务。
CommandsRegistry &commandsRegistry();

} // namespace nextpilot::plotscope::commands
