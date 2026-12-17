// 对位验收：platform/keybinding/common 的解析层。
// 覆盖 ResolvedKeybindingItem 的分发串与冒泡前缀、USLayoutResolvedKeybinding 的标签与分发串、
// KeybindingResolver 的三态解析、when 过滤、移除声明、别名继承。
#include "platform/keybinding/common/keybindingResolver.h"
#include "platform/keybinding/common/resolvedKeybindingItem.h"
#include "platform/keybinding/common/usLayoutResolvedKeybinding.h"

#include "base/common/keyCodes.h"
#include "base/common/keybindings.h"
#include "platform/contextkey/common/contextkey.h"

#include <QHash>
#include <QString>
#include <QVariant>

#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <utility>
#include <vector>

using namespace nextpilot::plotscope;
using namespace nextpilot::plotscope::keybinding;

namespace {

// IContext 的最小替身：上下文键值由测试直接摆。
class FakeContext final : public contextkey::IContext
{
public:
    QHash<QString, QVariant> values;

    QVariant getValue(const QString &key) const override { return values.value(key); }
};

// IContextKeyService 的最小替身：只实现 lookupPrimaryKeybinding 用到的求值面。
class FakeContextKeyService final : public commands::IContextKeyService
{
public:
    QHash<QString, QVariant> values;

    QVariant getValue(const QString &key) const override { return values.value(key); }
    void set(commands::ContextKeyScope, const QString &key, const QVariant &value) override
    {
        values.insert(key, value);
    }
    void reset(commands::ContextKeyScope, const QString &key) override { values.remove(key); }
    bool contextMatchesRules(const QString &whenSource, QString *) const override
    {
        return commands::ContextKeyExpr::compile(whenSource).evaluate(*this);
    }
};

std::shared_ptr<const base::ResolvedKeybinding> resolve(std::vector<base::KeyCodeChord> chords,
                                                        base::OperatingSystem os = base::OperatingSystem::Windows)
{
    return std::make_shared<USLayoutResolvedKeybinding>(chords, os);
}

base::KeyCodeChord keyChord(base::KeyCode keyCode, bool ctrl = false, bool shift = false, bool alt = false,
                            bool meta = false)
{
    return base::KeyCodeChord(ctrl, shift, alt, meta, keyCode);
}

ResolvedKeybindingItem makeItem(const std::optional<QString> &command, std::vector<base::KeyCodeChord> chords,
                                const contextkey::ContextKeyExpression &when = {}, bool isDefault = true,
                                const QVariant &commandArgs = QVariant())
{
    return ResolvedKeybindingItem(resolve(std::move(chords)), command, commandArgs, when, isDefault, std::nullopt,
                                  false);
}

std::function<void(const QString &)> silentLog()
{
    return [](const QString &) {};
}

} // namespace

TEST_CASE("resolvedKeybindingItem：分发串、单修饰键回落、冒泡前缀")
{
    SUBCASE("普通键位取 getDispatchChords")
    {
        const ResolvedKeybindingItem item =
            makeItem(QStringLiteral("workbench.action.toggleSidebar"), {keyChord(base::KeyCode::KeyB, true)});
        REQUIRE(item.chords == QStringList{QStringLiteral("ctrl+B")});
        REQUIRE(item.command == std::optional<QString>(QStringLiteral("workbench.action.toggleSidebar")));
        REQUIRE_FALSE(item.bubble);
    }

    SUBCASE("分发串为空时回落到单修饰键分发串")
    {
        const ResolvedKeybindingItem item = makeItem(QStringLiteral("a"), {keyChord(base::KeyCode::Shift)});
        REQUIRE(item.chords == QStringList{QStringLiteral("shift")});
    }

    SUBCASE("命令名以 '^' 起头表示冒泡")
    {
        const ResolvedKeybindingItem item =
            makeItem(QStringLiteral("^editor.action.nextSuggestion"), {keyChord(base::KeyCode::KeyB)});
        REQUIRE(item.bubble);
        REQUIRE(item.command == std::optional<QString>(QStringLiteral("editor.action.nextSuggestion")));
    }
}

TEST_CASE("usLayoutResolvedKeybinding：标签、用户设置写法、分发串")
{
    const USLayoutResolvedKeybinding resolved({keyChord(base::KeyCode::KeyB, true)}, base::OperatingSystem::Windows);

    REQUIRE(resolved.getLabel() == std::optional<QString>(QStringLiteral("Ctrl+B")));
    REQUIRE(resolved.getAriaLabel() == std::optional<QString>(QStringLiteral("Control+B")));
    REQUIRE(resolved.getUserSettingsLabel() == std::optional<QString>(QStringLiteral("ctrl+b")));
    REQUIRE(resolved.getElectronAccelerator() == std::optional<QString>(QStringLiteral("Ctrl+B")));
    const std::vector<std::optional<QString>> dispatchChords = resolved.getDispatchChords();
    REQUIRE(dispatchChords.size() == 1);
    REQUIRE(dispatchChords.at(0) == std::optional<QString>(QStringLiteral("ctrl+B")));
    REQUIRE(resolved.isWYSIWYG());
    REQUIRE_FALSE(resolved.hasMultipleChords());
}

