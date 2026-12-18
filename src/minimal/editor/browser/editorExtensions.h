#pragma once

// 对位 VSCode `src/vs/editor/browser/editorExtensions.ts` 的编辑器贡献注册面
// （1.148.0）。本文件承载其中与本仓相关的子集：registerEditorContribution /
// EditorContributionInstantiation / IEditorContributionDescription /
// EditorContributionRegistry + EditorExtensionsRegistry 命名空间。
// registerEditorAction / registerEditorCommand / registerDiffEditorContribution
// 随对应机制（EditorAction/EditorCommand/diff editor）立项时补齐，不预做空壳。
//
// 语言差异（逐条登记）：
//   - 基准 ctor 为 `{ new(editor: ICodeEditor, ...services) }`，服务经 DI 装饰器注入；
//     C++ 承载为工厂函数 `IEditorContribution *(ICodeEditor *)`，服务由各贡献构造函数
//     自行取用。工厂/命令形参一律取契约 ICodeEditor*：贡献只认统一契约，不感知承载实现。
//   - 基准按模块顶层调用注册；C++ 以各贡献 .cpp 的静态初始化器承载（等价时点：
//     main 之前完成注册，编辑器构造时注册表已就绪）。

#include <functional>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>
#include <vector>
#include <memory>

#include "editor/common/editorCommon.h"
#include "editor/browser/services/codeEditorService.h"
#include "platform/actions/common/actions.h"
#include "platform/contextkey/common/contextkey.h"
#include "platform/instantiation/common/instantiation.h"

namespace nextpilot::plotscope::editor {

// 对位 editorExtensions.ts:702 `export const SelectAllCommand = registerCommand(new MultiCommand({...}))`
// 的命令 id（enabled/menu 元数据面随该 MultiCommand 一并归位）。字面量只留在本文件，
// 消费点（workbench 侧注册与菜单）引用本常量。
constexpr const char *SelectAllCommand = "editor.action.selectAll";

// 对位 EditorContributionInstantiation（editorExtensions.ts:34）：贡献的实例化时机。
// 语义逐字对位基准注释——
//   Eager                  编辑器构造即创建（可参与 saveViewState/restoreViewState）；
//   AfterFirstRender       首次渲染后至迟 50ms 创建；经 getContribution 显式请求则提前；
//   BeforeFirstInteraction 用户交互事件（鼠标/键盘）前创建；显式请求提前；
//   Eventually             空闲时创建，至迟编辑器创建后 5000ms；显式请求提前；
//   Lazy                   仅经 getContribution 显式请求时创建。
enum class EditorContributionInstantiation
{
    Eager,
    AfterFirstRender,
    BeforeFirstInteraction,
    Eventually,
    Lazy,
};

// 对位 ServicesAccessor（editorExtensions.ts:30）= InstantiationServicesAccessor。
using ServicesAccessor = instantiation::ServicesAccessor;

// 对位 registerEditorContribution 的 ctor 形参（editorExtensions.ts:552）。
// 返回裸指针：贡献以编辑器为 Qt 父对象（父子树兜底生命周期），dispose() 为显式契约。
using EditorContributionCtor = std::function<IEditorContribution *(editor::ICodeEditor *editor)>;

// 对位 DiffEditorContributionCtor（editorExtensions.ts:32）= IConstructorSignature<IDiffEditorContribution, [IDiffEditor]>。
// 本仓无 IDiffEditorContribution/IDiffEditor 具体实现承载，以空指针工厂签名承载契约位置。
using DiffEditorContributionCtor = std::function<void *()>;

// 对位 IDiffEditorContributionDescription（editorExtensions.ts:73）。
struct IDiffEditorContributionDescription
{
    QString id;                      // :74 id
    DiffEditorContributionCtor ctor; // :75 ctor
};

// 对位 IEditorContributionDescription（editorExtensions.ts:67）。
struct IEditorContributionDescription
{
    QString id;                                    // 贡献 id（基准 contribution ID 常量，逐字）
    EditorContributionCtor ctor;                   // 构造工厂（语言差异见文件头）
    EditorContributionInstantiation instantiation; // 实例化时机
};

// 对位 registerEditorContribution（editorExtensions.ts:552）。
// 贡献的生命周期绑定到具体编辑器实例；编辑器构造时按 instantiation 实例化。
void registerEditorContribution(const QString &id, EditorContributionCtor ctor,
                                EditorContributionInstantiation instantiation);

// 对位 EditorContributionRegistry（editorExtensions.ts:592）。
class EditorContributionRegistry
{
public:
    // 对位 `public static readonly INSTANCE = new EditorContributionRegistry()`（:595）。
    static EditorContributionRegistry &INSTANCE();

