#pragma once

// 对位 VSCode `src/vs/platform/keybinding/common/keybindingResolver.ts`（VSCode 1.148.0）。
//
// 语言映射：
//   - `ResultKind` 常量枚举 → `enum class ResultKind`（次序与基准一致）。
//   - `ResolutionResult` 判别联合 → `kind` + 承载字段的结构；`commandId: string | null` → `std::optional<QString>`，
//     `commandArgs: any` → `QVariant`，`isBubble: boolean`。
//   - 集合 `ResolvedKeybindingItem[]` → `std::vector<ResolvedKeybindingItem>`（值语义），
//     `Map<string, ResolvedKeybindingItem[]>` → `QHash<QString, std::vector<const ResolvedKeybindingItem*>>`
//     （元素指向本对象持有的 `_keybindings`，构造完成后不再重分配）。
//   - `context: IContext` → `contextkey::IContext`；`contextMatchesRules(expr)` 的服务面在本仓收 when 源串，
//     `lookupPrimaryKeybinding` 传 `when->serialize()`。本仓的 `IContextKeyService` 落在 `commands` 命名空间
//     （上下文键服务现状），表达式族在 `contextkey` 命名空间。

#include "platform/contextkey/common/contextkey.h"
#include "platform/keybinding/common/keybindingsRegistry.h"
#include "platform/keybinding/common/resolvedKeybindingItem.h"

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <functional>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::keybinding {

// 对位 keybindingResolver.ts:12 ResultKind。
enum class ResultKind
{
    // 该段按键序列没有匹配的键位
    NoMatchingKb = 0,

    // 若干键位以该按键序列为前缀，还需要更多 chord
    MoreChordsNeeded = 1,

    // 命中唯一键位，可派发/调用
    KbFound = 2
};

// 对位 keybindingResolver.ts:23 ResolutionResult。
struct ResolutionResult
{
    ResultKind kind;
    std::optional<QString> commandId;
    QVariant commandArgs;
    bool isBubble;
};

// 对位 keybindingResolver.ts:31 NoMatchingKb。
inline const ResolutionResult NoMatchingKb{ResultKind::NoMatchingKb, std::nullopt, QVariant(), false};

/**
 * 键位与命令的双向索引：给定一段 chord 序列，解析出命中的键位。
 */
// 对位 keybindingResolver.ts:43 KeybindingResolver。
class KeybindingResolver
{
public:
    KeybindingResolver(std::vector<ResolvedKeybindingItem> defaultKeybindings,
                       std::vector<ResolvedKeybindingItem> overrides, std::function<void(const QString &)> log);

    // 对位 keybindingResolver.ts:184 applyAliases 的返回结构。
    struct AliasedKeybindings
    {
        std::vector<ResolvedKeybindingItem> defaults;
        std::vector<ResolvedKeybindingItem> overrides;
    };

    // 对位 keybindingResolver.ts:125 handleRemovals：剔除命令名以 '-' 起头声明的键位。
    static std::vector<ResolvedKeybindingItem> handleRemovals(std::vector<ResolvedKeybindingItem> rules);

    // 对位 keybindingResolver.ts:184 applyAliases：把别名的命令绑定到源命令的键位上，紧跟源之后。
    static AliasedKeybindings applyAliases(const std::vector<ResolvedKeybindingItem> &defaults,
                                           const std::vector<ResolvedKeybindingItem> &overrides,
                                           const std::vector<commands::IKeybindingAlias> &aliases);

    // 对位 keybindingResolver.ts:289 whenIsEntirelyIncluded：可证明 a 蕴含 b 时返回 true。
    static bool whenIsEntirelyIncluded(const contextkey::ContextKeyExpression &a,
                                       const contextkey::ContextKeyExpression &b);

    const QHash<QString, bool> &getDefaultBoundCommands() const { return _defaultBoundCommands; }
    const std::vector<ResolvedKeybindingItem> &getDefaultKeybindings() const { return _defaultKeybindings; }
    const std::vector<ResolvedKeybindingItem> &getKeybindings() const { return _keybindings; }

    std::vector<const ResolvedKeybindingItem *> lookupKeybindings(const QString &commandId) const;

    const ResolvedKeybindingItem *lookupPrimaryKeybinding(const QString &commandId,
                                                          const commands::IContextKeyService &context,
                                                          bool enforceContextCheck = false) const;

    // 对位 keybindingResolver.ts:356 resolve：解析 `[...currentChords, keypress]` 命中的键位。
    ResolutionResult resolve(const contextkey::IContext &context, const QStringList &currentChords,
                             const QString &keypress) const;

private:
    static bool _isTargetedForRemoval(const ResolvedKeybindingItem &defaultKb, const QStringList *keypress,
                                      const contextkey::ContextKeyExpression &when);
    void _addKeyPress(const QString &keypress, const ResolvedKeybindingItem &item);
    void _addToLookupMap(const ResolvedKeybindingItem &item);
    void _removeFromLookupMap(const ResolvedKeybindingItem &item);
    const ResolvedKeybindingItem *_findCommand(const contextkey::IContext &context,
                                               const std::vector<const ResolvedKeybindingItem *> &matches) const;
    static bool _contextMatchesRules(const contextkey::IContext &context,
                                     const contextkey::ContextKeyExpression &rules);

    std::function<void(const QString &)> _log;
    std::vector<ResolvedKeybindingItem> _defaultKeybindings;
    std::vector<ResolvedKeybindingItem> _keybindings;
    QHash<QString, bool> _defaultBoundCommands;
    QHash<QString, std::vector<const ResolvedKeybindingItem *>> _map;
    QHash<QString, std::vector<const ResolvedKeybindingItem *>> _lookupMap;
};

} // namespace nextpilot::plotscope::keybinding