TEST_CASE("usLayoutResolvedKeybinding：ScanCode chord 换算与不可换算清空")
{
    std::vector<std::shared_ptr<base::Chord>> chords;
    chords.push_back(std::make_shared<base::ScanCodeChord>(false, false, false, false, base::ScanCode::KeyB));

    const auto resolved =
        USLayoutResolvedKeybinding::resolveKeybinding(base::Keybinding(chords), base::OperatingSystem::Linux);
    REQUIRE(resolved.size() == 1);
    REQUIRE(resolved.at(0)->getLabel() == std::optional<QString>(QStringLiteral("B")));

    std::vector<std::shared_ptr<base::Chord>> unrepresentable;
    unrepresentable.push_back(
        std::make_shared<base::ScanCodeChord>(false, false, false, false, base::ScanCode::IntlHash));
    REQUIRE(
        USLayoutResolvedKeybinding::resolveKeybinding(base::Keybinding(unrepresentable), base::OperatingSystem::Linux)
            .empty());
}

TEST_CASE("keybindingResolver：三态解析")
{
    std::vector<ResolvedKeybindingItem> defaults;
    defaults.push_back(makeItem(QStringLiteral("a"), {keyChord(base::KeyCode::KeyB, true)}));
    defaults.push_back(
        makeItem(QStringLiteral("b"), {keyChord(base::KeyCode::KeyK, true), keyChord(base::KeyCode::KeyP, true)}));

    const KeybindingResolver resolver(defaults, {}, silentLog());
    const FakeContext context;

    SUBCASE("单段命中")
    {
        const ResolutionResult result = resolver.resolve(context, {}, QStringLiteral("ctrl+B"));
        REQUIRE(result.kind == ResultKind::KbFound);
        REQUIRE(result.commandId == std::optional<QString>(QStringLiteral("a")));
    }

    SUBCASE("没有该首段 chord")
    {
        const ResolutionResult result = resolver.resolve(context, {}, QStringLiteral("ctrl+Z"));
        REQUIRE(result.kind == ResultKind::NoMatchingKb);
    }

    SUBCASE("chord 序列未完成与完成后命中")
    {
        REQUIRE(resolver.resolve(context, {}, QStringLiteral("ctrl+K")).kind == ResultKind::MoreChordsNeeded);

        const ResolutionResult result = resolver.resolve(context, {QStringLiteral("ctrl+K")}, QStringLiteral("ctrl+P"));
        REQUIRE(result.kind == ResultKind::KbFound);
        REQUIRE(result.commandId == std::optional<QString>(QStringLiteral("b")));
    }
}

TEST_CASE("keybindingResolver：when 过滤与按命令倒序查键位")
{
    std::vector<ResolvedKeybindingItem> defaults;
    defaults.push_back(makeItem(QStringLiteral("a"), {keyChord(base::KeyCode::KeyB, true)},
                                contextkey::ContextKeyExpr::has(QStringLiteral("editorFocus"))));
    defaults.push_back(makeItem(QStringLiteral("a"), {keyChord(base::KeyCode::KeyB, true, true)}));

    const KeybindingResolver resolver(defaults, {}, silentLog());

    FakeContext context;
    REQUIRE(resolver.resolve(context, {}, QStringLiteral("ctrl+B")).kind == ResultKind::NoMatchingKb);

    context.values.insert(QStringLiteral("editorFocus"), true);
    const ResolutionResult result = resolver.resolve(context, {}, QStringLiteral("ctrl+B"));
    REQUIRE(result.kind == ResultKind::KbFound);
    REQUIRE(result.commandId == std::optional<QString>(QStringLiteral("a")));

    const auto looked = resolver.lookupKeybindings(QStringLiteral("a"));
    REQUIRE(looked.size() == 2);
    // 倒序：最后定义的（ctrl+shift+B）排前面
    REQUIRE(looked.at(0)->chords == QStringList{QStringLiteral("ctrl+shift+B")});
    REQUIRE(looked.at(1)->chords == QStringList{QStringLiteral("ctrl+B")});
}

