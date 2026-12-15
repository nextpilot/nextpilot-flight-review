// ps_command 验收：when 语法白名单 / 编译缓存 / 三层作用域 / 键位冲突。
//
// 对应契约 IKXGYH 的验收基线 13：
//   · 白名单语法（! / in / not in / =~ / <）各一条用例
//   · 同一 when 串启动期只解析 1 次（执行 100 次计数不变）
//   · 三层作用域：View 层键覆盖 Shell 层同名键

#include "workbench/services/commands/common/commandService.h"
#include "platform/commands/common/commands.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/keybinding/common/keybindingsRegistry.h"
#include "platform/contextkey/common/contextkey.h"

#include <QString>
#include <QVariant>

#include <cstdio>
#include <memory>

#include "doctest_compat.h"

using namespace nextpilot::plotscope::commands;

static ContextKeyService makeContext()
{
    ContextKeyService ctx;
    ctx.set(ContextKeyScope::Global, QStringLiteral("selection.kind"), QStringLiteral("series"));
    ctx.set(ContextKeyScope::Global, QStringLiteral("document.kind"), QStringLiteral("figure"));
    ctx.set(ContextKeyScope::Global, QStringLiteral("dataset.count"), 3);
    ctx.set(ContextKeyScope::Global, QStringLiteral("region.active"), QStringLiteral("editor"));
    ctx.set(ContextKeyScope::Global, QStringLiteral("busy"), false);
    ctx.set(ContextKeyScope::Panel, QStringLiteral("view.active"), QStringLiteral("plot.canvas"));
    return ctx;
}

static bool evalWith(const QString &source, const ContextKeyService &ctx)
{
    QString error;
    return ContextKeyExpr::compile(source, &error).evaluate(ctx);
}

static void testGrammar()
{
    const ContextKeyService ctx = makeContext();

    // 原有能力
    CHECK(evalWith(QStringLiteral("selection.kind == \"series\""), ctx));
    CHECK(!evalWith(QStringLiteral("selection.kind != \"series\""), ctx));
    CHECK(evalWith(QStringLiteral("selection.kind == \"series\" && document.kind == \"figure\""), ctx));
    CHECK(evalWith(QStringLiteral("selection.kind == \"axes\" || region.active == \"editor\""), ctx));
    CHECK(evalWith(QStringLiteral("(selection.kind == \"axes\" || region.active == \"editor\")"), ctx));

    // ! 绑定最紧
    CHECK(evalWith(QStringLiteral("!busy"), ctx));
    CHECK(!evalWith(QStringLiteral("!selection.kind == \"series\""), ctx));
    CHECK(evalWith(QStringLiteral("!(selection.kind == \"series\") || true"), ctx));

    // in / not in
    CHECK(evalWith(QStringLiteral("selection.kind in (\"series\", \"axes\")"), ctx));
    CHECK(!evalWith(QStringLiteral("selection.kind in (\"axes\", \"table\")"), ctx));
    CHECK(evalWith(QStringLiteral("selection.kind not in (\"axes\", \"table\")"), ctx));

    // 数值比较：< <= > >= 各至少一条
    CHECK(evalWith(QStringLiteral("dataset.count > 1"), ctx));
    CHECK(evalWith(QStringLiteral("dataset.count >= 3"), ctx));
    CHECK(!evalWith(QStringLiteral("dataset.count < 2"), ctx));
    CHECK(evalWith(QStringLiteral("dataset.count <= 3"), ctx));
    CHECK(!evalWith(QStringLiteral("dataset.count <= 2"), ctx));

    // 正则
    CHECK(evalWith(QStringLiteral("selection.kind =~ \"ser.*\""), ctx));
    CHECK(!evalWith(QStringLiteral("selection.kind =~ \"axes.*\""), ctx));
    CHECK(evalWith(QStringLiteral("selection.kind not =~ \"axes.*\""), ctx));

    // 未定义键求值为假（不报错）
    CHECK(!evalWith(QStringLiteral("no.such.key"), ctx));
    CHECK(!evalWith(QStringLiteral("no.such.key == \"x\""), ctx));

    // 解析失败折成恒假 + 带 error
    QString error;
    const ContextKeyExpr broken = ContextKeyExpr::compile(QStringLiteral("selection.kind =="), &error);
    CHECK(!broken.isValid());
    CHECK(!error.isEmpty());
    CHECK(!broken.evaluate(ctx));

    // 空表达式恒真
    const ContextKeyExpr empty = ContextKeyExpr::compile(QString());
    CHECK(empty.isEmpty());
    CHECK(empty.evaluate(ctx));
}

