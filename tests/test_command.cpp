// ps_command 验收：when 语法白名单 / 编译缓存 / 三层作用域 / 键位冲突。
//
// 对应契约 IKXGYH 的验收基线 13：
//   · 白名单语法（! / in / not in / =~ / <）各一条用例
//   · 同一 when 串启动期只解析 1 次（执行 100 次计数不变）
//   · 三层作用域：View 层键覆盖 Shell 层同名键

#include "platform/commands/common/CommandService.h"
#include "platform/commands/common/CommandsRegistry.h"
#include "contextkey/ContextKeyService.h"
#include "keybinding/KeybindingsRegistry.h"
#include "contextkey/ContextKeyExpr.h"

#include <QString>
#include <QVariant>

#include <cstdio>

using namespace nextpilot::plotscope::commands;

static int g_failed = 0;

#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);                                                \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (false)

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

    const QString when = QStringLiteral("selection.kind == \"series\" && dataset.count > 0");
    // 同一 when 串连续取 5 次：只应解析一次。
    for (int i = 0; i < 5; ++i)
    {
        const QString id = QStringLiteral("plot.cursor.%1").arg(i);
        CHECK(registry.registerCommand(id, [&hits](const QVariantMap &) {
            ++hits;
            return nextpilot::plotscope::foundation::Result<QVariant>(QVariant(true));
        }));
        QString error;
        CHECK(registry.whenExpr(when, &error).isValid());
        CHECK(error.isEmpty());
    }
    CHECK(registry.whenParseCount() == 1);
    CHECK(registry.whenCacheSize() == 1);

    registry.setContextValue(QStringLiteral("selection.kind"), QStringLiteral("series"));
    registry.setContextValue(QStringLiteral("dataset.count"), 3);
    CHECK(registry.whenExpr(when).evaluate(registry.contextKeyService()));

    const quint64 before = registry.whenParseCount();
    for (int i = 0; i < 100; ++i)
        CHECK(registry.execute(QStringLiteral("plot.cursor.0")));
    CHECK(hits == 100);
    CHECK(registry.whenParseCount() == before); // 执行不再解析

    // 上下文变化即生效，不需要重新解析
    registry.setContextValue(ContextKeyScope::View, QStringLiteral("selection.kind"), QStringLiteral("axes"));
    CHECK(!registry.whenExpr(when).evaluate(registry.contextKeyService()));
    CHECK(registry.whenParseCount() == before);

    // 不同串各解析一次
    QString error;
    CHECK(registry.whenExpr(QStringLiteral("document.kind == \"script\""), &error).isValid());
    CHECK(registry.whenParseCount() == before + 1);
}

static void testKeybindings()
{
    KeybindingsRegistry bindings;
    bindings.setDefault(QStringLiteral("file.save"), QStringLiteral("Ctrl+S"));
    bindings.setDefault(QStringLiteral("file.export"), QStringLiteral("Ctrl+S")); // 故意冲突
    bindings.setDefault(QStringLiteral("view.palette"), QStringLiteral("Ctrl+K, Ctrl+P"));
    bindings.setDefault(QStringLiteral("editor.next"), QStringLiteral("Ctrl+Tab"), QStringLiteral("!editor.multiTab"));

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

    // when 与键位同生命周期：有则随 default 存，清空键位时一并清掉。
    CHECK(bindings.whenFor(QStringLiteral("editor.next")) == QStringLiteral("!editor.multiTab"));
    CHECK(bindings.whenFor(QStringLiteral("file.save")).isEmpty());
    bindings.setDefault(QStringLiteral("editor.next"), QString());
    CHECK(bindings.whenFor(QStringLiteral("editor.next")).isEmpty());
}

static void testCommandMetadata()
{
    CommandsRegistry registry;
    CHECK(registry.registerCommand(QStringLiteral("workbench.action.openSettings"), [](const QVariantMap &) {
        return nextpilot::plotscope::foundation::Result<QVariant>(QVariant(true));
    }));

    CommandMetadata open;
    open.id = QStringLiteral("workbench.action.openSettings");
    open.title = QStringLiteral("打开设置");
    open.category = QStringLiteral("首选项");
    open.provider = QStringLiteral("app.shell");
    CHECK(registry.addCommandMetadata(open));
    CHECK(registry.addCommandMetadata(open) == false); // 同 id 先到者为准
    CHECK(registry.getCommandMetadata(open.id) != nullptr);
    CHECK(registry.getCommandMetadata(open.id)->title == open.title);
    CHECK(registry.commandMetadata().size() == 1);

    CommandMetadata other;
    other.id = QStringLiteral("theme.toggle");
    other.title = QStringLiteral("切换主题");
    other.provider = QStringLiteral("app.shell");
    CHECK(registry.addCommandMetadata(other));
    CHECK(registry.commandMetadata().size() == 2);
    CHECK(registry.removeCommandMetadata(QStringLiteral("app.shell")) == 2);
    CHECK(registry.commandMetadata().isEmpty());
    CHECK(registry.getCommandMetadata(open.id) == nullptr);
    CHECK(registry.hasHandler(open.id)); // 元数据撤销不碰 handler 表

    CommandService service(registry);
    CommandMetadata settings;
    settings.id = QStringLiteral("settings.open");
    settings.title = QStringLiteral("设置");
    settings.provider = QStringLiteral("p1");
    CHECK(service.addCommandMetadata(settings));
    CHECK(service.getCommandMetadata(settings.id) != nullptr);
    CHECK(service.commandMetadata().size() == 1);
    CHECK(service.removeCommandMetadata(QStringLiteral("p1")) == 1);
    CHECK(service.commandMetadata().isEmpty());
}

int main()
{
    testGrammar();
    testScopeOverride();
    testThreeLayerScope();
    testOverlay();
    testCache();
    testKeybindings();
    testCommandMetadata();

    if (g_failed == 0)
        std::printf("ps_command: all checks passed\n");
    return g_failed == 0 ? 0 : 1;
}
