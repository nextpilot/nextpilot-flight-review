// Lua 脚本调试贡献验收（doctest，全部按 VSCode 1:1 机制）。
// 覆盖：
//   1. VSCode 原生 debug 命令 id 由 ScriptDebugContribution 注册并可撤销（逐字对齐 debugCommands.ts）；
//   2. Ribbon 呈现/菜单项按 owner 登记撤销（对位 contributes.commands/menus）；
//   3. Scintilla 编辑器实现 ICodeEditor 接缝（getModel/getPosition/getSelections 子集，1 基）；
//   4. 断点状态归 DebugModel：ICodeEditor selectedLines → addBreakpoints/removeBreakpoints/getBreakpoints；
//   5. toggleBreakpoint 命令对位 VSCode ToggleBreakpointAction.run（逐行增删，经 ICodeEditorService 取编辑器）。
// 命令 id 与接口均对位基准公开契约，测试只经公开 API 断言。

#include "doctest/doctest.h"

#include "ScriptDebugContribution.h"
#include "ScintillaEditorWidget.h"
#include "platform/actions/common/actions.h"
#include "platform/commands/common/commands.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/log/common/logService.h"
#include "workbench/contrib/debug/common/debugModel.h"
#include "workbench/contrib/debug/browser/breakpointEditorContribution.h"
#include "editor/browser/editorBrowser.h"

#include <QApplication>
#include <QFile>
#include <QTemporaryDir>

#include <memory>

namespace {

using namespace nextpilot::plotscope;
using nextpilot::plotscope::instantiation::InstantiationService;
using nextpilot::plotscope::instantiation::ServiceCollection;

class FakeCommandService final : public commands::ICommandService
{
public:
    QVariant executeCommand(const QString &id, const QVariantMap &args) override
    {
        if (id == QStringLiteral("test.echo"))
            return QVariant(args);
        return QVariant();
    }
};

// 测试用 IDebugService：持有真实 DebugModel（断点状态唯一源），对位 DebugService 的断点入口。
class FakeDebugService final : public workbench::IDebugService
{
public:
    workbench::State state() const override { return workbench::State::Inactive; }
    workbench::DebugModel &getModel() override { return m_model; }
    const workbench::DebugModel &getModel() const override { return m_model; }
    QVector<workbench::Breakpoint> addBreakpoints(const QString &uri, const QVector<int> &lines) override
    {
        return m_model.addBreakpoints(uri, lines);
    }
    void removeBreakpoints(const QString &id) override { m_model.removeBreakpoints(id); }
    bool canSetBreakpointsIn(bool hasModel) const override { return m_model.canSetBreakpointsIn(hasModel); }
    // 对位 IDebugService.startDebugging/stopSession：测试用状态跟踪（反映真实会话生命周期）。
    bool startDebugging(const QString &name) override
    {
        if (m_sessionActive)
            return false;
        m_sessionActive = true;
        m_sessionName = name;
        return true;
    }
    void stopSession() override { m_sessionActive = false; }
    void setPaused(bool paused) override { m_paused = paused; }
    bool sessionActive() const { return m_sessionActive; }
    bool paused() const { return m_paused; }

private:
    workbench::DebugModel m_model;
    bool m_sessionActive = false;
    bool m_paused = false;
    QString m_sessionName;
};

// 测试用 ICodeEditorService：注入一个当前编辑器（对位 getFocusedCodeEditor/getActiveCodeEditor）。
class FakeCodeEditorService final : public workbench::ICodeEditorService
{
public:
    explicit FakeCodeEditorService(workbench::ICodeEditor *editor) : m_editor(editor) {}
    workbench::ICodeEditor *getFocusedCodeEditor() const override { return m_editor; }
    workbench::ICodeEditor *getActiveCodeEditor() const override { return m_editor; }

private:
    workbench::ICodeEditor *m_editor = nullptr;
};

const char *const kDebugCommandIds[] = {
    "workbench.action.debug.start",    "workbench.action.debug.run",           "workbench.action.debug.continue",
    "workbench.action.debug.stepOver", "workbench.action.debug.stepInto",      "workbench.action.debug.stepOut",
    "workbench.action.debug.stop",     "editor.debug.action.toggleBreakpoint",
};

} // namespace