TEST_CASE("keybindingResolver：移除声明按 when 蕴含生效")
{
    const contextkey::ContextKeyExpression defaultWhen =
        contextkey::ContextKeyExpr::andExpr({contextkey::ContextKeyExpr::has(QStringLiteral("editorFocus")),
                                             contextkey::ContextKeyExpr::notExpr(QStringLiteral("webviewFocus"))});

    const std::vector<ResolvedKeybindingItem> rules{
        makeItem(QStringLiteral("a"), {keyChord(base::KeyCode::KeyB, true)}, defaultWhen),
        makeItem(QStringLiteral("-a"), {keyChord(base::KeyCode::KeyB, true)},
                 contextkey::ContextKeyExpr::has(QStringLiteral("editorFocus")))};
    REQUIRE(KeybindingResolver::handleRemovals(rules).empty());

    const std::vector<ResolvedKeybindingItem> unrelated{
        makeItem(QStringLiteral("a"), {keyChord(base::KeyCode::KeyB, true)}, defaultWhen),
        makeItem(QStringLiteral("-a"), {keyChord(base::KeyCode::KeyB, true)},
                 contextkey::ContextKeyExpr::has(QStringLiteral("inputFocus")))};
    REQUIRE(KeybindingResolver::handleRemovals(unrelated).size() == 1);

    // 用户键位（isDefault=false）不受移除声明影响
    const std::vector<ResolvedKeybindingItem> userRule{
        makeItem(QStringLiteral("a"), {keyChord(base::KeyCode::KeyB, true)}, {}, false),
        makeItem(QStringLiteral("-a"), {keyChord(base::KeyCode::KeyB, true)})};
    REQUIRE(KeybindingResolver::handleRemovals(userRule).size() == 1);
}

TEST_CASE("keybindingResolver：别名继承源命令键位")
{
    const std::vector<ResolvedKeybindingItem> defaults{
        makeItem(QStringLiteral("source"), {keyChord(base::KeyCode::KeyB, true)})};
    const std::vector<commands::IKeybindingAlias> aliases{
        commands::IKeybindingAlias{QStringLiteral("alias"), QStringLiteral("source"),
                                   contextkey::ContextKeyExpr::has(QStringLiteral("aliasScope"))}};

    const auto applied = KeybindingResolver::applyAliases(defaults, {}, aliases);
    REQUIRE(applied.defaults.size() == 2);
    REQUIRE(applied.defaults.at(0).command == std::optional<QString>(QStringLiteral("source")));
    REQUIRE(applied.defaults.at(1).command == std::optional<QString>(QStringLiteral("alias")));
    REQUIRE(applied.defaults.at(1).isDefault);
    REQUIRE(applied.defaults.at(1).when.get() == aliases.at(0).when.get());

    REQUIRE(KeybindingResolver::applyAliases(defaults, {}, {}).defaults.size() == 1);
}

TEST_CASE("keybindingResolver：whenIsEntirelyIncluded 边界")
{
    const contextkey::ContextKeyExpression none;
    const contextkey::ContextKeyExpression always = contextkey::ContextKeyExpr::trueExpr();
    const contextkey::ContextKeyExpression focused = contextkey::ContextKeyExpr::has(QStringLiteral("editorFocus"));
    const contextkey::ContextKeyExpression both =
        contextkey::ContextKeyExpr::andExpr({focused, contextkey::ContextKeyExpr::has(QStringLiteral("inputFocus"))});

    // 基准：无 when 的 a 不蕴含任何具体 when；而 b 无 when 时视为恒被蕴含。
    REQUIRE_FALSE(KeybindingResolver::whenIsEntirelyIncluded(none, focused));
    REQUIRE(KeybindingResolver::whenIsEntirelyIncluded(focused, none));
    REQUIRE(KeybindingResolver::whenIsEntirelyIncluded(focused, always));
    REQUIRE_FALSE(KeybindingResolver::whenIsEntirelyIncluded(always, focused));
    REQUIRE(KeybindingResolver::whenIsEntirelyIncluded(both, focused));
    REQUIRE_FALSE(KeybindingResolver::whenIsEntirelyIncluded(focused, both));
}

TEST_CASE("keybindingResolver：lookupPrimaryKeybinding 按 when 选最后匹配项")
{
    std::vector<ResolvedKeybindingItem> defaults;
    defaults.push_back(makeItem(QStringLiteral("a"), {keyChord(base::KeyCode::KeyB, true)},
                                contextkey::ContextKeyExpr::has(QStringLiteral("editorFocus"))));
    defaults.push_back(makeItem(QStringLiteral("a"), {keyChord(base::KeyCode::KeyB, true, true)},
                                contextkey::ContextKeyExpr::has(QStringLiteral("inputFocus"))));

    const KeybindingResolver resolver(defaults, {}, silentLog());

    FakeContextKeyService service;
    service.values.insert(QStringLiteral("inputFocus"), true);

    const ResolvedKeybindingItem *primary = resolver.lookupPrimaryKeybinding(QStringLiteral("a"), service, true);
    REQUIRE(primary != nullptr);
    REQUIRE(primary->chords == QStringList{QStringLiteral("ctrl+shift+B")});

    const ResolvedKeybindingItem *missing = resolver.lookupPrimaryKeybinding(QStringLiteral("missing"), service, true);
    REQUIRE(missing == nullptr);
}