static void testScopeOverride()
{
    ContextKeyService ctx = makeContext();
    ctx.set(ContextKeyScope::View, QStringLiteral("region.active"), QStringLiteral("panel"));
    CHECK(ctx.getValue(QStringLiteral("region.active")).toString() == QStringLiteral("panel"));
    ctx.clear(ContextKeyScope::View);
    CHECK(ctx.getValue(QStringLiteral("region.active")).toString() == QStringLiteral("editor"));

    // 内层覆盖后 when 结论随之改变
    CHECK(evalWith(QStringLiteral("region.active == \"editor\""), ctx));
    ctx.set(ContextKeyScope::View, QStringLiteral("region.active"), QStringLiteral("panel"));
    CHECK(!evalWith(QStringLiteral("region.active == \"editor\""), ctx));
}

static void testThreeLayerScope()
{
    // 三层作用域（shell / panel / view）：同名键内层覆盖外层，
    // 求值从最内层 View 往外查，先命中者胜；清空内层后逐级回退。
    ContextKeyService ctx;
    ctx.set(ContextKeyScope::Global, QStringLiteral("sel"), QStringLiteral("shell"));
    ctx.set(ContextKeyScope::Panel, QStringLiteral("sel"), QStringLiteral("panel"));
    ctx.set(ContextKeyScope::View, QStringLiteral("sel"), QStringLiteral("view"));

    // View 覆盖 Panel、Panel 覆盖 Shell。
    CHECK(ctx.getValue(QStringLiteral("sel")).toString() == QStringLiteral("view"));
    CHECK(evalWith(QStringLiteral("sel == \"view\""), ctx));
    CHECK(!evalWith(QStringLiteral("sel == \"panel\""), ctx));
    CHECK(!evalWith(QStringLiteral("sel == \"shell\""), ctx));

    // 清空 View → 回退到 Panel。
    ctx.clear(ContextKeyScope::View);
    CHECK(ctx.getValue(QStringLiteral("sel")).toString() == QStringLiteral("panel"));
    CHECK(evalWith(QStringLiteral("sel == \"panel\""), ctx));

    // 再清空 Panel → 回退到 Shell。
    ctx.clear(ContextKeyScope::Panel);
    CHECK(ctx.getValue(QStringLiteral("sel")).toString() == QStringLiteral("shell"));
    CHECK(evalWith(QStringLiteral("sel == \"shell\""), ctx));
}

static void testOverlay()
{
    // createOverlay（对位 IContextKeyService.createOverlay）：叠加键压过底座，
    // 未叠加的键回落到宿主；overlay 不写进宿主，也不改宿主快照。
    ContextKeyService base = makeContext();
    const QHash<QString, QVariant> overlay{{QStringLiteral("item.kind"), QStringLiteral("series")},
                                           {QStringLiteral("region.active"), QStringLiteral("panel")}};
    const ContextKeyService scoped = base.createOverlay(overlay);

    CHECK(scoped.getValue(QStringLiteral("item.kind")).toString() == QStringLiteral("series"));
    CHECK(scoped.getValue(QStringLiteral("region.active")).toString() == QStringLiteral("panel"));
    // 底座未定义 item.kind；未叠加的 selection.kind 仍从底座读到。
    CHECK(!base.contains(QStringLiteral("item.kind")));
    CHECK(scoped.getValue(QStringLiteral("selection.kind")).toString() == QStringLiteral("series"));
    CHECK(evalWith(QStringLiteral("item.kind == \"series\""), scoped));
    CHECK(!evalWith(QStringLiteral("item.kind == \"series\""), base));

    // 叠加只对本次求值可见：宿主取值不变。
    CHECK(base.getValue(QStringLiteral("region.active")).toString() == QStringLiteral("editor"));
}