    // 对位 registerEditorContribution（:604）：追加注册（同 id 重复注册为契约错误，忽略并保留首个）。
    void registerEditorContribution(const QString &id, EditorContributionCtor ctor,
                                    EditorContributionInstantiation instantiation);
    // 对位 getEditorContributions（:608）：返回副本。
    std::vector<IEditorContributionDescription> getEditorContributions() const;
    // 对位 getSomeEditorContributions（:616）：按 id 过滤。
    std::vector<IEditorContributionDescription> getSomeEditorContributions(const QStringList &ids) const;

private:
    EditorContributionRegistry() = default;
    std::vector<IEditorContributionDescription> m_editorContributions;
};

// 对位 EditorExtensionsRegistry 命名空间（editorExtensions.ts:567）。
namespace EditorExtensionsRegistry {
// 对位 getEditorContributions（:575）。
inline std::vector<IEditorContributionDescription> getEditorContributions()
{
    return EditorContributionRegistry::INSTANCE().getEditorContributions();
}
// 对位 getSomeEditorContributions（:579）。
inline std::vector<IEditorContributionDescription> getSomeEditorContributions(const QStringList &ids)
{
    return EditorContributionRegistry::INSTANCE().getSomeEditorContributions(ids);
}
} // namespace EditorExtensionsRegistry

// ============================================================================
// 命令面基建（对位 editorExtensions.ts :95-560 的 Command/EditorCommand/
// EditorAction/MultiEditorAction + EditorActionRegistry）。registerEditorAction /
// registerEditorCommand 未实现，随对应机制立项时补齐。
//
// 语言差异（逐条登记）：
//   - 基准 Command::register() 会写入 KeybindingsRegistry/MenuRegistry/CommandsRegistry
//     三处；本仓 keybinding 呈现走 SARibbon（workbench.contribution 聚合）、MenuRegistry
//     属 workbench 层，editor 层不可反向包含——故 EditorAction 只保存 menuOpts 数据面，
//     register 仅写入本仓 CommandsRegistry（platform 层，等价基准 CommandsRegistry
//     .registerCommand 分支）；键位/菜单呈现由 workbench 各 contribute 文件登记。
//   - 基准 EditorCommand::runEditorCommand 经 ICodeEditorService 取聚焦编辑器并
//     invokeWithinContext 求值 precondition；本仓以静态注入点 EditorProvider 承载
//     （workbench/测试装配时 setEditorProvider 注入聚焦编辑器），
//     precondition 以谓词函数承载（基准 ContextKeyExpression → std::function<bool()>，
//     求值点一致：执行前）。
//   - 基准 runEditorCommand 返回 void | Promise<void>；C++ 同步返回 QVariant
//     （invalid 对位 undefined）。
//   - 基准 T extends EditorAction 以构造器泛型注册；C++ 以堆对象 + 注册表持有
//     （unique_ptr 所有权），取用走 EditorExtensionsRegistry::getEditorActions()。
//   - reportTelemetry：本仓无 ITelemetryService，空承载（登记 gap）。
// ============================================================================

// 对位 EditorContextKeys.readOnly（editorContextKeys.ts:27
// `export const readOnly = new RawContextKey<boolean>('editorReadonly', false, ...)`）；
// 基准的 EditorContextKeys.writable（:48）就是它的取反 `readOnly.toNegated()`。
// 基准由 codeEditorWidget.ts:2237 `readOnly.bindTo(contextKeyService)` 写进编辑器自身的作用域键服务、
// :2266 随 `options.get(EditorOption.readOnly)` 刷新；本仓键表只有工作台全局 IContextKeyService
// （per-editor scoped service 未承载），故键实例的唯一落点放在 precondition 求值面（基准
// editorExtensions.ts:319 `kbService.contextMatchesRules(precondition)` 读的就是这个键），
// 写入点见 ScintillaEditorWidget 构造 / updateOptions / 焦点进入。
const commands::RawContextKey<bool> &editorReadonlyKey();

// 对位 ICommandMenuOptions（editorExtensions.ts:88）。
struct ICommandMenuOptions
{
    QString menuId;
    QString title;
    QString icon;
};

// 对位 ICommandKeybindingsOptions（editorExtensions.ts:80 extends IKeybindings）。
// 本仓 keybinding 呈现走 SARibbon，kbExpr/weight/args 以数据面承载（载体差异见文件头）。
struct ICommandKeybindingsOptions
{
    std::function<bool()> kbExpr; // :81 对位 ContextKeyExpression | null → 谓词
    int weight = 0;               // :82 weight
    QVariant args;                // :86 默认 keybinding 参数
};

// 对位 ICommandOptions（editorExtensions.ts:95）。
struct ICommandOptions
{
    QString id;
    std::function<bool()> precondition; // 载体差异：ContextKeyExpression | undefined → 谓词
    QVariantMap metadata;               // 对位 ICommandMetadata（commands.ts:39，QVariantMap 承载）
    QList<ICommandMenuOptions> menuOpts;
};

// 对位 CommandImplementation（editorExtensions.ts:194）：(accessor, args) => boolean | Promise<void>。
// 本仓同步返回 bool（Promise 以同步 bool 承载，见文件头 run 契约差异）。
using CommandImplementation = std::function<bool(const instantiation::ServicesAccessor &, const QVariantMap &)>;

// 对位 ICommandImplementationRegistration（editorExtensions.ts:196）。
struct ICommandImplementationRegistration
{
    int priority = 0;                     // :197
    QString name;                         // :198
    CommandImplementation implementation; // :199
    std::function<bool()> when;           // :200 对位 ContextKeyExpression → 谓词
};

class EditorCommand; // 前向声明：EditorControllerCommand 模板签名使用（:276）。

// 对位 abstract class Command（editorExtensions.ts:104）。
class Command
{
public:
    explicit Command(const ICommandOptions &opts);
    virtual ~Command() = default;

