#include "platform/keybinding/common/keybindingResolver.h"

#include <QStringLiteral>

namespace nextpilot::plotscope::keybinding {

namespace {

// 对位 keybindingResolver.ts:33 KbFound。
ResolutionResult KbFound(const std::optional<QString> &commandId, const QVariant &commandArgs, bool isBubble)
{
    return ResolutionResult{ResultKind::KbFound, commandId, commandArgs, isBubble};
}

// 对位 keybindingResolver.ts:32 MoreChordsNeeded。
ResolutionResult MoreChordsNeeded() { return ResolutionResult{ResultKind::MoreChordsNeeded, {}, QVariant(), false}; }

// 对位 keybindingResolver.ts:438 printWhenExplanation。
QString printWhenExplanation(const contextkey::ContextKeyExpression &when)
{
    if (!when)
    {
        return QStringLiteral("no when condition");
    }
    return when->serialize();
}

// 对位 keybindingResolver.ts:445 printSourceExplanation。
QString printSourceExplanation(const ResolvedKeybindingItem &kb)
{
    if (kb.extensionId)
    {
        return (kb.isBuiltinExtension ? QStringLiteral("built-in extension ") : QStringLiteral("user extension ")) +
               *kb.extensionId;
    }
    return kb.isDefault ? QStringLiteral("built-in") : QStringLiteral("user");
}

} // namespace

KeybindingResolver::KeybindingResolver(std::vector<ResolvedKeybindingItem> defaultKeybindings,
                                       std::vector<ResolvedKeybindingItem> overrides,
                                       std::function<void(const QString &)> log)
    : _log(std::move(log)), _defaultKeybindings(std::move(defaultKeybindings))
{
    for (const ResolvedKeybindingItem &defaultKeybinding : _defaultKeybindings)
    {
        const std::optional<QString> &command = defaultKeybinding.command;
        if (command && !command->isEmpty() && command->at(0) != QLatin1Char('-'))
        {
            _defaultBoundCommands.insert(*command, true);
        }
    }

    std::vector<ResolvedKeybindingItem> merged = _defaultKeybindings;
    merged.insert(merged.end(), overrides.begin(), overrides.end());

    _keybindings = handleRemovals(std::move(merged));
    for (ResolvedKeybindingItem &k : _keybindings)
    {
        if (k.chords.isEmpty())
        {
            // 未绑定
            continue;
        }

        // 换成启动后注册的常量（对位基准 substituteConstants）
        const contextkey::ContextKeyExpression when = k.when ? k.when->substituteConstants() : k.when;

        if (when && when->type() == contextkey::ContextKeyExprType::False)
        {
            // when 恒假
            continue;
        }

        _addKeyPress(k.chords.at(0), k);
    }
}

// 对位 keybindingResolver.ts:92 _isTargetedForRemoval。
bool KeybindingResolver::_isTargetedForRemoval(const ResolvedKeybindingItem &defaultKb, const QStringList *keypress,
                                               const contextkey::ContextKeyExpression &when)
{
    if (keypress)
    {
        for (int i = 0; i < keypress->size(); ++i)
        {
            if (i >= defaultKb.chords.size() || keypress->at(i) != defaultKb.chords.at(i))
            {
                return false;
            }
        }
    }

    // true 表示「总是」，undefined 同义，故按 true 处理
    if (when && when->type() != contextkey::ContextKeyExprType::True)
    {
        if (!defaultKb.when)
        {
            return false;
        }

        // 用蕴含而非严格相等：默认键位的 when 在版本间变细时，移除声明仍应命中。
        const contextkey::ContextKeyExpression defaultWhen = defaultKb.when->substituteConstants();
        const contextkey::ContextKeyExpression removalWhen = when->substituteConstants();
        if (!KeybindingResolver::whenIsEntirelyIncluded(defaultWhen, removalWhen))
        {
            return false;
        }
    }
    return true;
}

// 对位 keybindingResolver.ts:125 handleRemovals。
std::vector<ResolvedKeybindingItem> KeybindingResolver::handleRemovals(std::vector<ResolvedKeybindingItem> rules)
{
    // 第一遍：收集以 '-commandId' 声明的移除项
    QHash<QString, std::vector<const ResolvedKeybindingItem *>> removals;
    for (const ResolvedKeybindingItem &rule : rules)
    {
        if (rule.command && !rule.command->isEmpty() && rule.command->at(0) == QLatin1Char('-'))
        {
            removals[rule.command->mid(1)].push_back(&rule);
        }
    }

    if (removals.isEmpty())
    {
        // 没有移除项
        return rules;
    }

    // 第二遍：只保留未被移除的键位
    std::vector<ResolvedKeybindingItem> result;
    for (const ResolvedKeybindingItem &rule : rules)
    {
        if (!rule.command || rule.command->isEmpty())
        {
            result.push_back(rule);
            continue;
        }
        if (rule.command->at(0) == QLatin1Char('-'))
        {
            continue;
        }
        const auto commandRemovals = removals.constFind(*rule.command);
        if (commandRemovals == removals.constEnd() || !rule.isDefault)
        {
            result.push_back(rule);
            continue;
        }
        bool isRemoved = false;
        for (const ResolvedKeybindingItem *commandRemoval : *commandRemovals)
        {
            const contextkey::ContextKeyExpression &when = commandRemoval->when;
            if (_isTargetedForRemoval(rule, &commandRemoval->chords, when))
            {
                isRemoved = true;
                break;
            }
        }
        if (!isRemoved)
        {
            result.push_back(rule);
            continue;
        }
    }
    return result;
}

// 对位 keybindingResolver.ts:184 applyAliases。
KeybindingResolver::AliasedKeybindings
KeybindingResolver::applyAliases(const std::vector<ResolvedKeybindingItem> &defaults,
                                 const std::vector<ResolvedKeybindingItem> &overrides,
                                 const std::vector<commands::IKeybindingAlias> &aliases)
{
    if (aliases.empty())
    {
        return AliasedKeybindings{defaults, overrides};
    }

    const auto inherit = [&aliases](const std::vector<ResolvedKeybindingItem> &rules) {
        std::vector<ResolvedKeybindingItem> result;
        for (const ResolvedKeybindingItem &rule : rules)
        {
            result.push_back(rule);
            for (const commands::IKeybindingAlias &alias : aliases)
            {
                if (rule.command == std::optional<QString>(alias.source))
                {
                    result.push_back(ResolvedKeybindingItem(rule.resolvedKeybinding, alias.command, QVariant(),
                                                            alias.when, true, rule.extensionId,
                                                            rule.isBuiltinExtension));
                }
            }
        }
        return result;
    };

    // 移除项的 when 描述源命令的适用范围，故在别名适用处一并移除别名的键位。
    std::vector<const ResolvedKeybindingItem *> sourceRemovals;
    for (const ResolvedKeybindingItem &rule : defaults)
    {
        for (const commands::IKeybindingAlias &alias : aliases)
        {
            if (rule.command == std::optional<QString>(QStringLiteral("-") + alias.source))
            {
                sourceRemovals.push_back(&rule);
            }
        }
    }
    for (const ResolvedKeybindingItem &rule : overrides)
    {
        for (const commands::IKeybindingAlias &alias : aliases)
        {
            if (rule.command == std::optional<QString>(QStringLiteral("-") + alias.source))
            {
                sourceRemovals.push_back(&rule);
            }
        }
    }

    const auto isRemovedWithSource = [&aliases, &sourceRemovals](const ResolvedKeybindingItem &rule) {
        for (const commands::IKeybindingAlias &alias : aliases)
        {
            if (rule.command != std::optional<QString>(alias.command))
            {
                continue;
            }
            for (const ResolvedKeybindingItem *removal : sourceRemovals)
            {
                if (removal->command == std::optional<QString>(QStringLiteral("-") + alias.source) &&
                    KeybindingResolver::_isTargetedForRemoval(rule, &removal->chords, nullptr))
                {
                    return true;
                }
            }
        }
        return false;
    };

    AliasedKeybindings out;
    for (const ResolvedKeybindingItem &rule : inherit(defaults))
    {
        if (!isRemovedWithSource(rule))
        {
            out.defaults.push_back(rule);
        }
    }
    out.overrides = inherit(overrides);
    return out;
}

// 对位 keybindingResolver.ts:213 _addKeyPress。
void KeybindingResolver::_addKeyPress(const QString &keypress, const ResolvedKeybindingItem &item)
{
    auto conflicts = _map.find(keypress);

    if (conflicts == _map.end())
    {
        // 目前没有冲突
        _map.insert(keypress, {&item});
        _addToLookupMap(item);
        return;
    }

    for (int i = conflicts->size() - 1; i >= 0; --i)
    {
        const ResolvedKeybindingItem *conflict = conflicts->at(i);

        if (conflict->command == item.command)
        {
            continue;
        }

        // 判断较短的键位是否是较长键位的前缀：是则前者会遮蔽后者，按冲突处理。
        bool isShorterKbPrefix = true;
        for (int j = 1; j < conflict->chords.size() && j < item.chords.size(); ++j)
        {
            if (conflict->chords.at(j) != item.chords.at(j))
            {
                // 第 j 段不冲突
                isShorterKbPrefix = false;
                break;
            }
        }
        if (!isShorterKbPrefix)
        {
            continue;
        }

        if (whenIsEntirelyIncluded(conflict->when, item.when))
        {
            // item 完全覆盖 conflict：从索引里去掉 conflict
            _removeFromLookupMap(*conflict);
        }
    }

    conflicts->push_back(&item);
    _addToLookupMap(item);
}

void KeybindingResolver::_addToLookupMap(const ResolvedKeybindingItem &item)
{
    if (!item.command)
    {
        return;
    }

    auto arr = _lookupMap.find(*item.command);
    if (arr == _lookupMap.end())
    {
        _lookupMap.insert(*item.command, {&item});
    }
    else
    {
        arr->push_back(&item);
    }
}

void KeybindingResolver::_removeFromLookupMap(const ResolvedKeybindingItem &item)
{
    if (!item.command)
    {
        return;
    }
    auto arr = _lookupMap.find(*item.command);
    if (arr == _lookupMap.end())
    {
        return;
    }
    for (int i = 0; i < arr->size(); ++i)
    {
        if (arr->at(i) == &item)
        {
            arr->erase(arr->begin() + i);
            return;
        }
    }
}

// 对位 keybindingResolver.ts:289 whenIsEntirelyIncluded。
bool KeybindingResolver::whenIsEntirelyIncluded(const contextkey::ContextKeyExpression &a,
                                                const contextkey::ContextKeyExpression &b)
{
    if (!b || b->type() == contextkey::ContextKeyExprType::True)
    {
        return true;
    }
    if (!a || a->type() == contextkey::ContextKeyExprType::True)
    {
        return false;
    }

    return contextkey::implies(a, b);
}

std::vector<const ResolvedKeybindingItem *> KeybindingResolver::lookupKeybindings(const QString &commandId) const
{
    const auto items = _lookupMap.constFind(commandId);
    if (items == _lookupMap.constEnd() || items->empty())
    {
        return {};
    }

    // 倒序：最具体的排前面
    std::vector<const ResolvedKeybindingItem *> result;
    result.reserve(items->size());
    for (int i = items->size() - 1; i >= 0; --i)
    {
        result.push_back(items->at(i));
    }
    return result;
}

// 对位 keybindingResolver.ts:327 lookupPrimaryKeybinding。
const ResolvedKeybindingItem *KeybindingResolver::lookupPrimaryKeybinding(const QString &commandId,
                                                                          const commands::IContextKeyService &context,
                                                                          bool enforceContextCheck) const
{
    const auto items = _lookupMap.constFind(commandId);
    if (items == _lookupMap.constEnd() || items->empty())
    {
        return nullptr;
    }
    if (items->size() == 1 && !enforceContextCheck)
    {
        return items->at(0);
    }

    for (int i = items->size() - 1; i >= 0; --i)
    {
        const ResolvedKeybindingItem *item = items->at(i);
        if (context.contextMatchesRules(item->when ? item->when->serialize() : QString()))
        {
            return item;
        }
    }

    if (enforceContextCheck)
    {
        return nullptr;
    }

    return items->at(items->size() - 1);
}

// 对位 keybindingResolver.ts:356 resolve。
ResolutionResult KeybindingResolver::resolve(const contextkey::IContext &context, const QStringList &currentChords,
                                             const QString &keypress) const
{
    QStringList pressedChords = currentChords;
    pressedChords.push_back(keypress);

    _log(QStringLiteral("| Resolving ") + pressedChords.join(QStringLiteral(",")));

    const auto kbCandidates = _map.constFind(pressedChords.at(0));
    if (kbCandidates == _map.constEnd())
    {
        // 没有以该首段 chord 开头的键位
        _log(QStringLiteral("\\ No keybinding entries."));
        return NoMatchingKb;
    }

    std::vector<const ResolvedKeybindingItem *> lookupMap;

    if (pressedChords.size() < 2)
    {
        lookupMap = *kbCandidates;
    }
    else
    {
        // 取所有与 currentChords 前缀相符的 chord 键位
        for (const ResolvedKeybindingItem *candidate : *kbCandidates)
        {
            if (pressedChords.size() > candidate->chords.size())
            {
                // 已按下的 chord 数不能少于键位的 chord 数
                continue;
            }

            bool prefixMatches = true;
            for (int i = 1; i < pressedChords.size(); ++i)
            {
                if (i >= candidate->chords.size() || candidate->chords.at(i) != pressedChords.at(i))
                {
                    prefixMatches = false;
                    break;
                }
            }
            if (prefixMatches)
            {
                lookupMap.push_back(candidate);
            }
        }
    }

    // 检查是否有 when 子句匹配当前上下文的键位
    const ResolvedKeybindingItem *result = _findCommand(context, lookupMap);
    if (!result)
    {
        _log(QStringLiteral("\\ From ") + QString::number(lookupMap.size()) +
             QStringLiteral(" keybinding entries, no when clauses matched the context."));
        return NoMatchingKb;
    }

    // 检查已按下的 chord 是否足够确定要调用的键位
    if (pressedChords.size() < result->chords.size())
    {
        // chord 序列不完整
        _log(QStringLiteral("\\ From ") + QString::number(lookupMap.size()) +
             QStringLiteral(" keybinding entries, awaiting ") +
             QString::number(result->chords.size() - pressedChords.size()) + QStringLiteral(" more chord(s), when: ") +
             printWhenExplanation(result->when) + QStringLiteral(", source: ") + printSourceExplanation(*result) +
             QStringLiteral("."));
        return MoreChordsNeeded();
    }

    _log(QStringLiteral("\\ From ") + QString::number(lookupMap.size()) +
         QStringLiteral(" keybinding entries, matched ") + result->command.value_or(QString()) +
         QStringLiteral(", when: ") + printWhenExplanation(result->when) + QStringLiteral(", source: ") +
         printSourceExplanation(*result) + QStringLiteral("."));

    return KbFound(result->command, result->commandArgs, result->bubble);
}

const ResolvedKeybindingItem *
KeybindingResolver::_findCommand(const contextkey::IContext &context,
                                 const std::vector<const ResolvedKeybindingItem *> &matches) const
{
    for (int i = matches.size() - 1; i >= 0; --i)
    {
        const ResolvedKeybindingItem *k = matches.at(i);

        if (!_contextMatchesRules(context, k->when))
        {
            continue;
        }

        return k;
    }

    return nullptr;
}

bool KeybindingResolver::_contextMatchesRules(const contextkey::IContext &context,
                                              const contextkey::ContextKeyExpression &rules)
{
    if (!rules)
    {
        return true;
    }
    return rules->evaluate(context);
}

} // namespace nextpilot::plotscope::keybinding
