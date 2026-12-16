#include "ScriptDebugContribution.h"

#include "platform/actions/common/actions.h"
#include "platform/commands/common/commands.h"
#include "platform/log/common/logService.h"
#include "workbench/common/contributions.h"

#include <QApplication>
#include <QDebug>
#include <QSet>
#include <QVariant>
#include <QVariantMap>
#include <QWidget>

#include <memory>

namespace nextpilot::plotscope::contrib::scripting {

namespace {

constexpr const char *kOwner = "core.scriptDebug";
constexpr const char *kRibbonPage = "ribbon.page.script";

using namespace nextpilot::plotscope;

// VSCode debugCommands.ts 命令 id（逐字对齐，不自造）。
constexpr const char *kDebugStart = "workbench.action.debug.start";
constexpr const char *kDebugRun = "workbench.action.debug.run";
constexpr const char *kDebugContinue = "workbench.action.debug.continue";
constexpr const char *kDebugStepOver = "workbench.action.debug.stepOver";
constexpr const char *kDebugStepInto = "workbench.action.debug.stepInto";
constexpr const char *kDebugStepOut = "workbench.action.debug.stepOut";
constexpr const char *kDebugStop = "workbench.action.debug.stop";
constexpr const char *kToggleBreakpoint = "editor.debug.action.toggleBreakpoint";

} // namespace

ScriptDebugContribution::ScriptDebugContribution(const ServicesAccessor &accessor)
{
    using namespace nextpilot::plotscope;
    m_commands = accessor.get(workbench::Extensions::CommandService);
    m_log = accessor.get(workbench::Extensions::LogService);
    m_codeEditors = accessor.get(workbench::Extensions::CodeEditorService);
    m_debug = accessor.get(workbench::Extensions::DebugService);
    registerCommands();
    registerRibbon();
    m_registered = true;
}

ScriptDebugContribution::~ScriptDebugContribution() { unregister(); }

workbench::ICodeEditor *ScriptDebugContribution::activeEditor() const
{
    // 对位 VSCode ToggleBreakpointAction.run：getFocusedCodeEditor() || getActiveCodeEditor()。
    if (!m_codeEditors)
        return nullptr;
    return m_codeEditors->getFocusedCodeEditor() ? m_codeEditors->getFocusedCodeEditor()
                                                 : m_codeEditors->getActiveCodeEditor();
}

script::LuaEngine *ScriptDebugContribution::engineFor(workbench::ICodeEditor *editor)
{
    if (!editor || !m_commands)
        return nullptr;
    auto it = m_vms.find(editor);
    if (it != m_vms.end() && it->second)
        return it->second.get();
    // 每页签一个 VM：脚本全局状态在多次运行间共享，符合 VSCode debug console 语义。
    auto vm = std::make_unique<script::LuaEngine>(*m_commands);
    vm->setOutputSink([this](const QString &text) { echo(text); });
    script::LuaEngine *raw = vm.get();
    m_vms.emplace(editor, std::move(vm));
    return raw;
}

void ScriptDebugContribution::echo(const QString &text, const QString &level)
{
    if (m_log)
        m_log->append(level, QStringLiteral("脚本"), text);
}

void ScriptDebugContribution::runCurrent(bool debug)
{
    workbench::ICodeEditor *editor = activeEditor();
    script::LuaEngine *engine = engineFor(editor);
    if (!editor || !engine)
    {
        echo(QStringLiteral("没有聚焦的脚本编辑器"), QStringLiteral("warn"));
        return;
    }
    // 对位 VSCode：源码取 ICodeEditor.getModel().getValue()，断点取 IDebugService/DebugModel。
    const QByteArray source = editor->modelValue();
    const QString uri = editor->modelUri();
    const QString name = uri.section(QLatin1Char('/'), -1);
    QSet<int> bps;
    if (m_debug)
        for (const auto &bp : m_debug->getModel().getBreakpoints({uri}))
            bps.insert(bp.lineNumber);
    if (!debug)
    {
        const auto r = engine->runString(source, QStringLiteral("@%1").arg(name));
        if (!r)
            echo(QStringLiteral("运行失败: %1").arg(r.error().message), QStringLiteral("error"));
        return;
    }

    // 调试模式：对位 VSCode debugService.startDebugging（debug.ts:1337）——命令层进入真实
    // 会话，DebugService 状态机 Initializing→Running 反映本次调试生命周期，不再是无调用点死壳。
    if (m_debug && !m_debug->startDebugging(name))
    {
        echo(QStringLiteral("已有调试会话在运行"), QStringLiteral("warn"));
        return;
    }
    // 暂停时上报行/局部变量/调用栈进调试控制台（DebugPause 全量快照），
    // 暂停行经 DebugModel 广播给编辑器画 current-line decoration；控制命令作用于 m_pausedEngine。
    m_pausedEngine = engine;
    const auto r = engine->runStringDebug(
        source, QStringLiteral("@%1").arg(name), bps,
        [this, uri, name](const script::LuaEngine::DebugPause &pause) {
            // 对位基准 debug.ts:217 State.Stopped：命中断点/单步暂停 → Running→Stopped，
            // 让 State::Stopped 由真实 Lua 暂停驱动（不再只是枚举里的死值）。
            if (m_debug)
                m_debug->setPaused(true);
            echo(QStringLiteral("暂停 @ %1:%2（%3）").arg(name).arg(pause.line).arg(pause.reason),
                 QStringLiteral("debug"));
            // 局部变量：对位 VSCode 调试控制台变量视图（逐行 key = value）。
            for (auto it = pause.locals.constBegin(); it != pause.locals.constEnd(); ++it)
                echo(QStringLiteral("  %1 = %2").arg(it.key(), it.value().toString()), QStringLiteral("debug"));
            // 调用栈：对位 VSCode Call Stack 视图（0 层在首）。
            for (int i = 0; i < pause.stack.size(); ++i)
                echo(QStringLiteral("  #%1 %2").arg(i).arg(pause.stack.at(i)), QStringLiteral("debug"));
            if (m_debug)
                m_debug->getModel().setDebugLine(uri, pause.line);
        },
        bps.isEmpty());
    if (m_debug)
    {
        m_debug->getModel().setDebugLine(uri, 0);
        m_debug->stopSession(); // 对位 debug.ts:194 stopSession：真实调试结束。
    }
    m_pausedEngine = nullptr;
    if (!r)
        echo(QStringLiteral("调试失败: %1").arg(r.error().message), QStringLiteral("error"));
}

void ScriptDebugContribution::toggleBreakpoint()
{
    // 对位 VSCode ToggleBreakpointAction.run()：取聚焦编辑器 selectedLines 逐行增删断点。
    workbench::ICodeEditor *editor = activeEditor();
    if (!editor || !m_debug || !m_debug->canSetBreakpointsIn(editor->hasModel()))
        return;
    using namespace nextpilot::plotscope::workbench;
    const QString uri = editor->modelUri();
    DebugModel &model = m_debug->getModel();
    for (int line : editor->selectedLines())
    {
        const auto existing = model.getBreakpoints({uri, line});
        if (!existing.isEmpty())
        {
            for (const Breakpoint &bp : existing)
                m_debug->removeBreakpoints(bp.id);
        }
        else
        {
            m_debug->addBreakpoints(uri, {line});
        }
    }
}

void ScriptDebugContribution::registerCommands()
{
    using namespace nextpilot::plotscope;
    auto reg = [this](const char *id, std::function<void()> fn) {
        auto token = commands::commandsRegistry().registerCommand(
            QString::fromLatin1(id),
            [fn = std::move(fn)](const instantiation::ServicesAccessor &, const QVariantMap &) {
                fn();
                return QVariant(true);
            });
        if (token)
            m_disposables.append(std::move(token));
    };

    // VSCode debugCommands.ts:764-789：
    //   debug.start = F5，带断点调试；debug.run = Ctrl+F5，noDebug（普通运行）。
    // 本仓无 launch 配置，直接以 runCurrent(debug) 对齐两命令语义，不用 alias。
    reg(kDebugStart, [this]() { runCurrent(true); });
    reg(kDebugRun, [this]() { runCurrent(false); });
    reg(kToggleBreakpoint, [this]() { toggleBreakpoint(); });

    // 继续 / 单步（越过 / 进入 / 跳出）/ 停止：作用于当前暂停的 VM，不依赖焦点。
    // 各控制命令恢复运行：对位基准 State.Stopped→Running；随后若再命中断点，
    // PauseCallback 会再次 setPaused(true) 回到 Stopped。
    reg(kDebugContinue, [this]() {
        if (m_pausedEngine && m_pausedEngine->debugPaused())
        {
            if (m_debug)
                m_debug->setPaused(false);
            m_pausedEngine->debugContinue();
        }
    });
    reg(kDebugStepOver, [this]() {
        if (m_pausedEngine && m_pausedEngine->debugPaused())
        {
            if (m_debug)
                m_debug->setPaused(false);
            m_pausedEngine->debugStepOver();
        }
    });
    reg(kDebugStepInto, [this]() {
        if (m_pausedEngine && m_pausedEngine->debugPaused())
        {
            if (m_debug)
                m_debug->setPaused(false);
            m_pausedEngine->debugStepIn();
        }
    });
    reg(kDebugStepOut, [this]() {
        if (m_pausedEngine && m_pausedEngine->debugPaused())
        {
            if (m_debug)
                m_debug->setPaused(false);
            m_pausedEngine->debugStepOut();
        }
    });
    reg(kDebugStop, [this]() {
        if (m_pausedEngine && m_pausedEngine->debugPaused())
            m_pausedEngine->debugStop();
    });
}

void ScriptDebugContribution::registerRibbon()
{
    using namespace nextpilot::plotscope;
    auto &menus = workbench::menuRegistry();
    auto &commands = commands::commandsRegistry();
    const QString owner = QString::fromLatin1(kOwner);
    const QString page = QString::fromLatin1(kRibbonPage);

    menus.registerMenu(page, QStringLiteral("脚本"), 4, owner);
    menus.registerMenuGroup(page, QStringLiteral("ribbon.group.script.run"), QStringLiteral("运行"), 0, owner);

    struct Action
    {
        const char *id;
        const char *label;
        const char *icon;
        int order;
        bool large;
    };
    static const Action kActions[] = {
        {kDebugStart, "调试运行", "script_debug", 0, true},
        {kDebugRun, "运行", "play", 1, true},
        {kDebugContinue, "继续", "debug_continue", 2, false},
        {kDebugStepOver, "单步跳过", "debug_stepover", 3, false},
        {kDebugStepInto, "单步进入", "debug_stepinto", 4, false},
        {kDebugStepOut, "单步跳出", "debug_stepout", 5, false},
        {kDebugStop, "停止", "debug_stop", 6, false},
        {kToggleBreakpoint, "切换断点", "debug_breakpoint", 7, false},
    };
    for (const Action &a : kActions)
    {
        const QString id = QString::fromLatin1(a.id);
        commands::CommandPresentation meta;
        meta.id = id;
        meta.title = QString::fromUtf8(a.label);
        meta.category = QStringLiteral("脚本");
        meta.icon = QString::fromLatin1(a.icon);
        meta.provider = owner;
        meta.large = a.large;
        commands.addCommandPresentation(meta);
        auto item =
            menus.appendMenuItem(workbench::MenuId::menubar(page),
                                 workbench::RibbonMenuItem(id, QStringLiteral("ribbon.group.script.run"), QString(),
                                                           QVariant(), a.order, owner, QString::fromUtf8(a.label),
                                                           QString::fromLatin1(a.icon), id, false, a.large, QString()));
        if (item)
            m_disposables.append(std::move(item));
    }
}

void ScriptDebugContribution::unregister()
{
    if (!m_registered)
        return;
    for (auto &d : m_disposables)
        if (d)
            d->dispose();
    m_disposables.clear();
    commands::commandsRegistry().removeCommandPresentations(QString::fromLatin1(kOwner));
    workbench::menuRegistry().removeMenuMetadata(QString::fromLatin1(kOwner));
    m_vms.clear();
    m_pausedEngine = nullptr;
    m_registered = false;
}

} // namespace nextpilot::plotscope::contrib::scripting

namespace {

// 静态自注册 TU：对位 VSCode 模块副作用导入。构造函数 noexcept + factory 用
// make_unique(...).release()——满足 LLVM 23 bugprone-throwing-static-initialization
// 与 bugprone-unhandled-exception-at-new（见 PlotEditorContribution.cpp）。
struct ScriptDebugContributionRegistrar
{
    ScriptDebugContributionRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.scriptDebug"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<contrib::scripting::ScriptDebugContribution>(a).release();
            },
            workbench::WorkbenchPhase::BlockStartup);
    }
};
[[maybe_unused]] const ScriptDebugContributionRegistrar g_scriptDebugContributionRegistered;

} // namespace