    QString id;                         // 对位 :109 public readonly id
    std::function<bool()> precondition; // 对位 :110
    QVariantMap metadata;               // 对位 :113 metadata（ICommandMetadata → QVariantMap）

    // 对位 register（:118）：本仓承载只写 CommandsRegistry（差异见文件头块注释）。
    virtual void registerCommand();

    // 对位 runCommand(accessor, args)（:183 public）：外部/代理命令的统一执行入口。
    QVariant runCommand(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
    {
        return runCommandImpl(accessor, args);
    }

protected:
    // 对位 runCommand 的实现分歧点（:183 abstract）：子类实现。
    virtual QVariant runCommandImpl(const instantiation::ServicesAccessor &accessor, const QVariantMap &args) = 0;
};

// 对位 MultiCommand extends Command（editorExtensions.ts:203）：多实现的命令，高优先级先命中。
// 本仓同步返回 bool（基准 void | Promise<void>），实现注册与 dispose 语义对齐。
class MultiCommand : public Command
{
public:
    using Command::Command;
    // 对位 addImplementation（:210）：按优先级降序插入；返回 disposable 由调用方持有。
    std::unique_ptr<base::IDisposable> addImplementation(int priority, const QString &name,
                                                         CommandImplementation implementation,
                                                         std::function<bool()> when = {});

protected:
    QVariant runCommandImpl(const instantiation::ServicesAccessor &accessor, const QVariantMap &args) override;

private:
    QList<ICommandImplementationRegistration> m_implementations; // 降序
};

// 对位 ProxyCommand extends Command（editorExtensions.ts:257）：委托到另一命令的实现。
class ProxyCommand : public Command
{
public:
    ProxyCommand(Command *command, const ICommandOptions &opts);

protected:
    QVariant runCommandImpl(const instantiation::ServicesAccessor &accessor, const QVariantMap &args) override;

private:
    Command *m_command = nullptr;
};

// clang-format off
// 对位 IContributionCommandOptions<T>（editorExtensions.ts:272 extends ICommandOptions）。
template <typename T>
struct IContributionCommandOptions : ICommandOptions
// clang-format on
{
    std::function<void(T *, const QVariantMap &)> handler; // :273 对位 (controller, args) => void
};

// clang-format off
// 对位 EditorControllerCommand<T extends IEditorContribution>（editorExtensions.ts:275）。
template <typename T>
struct EditorControllerCommand
// clang-format on
{
    // :276 对位 new(opts: IContributionCommandOptions<T>): EditorCommand。
    std::function<EditorCommand *(const IContributionCommandOptions<T> &)> create;
};

// 对位 abstract class EditorCommand extends Command（editorExtensions.ts:278）。
class EditorCommand : public Command
{
public:
    using Command::Command;

    // 对位 runEditorCommand（:337 abstract）。
    virtual QVariant runEditorCommand(const instantiation::ServicesAccessor &accessor, ICodeEditor *editor,
                                      const QVariantMap &args) = 0;

    // 对位 runCommand（:345）：resolveFocusedEditor() → 无编辑器静默（基准 "well, at least
    // we tried..." :339）→ runEditorCommand。
    QVariant runCommandImpl(const instantiation::ServicesAccessor &accessor, const QVariantMap &args) override;