static void testCache()
{
    CommandsRegistry registry;
    int hits = 0;
    // when 求值归 ContextKeyService（对位基准 IContextKeyService），进程级单例；
    // 测试前清空上下文与缓存，保证计数从 0 起、与其他用例隔离。
    auto &keys = nextpilot::plotscope::commands::contextKeyService();
    keys.clearAll();

    const QString when = QStringLiteral("selection.kind == \"series\" && dataset.count > 0");
    // 同一 when 串连续取 5 次：只应解析一次。
    for (int i = 0; i < 5; ++i)
    {
        const QString id = QStringLiteral("plot.cursor.%1").arg(i);
        (void)registry.registerCommand(id, [&hits](const QVariantMap &) {
            ++hits;
            return QVariant(true);
        });
        CHECK(registry.getCommand(id).has_value()); // registerCommand 注册后 getCommand 可见
        QString error;
        CHECK(keys.whenExpr(when, &error).isValid());
        CHECK(error.isEmpty());
    }
    CHECK(keys.whenParseCount() == 1);
    CHECK(keys.whenCacheSize() == 1);

    keys.set(ContextKeyScope::Global, QStringLiteral("selection.kind"), QStringLiteral("series"));
    keys.set(ContextKeyScope::Global, QStringLiteral("dataset.count"), 3);
    CHECK(keys.whenExpr(when).evaluate(keys));

    const quint64 before = keys.whenParseCount();
    for (int i = 0; i < 100; ++i)
        CHECK(registry.execute(QStringLiteral("plot.cursor.0")));
    CHECK(hits == 100);
    CHECK(keys.whenParseCount() == before); // 执行不再解析

    // 上下文变化即生效，不需要重新解析
    keys.set(ContextKeyScope::View, QStringLiteral("selection.kind"), QStringLiteral("axes"));
    CHECK(!keys.whenExpr(when).evaluate(keys));
    CHECK(keys.whenParseCount() == before);

    // 不同串各解析一次
    QString error;
    CHECK(keys.whenExpr(QStringLiteral("document.kind == \"script\""), &error).isValid());
    CHECK(keys.whenParseCount() == before + 1);

    // 诊断可追溯性：非法 when 串缓存命中时 error 仍须回填，且只解析一次。
    const QString broken = QStringLiteral("selection.kind ==");
    QString firstError;
    const ContextKeyExpr bad1 = keys.whenExpr(broken, &firstError);
    CHECK(!bad1.isValid());
    CHECK(!firstError.isEmpty());
    const quint64 brokenParsed = keys.whenParseCount();
    QString secondError;
    const ContextKeyExpr bad2 = keys.whenExpr(broken, &secondError);
    CHECK(!bad2.isValid());
    CHECK(secondError == firstError); // 命中缓存仍拿到同一份诊断
    CHECK(!secondError.isEmpty());
    CHECK(keys.whenParseCount() == brokenParsed); // 未重复解析
}