TEST_CASE("script_debug: VSCode debug 命令与 Ribbon 由 contribution 注册并可撤销")
{
    FakeCommandService fake;
    log::LogService log;
    FakeDebugService debug;
    FakeCodeEditorService codeEditors(nullptr);
    auto collection = std::make_shared<ServiceCollection>();
    commands::ICommandService *commandService = &fake;
    collection->set(workbench::Extensions::CommandService, commandService);
    collection->set(workbench::Extensions::LogService, &log);
    collection->set(workbench::Extensions::DebugService, static_cast<workbench::IDebugService *>(&debug));
    collection->set(workbench::Extensions::CodeEditorService,
                    static_cast<workbench::ICodeEditorService *>(&codeEditors));
    InstantiationService services(collection);

    QHash<QString, bool> before;
    for (const char *id : kDebugCommandIds)
        before[QString::fromLatin1(id)] = commands::commandsRegistry().hasHandler(QString::fromLatin1(id));

    {
        contrib::scripting::ScriptDebugContribution contribution(services.accessor());
        for (const char *id : kDebugCommandIds)
        {
            const QString qid = QString::fromLatin1(id);
            CHECK(commands::commandsRegistry().hasHandler(qid));
            const auto *meta = commands::commandsRegistry().getCommandPresentation(qid);
            CHECK(meta != nullptr);
            CHECK(meta->provider == QStringLiteral("core.scriptDebug"));
        }
        const auto items =
            workbench::menuRegistry().getMenuItems(workbench::MenuId::menubar(QStringLiteral("ribbon.page.script")));
        CHECK(!items.isEmpty());
    }

    for (const char *id : kDebugCommandIds)
    {
        const QString qid = QString::fromLatin1(id);
        CHECK(commands::commandsRegistry().hasHandler(qid) == before[qid]);
    }
}

TEST_CASE("script_debug: Scintilla 实现 ICodeEditor 接缝 + DebugModel 断点状态（1 基）")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "ps_test_script_debug";
    static char *argv[] = {arg0, nullptr};
    // 堆分配且不析构：避开 exit() 阶段 QApplication 与 Qt 全局 pointing device 的双重析构。
    static QApplication *app = new QApplication(argc, argv);

    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = dir.path() + QStringLiteral("/debug.lua");
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly));
        CHECK(f.write("local a = 1\nlocal b = 2\nprint(a + b)\n") > 0);
    }
    workbench::IResourceEditorInput ref{path, QStringLiteral("text/x-lua"), QStringLiteral("debug.lua")};
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref);

    // ICodeEditor 接缝：getModel().uri / getValue / getPosition().lineNumber / getSelections()。
    auto *code = qobject_cast<workbench::ICodeEditor *>(&editor);
    REQUIRE(code != nullptr);
    CHECK(code->hasModel());
    CHECK(code->modelUri() == path);
    CHECK(code->modelValue().contains("local a = 1"));
    editor.send(SCI_GOTOPOS, 24); // 第 3 行起点
    CHECK(code->currentLine() == 3);
    CHECK(code->selectedLines() == QList<int>{3});

    // 断点状态归 DebugModel（对位 VSCode）：addBreakpoints/getBreakpoints/removeBreakpoints。
    FakeDebugService debug;
    using namespace nextpilot::plotscope::workbench;
    const auto added = debug.addBreakpoints(code->modelUri(), {2, 3});
    CHECK(added.size() == 2);
    CHECK(debug.getModel().getBreakpoints({code->modelUri(), 2}).size() == 1);
    CHECK(debug.getModel().getBreakpoints({code->modelUri(), 3}).size() == 1);
    // 幂等：同 uri+行号重复 add 不新增。
    debug.addBreakpoints(code->modelUri(), {2});
    CHECK(debug.getModel().getBreakpoints({code->modelUri()}).size() == 2);
    // 按 id 删除。
    debug.removeBreakpoints(added[0].id);
    CHECK(debug.getModel().getBreakpoints({code->modelUri(), 2}).isEmpty());

    // widget 监听 DebugModel 变更画断点 decoration：注入后 refreshBreakpoints 触发（不抛错）。
    // 断点 decoration 归 debug 区的编辑器贡献：按 id 取实例后注入 IDebugService
    // （对位 debug.contribution 的注册与 BreakpointEditorContribution.attach）。
    if (auto *breakpoints = dynamic_cast<workbench::BreakpointEditorContribution *>(
            editor.getContribution(QString::fromUtf8(workbench::BREAKPOINT_EDITOR_CONTRIBUTION_ID))))
        breakpoints->attach(&debug);
    // 当前暂停行状态归 DebugModel（对位 current-line decoration）。
    debug.getModel().setDebugLine(code->modelUri(), 3);
    CHECK(debug.getModel().debugLine(code->modelUri()) == 3);
    debug.getModel().setDebugLine(code->modelUri(), 0);
    CHECK(debug.getModel().debugLine(code->modelUri()) == 0);
}

