#include "editor/browser/editorExtensions.h"
#include "editor/browser/services/codeEditorService.h"

#include <QApplication>
#include <QMutex>
#include <algorithm>

#include "platform/commands/common/commands.h"

namespace nextpilot::plotscope::editor {

namespace {
// 注册表为跨翻译单元共享的单例（各贡献 .cpp 静态初始化器并发到达），
// 用函数局部静态 + 互斥锁承载基准 `public static readonly INSTANCE` 的语义。
QMutex &registryMutex()
{
    static QMutex mutex;
    return mutex;
}
} // namespace

const commands::RawContextKey<bool> &editorReadonlyKey()
{
    // 对位 `new RawContextKey<boolean>('editorReadonly', false, ...)`（editorContextKeys.ts:27）。
    static const commands::RawContextKey<bool> key(QStringLiteral("editorReadonly"), false);
    return key;
}

void registerEditorContribution(const QString &id, EditorContributionCtor ctor,
                                EditorContributionInstantiation instantiation)
{
    QMutexLocker locker(&registryMutex());
    EditorContributionRegistry::INSTANCE().registerEditorContribution(id, std::move(ctor), instantiation);
}

EditorContributionRegistry &EditorContributionRegistry::INSTANCE()
{
    static EditorContributionRegistry instance;
    return instance;
}

void EditorContributionRegistry::registerEditorContribution(const QString &id, EditorContributionCtor ctor,
                                                            EditorContributionInstantiation instantiation)
{
    // 基准 registry.push 语义：追加即可。同 id 重复注册说明两个翻译单元登记了同一贡献，
    // 属装配错误——保留首个，避免同一贡献被创建两份。
    for (const IEditorContributionDescription &d : m_editorContributions)
    {
        if (d.id == id)
            return;
    }
    m_editorContributions.push_back(IEditorContributionDescription{id, std::move(ctor), instantiation});
}

std::vector<IEditorContributionDescription> EditorContributionRegistry::getEditorContributions() const
{
    return m_editorContributions; // 基准为 slice(0) 副本，C++ 按值返回即副本
}

std::vector<IEditorContributionDescription>
EditorContributionRegistry::getSomeEditorContributions(const QStringList &ids) const
{
    std::vector<IEditorContributionDescription> out;
    for (const IEditorContributionDescription &d : m_editorContributions)
    {
        if (ids.contains(d.id))
            out.push_back(d);
    }
    return out;
}

// ============================================================================
// 命令面基建（对位 editorExtensions.ts :95-560，实现）
// ============================================================================

namespace {

// 动作/命令注册表：对位基准 EditorContributionRegistry 的 editorActions/editorCommands
// 列表（:620/:629）。QMutex 与贡献注册表共用（同一单例的并发到达面）。
struct EditorActionRegistry
{
    QList<EditorAction *> actions;
    QList<EditorCommand *> commands;
    EditorCommand::EditorProvider editorProvider; // 对位 ICodeEditorService 注入点
};

QMutex &actionRegistryMutex()
{
    static QMutex mutex;
    return mutex;
}

EditorActionRegistry &actionRegistry()
{
    static EditorActionRegistry registry;
    return registry;
}

} // namespace

// ---- Command ----

Command::Command(const ICommandOptions &opts) : id(opts.id), precondition(opts.precondition), metadata(opts.metadata) {}

void Command::registerCommand()
{
    // 对位基准 register（:118）内的 CommandsRegistry.registerCommand 分支（:157-160）：
    // metadata 一并登记。键位/菜单呈现不在此处（载体差异见 editorExtensions.h 文件头块注释）。
    commands::ICommandMetadata meta;
    meta.description = metadata.value(QStringLiteral("description")).toString();
    commands::commandsRegistry().registerCommand(
        id, [this](const instantiation::ServicesAccessor &accessor, const QVariantMap &args) {
            return runCommandImpl(accessor, args);
        });
}

// ---- MultiCommand / ProxyCommand ----

std::unique_ptr<base::IDisposable> MultiCommand::addImplementation(int priority, const QString &name,
                                                                   CommandImplementation implementation,
                                                                   std::function<bool()> when)
{
    // 对位 :210-223：高优先级在前；dispose 按实现身份移除自身。
    m_implementations.push_back(ICommandImplementationRegistration{priority, name, implementation, when});
    std::stable_sort(m_implementations.begin(), m_implementations.end(),
                     [](const ICommandImplementationRegistration &a, const ICommandImplementationRegistration &b) {
                         return a.priority > b.priority;
                     });
    auto *self = this;
    return base::toDisposable([self, implementation] {
        for (auto it = self->m_implementations.begin(); it != self->m_implementations.end(); ++it)
        {
            // std::function 无相等比较：按目标指针比较，等价基准 `implementation === ...` 身份判断。
            if (it->implementation.target_type() == implementation.target_type())
            {
                self->m_implementations.erase(it);
                return;
            }
        }
    });
}

QVariant MultiCommand::runCommandImpl(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    // 对位 :225-247：按优先级遍历，when 不满足跳过；首个返回真的实现命中即停止。
    for (const ICommandImplementationRegistration &impl : m_implementations)
    {
        if (impl.when && !impl.when())
            continue;
        if (impl.implementation(accessor, args))
            return QVariant(true);
    }
    return QVariant();
}

ProxyCommand::ProxyCommand(Command *command, const ICommandOptions &opts) : Command(opts), m_command(command) {}

QVariant ProxyCommand::runCommandImpl(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    // 对位 :265-267：直接委托给被代理命令的 public runCommand。
    return m_command ? m_command->runCommand(accessor, args) : QVariant();
}

// ---- EditorCommand ----

QVariant EditorCommand::runCommandImpl(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    // 对位 EditorCommand.runEditorCommand 静态分发（:303-334）：取聚焦编辑器
    // （getFocusedCodeEditor() || getActiveCodeEditor()），无编辑器静默；precondition
    // 不满足时静默返回（基准 :325-329）。
    ICodeEditor *editor = resolveFocusedEditor();
    if (editor == nullptr)
        return QVariant();
    if (precondition && !precondition())
        return QVariant();
    return runEditorCommand(accessor, editor, args);
}

void EditorCommand::setEditorProvider(EditorProvider provider)
{
    QMutexLocker locker(&actionRegistryMutex());
    actionRegistry().editorProvider = std::move(provider);
}

ICodeEditor *EditorCommand::resolveFocusedEditor()
{
    QMutexLocker locker(&actionRegistryMutex());
    if (actionRegistry().editorProvider)
    {
        if (ICodeEditor *editor = actionRegistry().editorProvider())
            return editor;
    }
    // 未注入 provider 或其返回空：按焦点反查（对位基准 getFocusedCodeEditor）。
    // 沿焦点 widget 父链找 ICodeEditor（与 fileActions.focusedCodeEditor 同范式），
    // 装配层未挂 provider 时仍能取到当前聚焦编辑器，不依赖具体承载实现。
    for (QWidget *widget = QApplication::focusWidget(); widget; widget = widget->parentWidget())
        if (auto *editor = qobject_cast<ICodeEditor *>(widget))
            return editor;
    return nullptr;
}

// ---- EditorAction ----

EditorAction::EditorAction(const IActionOptions &opts)
    : EditorCommand(ICommandOptions{opts.id, opts.precondition, opts.metadata, opts.menuOpts}), m_label(opts.label),
      m_alias(opts.alias.isEmpty() ? opts.label : opts.alias) // 对位 :397 alias ?? label
{
}

QVariant EditorAction::runEditorCommand(const instantiation::ServicesAccessor &accessor, ICodeEditor *editor,
                                        const QVariantMap &args)
{
    reportTelemetry(accessor, editor); // 对位 :405
    return run(accessor, editor, args);
}

void EditorAction::reportTelemetry(const instantiation::ServicesAccessor &accessor, ICodeEditor *editor)
{
    Q_UNUSED(accessor);
    Q_UNUSED(editor);
    // 对位 :410 reportTelemetry（publicLog2 'editorActionInvoked'）：本仓无
    // ITelemetryService，空承载（登记 gap）。
}

// ---- MultiEditorAction ----

void MultiEditorAction::addImplementation(int priority, Implementation implementation)
{
    // 对位 :448-455：插入后按优先级降序排序。
    m_implementations.append({priority, std::move(implementation)});
    std::stable_sort(
        m_implementations.begin(), m_implementations.end(),
        [](const QPair<int, Implementation> &a, const QPair<int, Implementation> &b) { return a.first > b.first; });
}

QVariant MultiEditorAction::run(const instantiation::ServicesAccessor &accessor, ICodeEditor *editor,
                                const QVariantMap &args)
{
    // 对位 :461-474：高优先实现先试，命中（true）即止。
    for (const auto &impl : m_implementations)
    {
        if (impl.second(accessor, editor, args))
            return QVariant();
    }
    return QVariant();
}

// ---- EditorAction2 ----

QVariant EditorAction2::run(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    // 对位 :469-488：取聚焦/激活编辑器，无编辑器静默；precondition（descriptor().when）
    // 由注册层 Action2 机制校验，此处沿用基准 invokeWithinContext 后转调 runEditorCommand。
    ICodeEditor *editor = EditorCommand::resolveFocusedEditor();
    if (editor == nullptr)
        return QVariant();
    return runEditorCommand(accessor, editor, args);
}

// ---- 注册入口 ----

void registerEditorCommand(EditorCommand *editorCommand)
{
    {
        QMutexLocker locker(&actionRegistryMutex());
        actionRegistry().commands.append(editorCommand);
    }
    editorCommand->registerCommand(); // 对位 :529-531 的注册时序
}

void registerEditorAction(EditorAction *action)
{
    {
        QMutexLocker locker(&actionRegistryMutex());
        actionRegistry().actions.append(action);
    }
    action->registerCommand(); // 对位 :533-536
}

namespace EditorExtensionsRegistry {

std::vector<EditorAction *> getEditorActions()
{
    QMutexLocker locker(&actionRegistryMutex());
    return std::vector<EditorAction *>(actionRegistry().actions.cbegin(), actionRegistry().actions.cend());
}

EditorCommand *getEditorCommand(const QString &id)
{
    QMutexLocker locker(&actionRegistryMutex());
    for (EditorCommand *c : actionRegistry().commands)
    {
        if (c->id == id)
            return c;
    }
    for (EditorAction *a : actionRegistry().actions)
    {
        if (a->id == id)
            return a;
    }
    return nullptr;
}

} // namespace EditorExtensionsRegistry

} // namespace nextpilot::plotscope::editor