static void testKeybindings()
{
    KeybindingsRegistry bindings;
    (void)bindings.registerKeybindingRule(QStringLiteral("file.save"), QStringLiteral("Ctrl+S"));
    (void)bindings.registerKeybindingRule(QStringLiteral("file.export"), QStringLiteral("Ctrl+S")); // 故意冲突
    (void)bindings.registerKeybindingRule(QStringLiteral("view.palette"), QStringLiteral("Ctrl+K, Ctrl+P"));
    (void)bindings.registerKeybindingRule(QStringLiteral("workbench.action.nextEditor"), QStringLiteral("Ctrl+Tab"),
                                          QStringLiteral("!editor.multiTab"));

    CHECK(bindings.sequenceFor(QStringLiteral("file.save")) == QStringLiteral("Ctrl+S"));

    // 冲突检测：改键之前两条命令抢同一个序列。
    {
        const QList<KeybindingConflict> conflicts = bindings.conflicts();
        CHECK(conflicts.size() == 1);
        if (!conflicts.isEmpty())
        {
            CHECK(conflicts.front().sequence == QStringLiteral("Ctrl+S"));
            CHECK(conflicts.front().commandIds.size() == 2);
        }
    }

    // 覆盖后冲突消失，来源是用户覆盖而非默认。
    CHECK(bindings.setOverride(QStringLiteral("file.save"), QStringLiteral("Ctrl+Shift+S")));
    CHECK(bindings.sequenceFor(QStringLiteral("file.save")) == QStringLiteral("Ctrl+Shift+S"));
    CHECK(bindings.conflicts().isEmpty());

    CHECK(KeybindingsRegistry::isChord(bindings.sequenceFor(QStringLiteral("view.palette"))));
    CHECK(KeybindingsRegistry::chordSteps(QStringLiteral("Ctrl+K, Ctrl+P")).size() == 2);
    CHECK(KeybindingsRegistry::normalize(QStringLiteral("ctrl+s")) == QStringLiteral("Ctrl+S"));
    // 逗号既是和弦分隔符又是键名：Ctrl+, 必须归一化成一段（基准 openSettings 的默认键位），
    // 不能被当成「Ctrl+ 与空段」的和弦而整条丢弃。
    CHECK(!KeybindingsRegistry::normalize(QStringLiteral("Ctrl+,")).isEmpty());
    CHECK(!KeybindingsRegistry::isChord(QStringLiteral("Ctrl+,")));
    CHECK(KeybindingsRegistry::chordSteps(QStringLiteral("Ctrl+,")).size() == 1);

    // when 与键位同生命周期：有则随 default 存，清空键位时一并清掉。
    CHECK(bindings.whenFor(QStringLiteral("workbench.action.nextEditor")) == QStringLiteral("!editor.multiTab"));
    CHECK(bindings.whenFor(QStringLiteral("file.save")).isEmpty());
    (void)bindings.registerKeybindingRule(QStringLiteral("workbench.action.nextEditor"), QString());
    CHECK(bindings.whenFor(QStringLiteral("workbench.action.nextEditor")).isEmpty());
}