    // 对位 static runEditorCommand 的取焦点逻辑（:307-311 getFocusedCodeEditor() ||
    // getActiveCodeEditor()）：以注入点承载。workbench 装配时 setEditorProvider；
    // 未注入时返回空（等价基准 getFocusedCodeEditor 取不到）。
    using EditorProvider = std::function<ICodeEditor *()>;
    static void setEditorProvider(EditorProvider provider);
    static ICodeEditor *resolveFocusedEditor();
};

// 对位 IEditorActionContextMenuOptions（editorExtensions.ts:339）。
struct IEditorActionContextMenuOptions
{
    QString group;
    int order = 0;
};

// 对位 IActionOptions（editorExtensions.ts:357）。
struct IActionOptions
{
    QString id;
    QString label;
    QString alias;
    std::function<bool()> precondition;
    QVariantMap metadata;
    QList<ICommandMenuOptions> menuOpts;
    QList<IEditorActionContextMenuOptions> contextMenuOpts;
};

// 对位 abstract class EditorAction extends EditorCommand（editorExtensions.ts:355）。
class EditorAction : public EditorCommand
{
public:
    explicit EditorAction(const IActionOptions &opts);

    // 对位 :393-400 public readonly label/alias。
    const QString &label() const { return m_label; }
    const QString &alias() const { return m_alias; }

    // 对位 :403 runEditorCommand：reportTelemetry → run。
    QVariant runEditorCommand(const instantiation::ServicesAccessor &accessor, ICodeEditor *editor,
                              const QVariantMap &args) override;

    // 对位 :427 abstract run(accessor, editor, args)。
    virtual QVariant run(const instantiation::ServicesAccessor &accessor, ICodeEditor *editor,
                         const QVariantMap &args) = 0;

protected:
    // 对位 :410 reportTelemetry：本仓无遥测服务，空承载（登记 gap）。
    virtual void reportTelemetry(const instantiation::ServicesAccessor &accessor, ICodeEditor *editor);

private:
    QString m_label;
    QString m_alias;
};

// 对位 EditorActionImplementation（editorExtensions.ts:425）：(accessor, editor, args) => boolean | Promise<void>。
using EditorActionImplementation =
    std::function<bool(const instantiation::ServicesAccessor &, ICodeEditor *, const QVariantMap &)>;

// 对位 MultiEditorAction（editorExtensions.ts:427）：高优先实现先命中。
class MultiEditorAction : public EditorAction
{
public:
    using EditorAction::EditorAction;
    using Implementation =
        std::function<bool(const instantiation::ServicesAccessor &, ICodeEditor *, const QVariantMap &)>;
    // 对位 addImplementation（:447）：按优先级降序插入；返回值 dispose 由调用方管理，
    // 本仓登记为生命周期与动作同寿（登记差异）。
    void addImplementation(int priority, Implementation implementation);
    QVariant run(const instantiation::ServicesAccessor &accessor, ICodeEditor *editor,
                 const QVariantMap &args) override;

private:
    QList<QPair<int, Implementation>> m_implementations; // 降序排列
};

// 对位 abstract class EditorAction2 extends Action2（editorExtensions.ts:467）。
// 基准 run(accessor, ...args) 取聚焦/激活编辑器 → invokeWithinContext 校验 precondition →
// runEditorCommand；本仓以注入点 resolveFocusedEditor() 取编辑器、descriptor().precondition
// 谓词校验，语义等价（差异见文件头）。Action2 在 workbench namespace，此处完整限定。
class EditorAction2 : public ::nextpilot::plotscope::workbench::Action2
{
public:
    using ::nextpilot::plotscope::workbench::Action2::Action2;

    // 对位 run（:469）：取聚焦/激活编辑器，校验 precondition，转调 runEditorCommand。
    QVariant run(const instantiation::ServicesAccessor &accessor, const QVariantMap &args) override;

    // 对位 abstract runEditorCommand（:490）。
    virtual QVariant runEditorCommand(const instantiation::ServicesAccessor &accessor, ICodeEditor *editor,
                                      const QVariantMap &args) = 0;
};

// 对位 registerEditorCommand（editorExtensions.ts:528）/ registerEditorAction（:533）：
// 写入动作注册表 + CommandsRegistry（差异见文件头块注释）。所有权移交注册表。
void registerEditorCommand(EditorCommand *editorCommand);
void registerEditorAction(EditorAction *action);

namespace EditorExtensionsRegistry {
// 对位 getEditorActions（editorExtensions.ts 无直接导出，注册表 :620 registerEditorAction
// 维护的列表读取面；命名跟随 getEditorContributions 先例）。
std::vector<EditorAction *> getEditorActions();
EditorCommand *getEditorCommand(const QString &id);
} // namespace EditorExtensionsRegistry

} // namespace nextpilot::plotscope::editor