TEST_CASE("script_debug: toggleBreakpoint 命令对位 VSCode ToggleBreakpointAction.run")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static int argc = 1;
    static char arg0[] = "ps_test_script_debug2";
    static char *argv[] = {arg0, nullptr};
    // 堆分配且不析构：避开 exit() 阶段 QApplication 与 Qt 全局 pointing device 的双重析构。
    static QApplication *app2 = new QApplication(argc, argv);

    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.path() + QStringLiteral("/bp.lua");
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write("local a = 1\nlocal b = 2\n");
    }
    workbench::IResourceEditorInput ref{path, QStringLiteral("text/x-lua"), QStringLiteral("bp.lua")};
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref);
    editor.send(SCI_GOTOPOS, 12); // 第 2 行起点
    auto *code = qobject_cast<workbench::ICodeEditor *>(&editor);
    REQUIRE(code != nullptr);
    CHECK(code->currentLine() == 2);

    FakeCommandService fake;
    log::LogService log;
    FakeDebugService debug;
    FakeCodeEditorService codeEditors(code);
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(workbench::Extensions::CommandService, static_cast<commands::ICommandService *>(&fake));
    collection->set(workbench::Extensions::LogService, &log);
    collection->set(workbench::Extensions::DebugService, static_cast<workbench::IDebugService *>(&debug));
    collection->set(workbench::Extensions::CodeEditorService,
                    static_cast<workbench::ICodeEditorService *>(&codeEditors));
    InstantiationService services(collection);
    // 断点 decoration 归 debug 区的编辑器贡献：按 id 取实例后注入 IDebugService
    // （对位 debug.contribution 的注册与 BreakpointEditorContribution.attach）。
    if (auto *breakpoints = dynamic_cast<workbench::BreakpointEditorContribution *>(
            editor.getContribution(QString::fromUtf8(workbench::BREAKPOINT_EDITOR_CONTRIBUTION_ID))))
        breakpoints->attach(&debug);

    {
        contrib::scripting::ScriptDebugContribution contribution(services.accessor());
        const QString id = QStringLiteral("editor.debug.action.toggleBreakpoint");
        auto cmd = commands::commandsRegistry().getCommand(id);
        // 显式检查（clang-tidy bugprone-unchecked-optional-access 不识别 doctest 的 REQUIRE）。
        if (!cmd.has_value())
        {
            FAIL("toggleBreakpoint 命令未注册");
            return;
        }

        // 执行：当前行（2）应加入断点。
        cmd->handler(services.accessor(), {});
        CHECK(debug.getModel().getBreakpoints({path, 2}).size() == 1);
        // 再执行：同行断点被删除（对位基准 toggle 语义）。
        cmd->handler(services.accessor(), {});
        CHECK(debug.getModel().getBreakpoints({path, 2}).isEmpty());
    }
}