// A3+A4 契约（对位 commands.ts:33-65）：ICommand 合一 / ICommandMetadata 参数校验 /
// registerCommand 返回 IDisposable / 后注册优先 / onDidRegisterCommand / getCommand /
// getCommands / registerCommandAlias。
static void testCommandRegistryContract()
{
    CommandsRegistry registry;

    // registerCommand(id, handler) 返回 disposable；getCommand 可见（对位 commands.ts:60,63）。
    (void)registry.registerCommand(QStringLiteral("workbench.action.openSettings"),
                                   [](const QVariantMap &) { return QVariant(true); });
    auto cmd = registry.getCommand(QStringLiteral("workbench.action.openSettings"));
    CHECK(cmd.has_value());
    CHECK(cmd->id == QStringLiteral("workbench.action.openSettings"));
    CHECK(!registry.getCommand(QStringLiteral("not.registered")).has_value());

    // getCommands()（对位 commands.ts:64）：id → ICommand 映射。
    const ICommandsMap all = registry.getCommands();
    CHECK(all.size() == 1);
    CHECK(all.contains(QStringLiteral("workbench.action.openSettings")));

    // registerCommand(ICommand)（对位 commands.ts:61）+ metadata 参数校验元数据（A3）。
    auto metadata = std::make_shared<ICommandMetadata>();
    metadata->description = QStringLiteral("打开设置");
    ICommandArgument arg;
    arg.name = QStringLiteral("section");
    arg.constraint = QStringLiteral("string");
    metadata->args.append(arg);
    metadata->returns = QStringLiteral("bool");
    ICommand rich;
    rich.id = QStringLiteral("settings.open");
    rich.metadata = metadata;
    rich.handler = [](const nextpilot::plotscope::instantiation::ServicesAccessor &, const QVariantMap &) {
        return QVariant(true);
    };
    (void)registry.registerCommand(rich);
    CHECK(registry.getCommand(QStringLiteral("settings.open"))->metadata->description == QStringLiteral("打开设置"));
    // 参数校验：string 约束遇到 number 抛异常 → executeById 返回 invalid QVariant。
    QString err;
    CHECK(!registry.executeById(QStringLiteral("settings.open"), {{QStringLiteral("section"), 123}}, &err).isValid());
    CHECK(
        registry.executeById(QStringLiteral("settings.open"), {{QStringLiteral("section"), QStringLiteral("x")}}, &err)
            .isValid());

    // 后注册优先（对位 commands.ts:109 unshift）+ disposable 只撤销本次注册（对位 commands.ts:111-117）。
    (void)registry.registerCommand(QStringLiteral("dup.id"), [](const QVariantMap &) { return QVariant(1); });
    auto second = registry.registerCommand(QStringLiteral("dup.id"), [](const QVariantMap &) { return QVariant(2); });
    CHECK(registry.executeById(QStringLiteral("dup.id"), {}, nullptr).toInt() == 2); // 最近注册优先
    second->dispose();
    CHECK(registry.executeById(QStringLiteral("dup.id"), {}, nullptr).toInt() == 1); // 撤销后回落到前一个
    second->dispose();                                                               // 幂等

    // onDidRegisterCommand（对位 commands.ts:59,71-72）：注册 fire(id)，dispose 后不再 fire。
    int fired = 0;
    QString lastFired;
    auto listener = registry.onDidRegisterCommand([&](const QString &id) {
        ++fired;
        lastFired = id;
    });
    (void)registry.registerCommand(QStringLiteral("events.new"), [](const QVariantMap &) { return QVariant(); });
    CHECK(fired == 1);
    CHECK(lastFired == QStringLiteral("events.new"));
    listener->dispose();
    (void)registry.registerCommand(QStringLiteral("events.after"), [](const QVariantMap &) { return QVariant(); });
    CHECK(fired == 1);

    // registerCommandAlias（对位 commands.ts:62,125-127）：oldId 转发到 newId。
    (void)registry.registerCommand(QStringLiteral("alias.target"),
                                   [](const QVariantMap &) { return QVariant(QStringLiteral("target-result")); });
    (void)registry.registerCommandAlias(QStringLiteral("alias.source"), QStringLiteral("alias.target"));
    CHECK(registry.executeById(QStringLiteral("alias.source"), {}, nullptr).toString() ==
          QStringLiteral("target-result"));

    // 展示元数据（SARibbon 豁免）：与基准 ICommandMetadata（参数校验）分离，独立表。
    CommandPresentation open;
    open.id = QStringLiteral("workbench.action.openSettings");
    open.title = QStringLiteral("打开设置");
    open.category = QStringLiteral("首选项");
    open.provider = QStringLiteral("app.shell");
    CHECK(registry.addCommandPresentation(open));
    CHECK(registry.addCommandPresentation(open) == false); // 同 id 先到者为准
    CHECK(registry.getCommandPresentation(open.id) != nullptr);
    CHECK(registry.getCommandPresentation(open.id)->title == open.title);
    CHECK(registry.commandPresentations().size() == 1);

    CommandPresentation other;
    other.id = QStringLiteral("workbench.action.toggleLightDarkThemes");
    other.title = QStringLiteral("切换主题");
    other.provider = QStringLiteral("app.shell");
    CHECK(registry.addCommandPresentation(other));
    CHECK(registry.commandPresentations().size() == 2);
    CHECK(registry.removeCommandPresentations(QStringLiteral("app.shell")) == 2);
    CHECK(registry.commandPresentations().isEmpty());
    CHECK(registry.getCommandPresentation(open.id) == nullptr);
    CHECK(registry.hasHandler(open.id)); // 元数据撤销不碰 handler 表

    // 对位基准 ICommandService 只有 executeCommand：门面走同一张 handler 表。
    CommandService service(registry);
    const QVariant executed = service.executeCommand(open.id, {});
    CHECK(executed.isValid() && executed.toBool());
}

TEST_CASE("ps_command: when 语法 / 缓存 / 三层作用域 / 键位冲突 / 命令契约")
{
    testGrammar();
    testScopeOverride();
    testThreeLayerScope();
    testOverlay();
    testCache();
    testKeybindings();
    testCommandRegistryContract();
}
