#include "platform/keybinding/common/keybindingsRegistry.h"

#include <QKeySequence>

#include <algorithm>

namespace nextpilot::plotscope::commands {

// 对位基准 registerKeybindingRule(rule): IDisposable。
std::unique_ptr<base::IDisposable> KeybindingsRegistry::registerKeybindingRule(const IKeybindingRule &rule)
{
    auto handle = registerKeybindingRule(rule.commandId, rule.primary, rule.when);
    for (const QString &secondary : rule.secondary)
        registerSecondary(rule.commandId, secondary);
    return handle;
}

void KeybindingsRegistry::registerSecondary(const QString &commandId, const QString &sequence)
{
    if (commandId.isEmpty())
        return;
    const QString normalized = normalize(sequence);
    if (normalized.isEmpty())
        return;
    QStringList &list = m_secondaries[commandId];
    if (!list.contains(normalized))
        list.append(normalized);
}

// 对位基准 registerKeybindingRule(rule): IDisposable（C++ 便捷承载）。
// 返回句柄 dispose 即撤销本次注册；仅当当前默认仍是本次注册的值时才移除（避免撤销后注册者）。
std::unique_ptr<base::IDisposable>
KeybindingsRegistry::registerKeybindingRule(const QString &commandId, const QString &sequence, const QString &when)
{
    if (commandId.isEmpty())
        return base::toDisposable([] {});

    const QString normalized = normalize(sequence);
    if (normalized.isEmpty())
    {
        // 空序列 = 撤销该命令的默认键位（对位原 setDefault 清空语义）。
        m_defaults.remove(commandId);
        m_when.remove(commandId);
        return base::toDisposable([] {});
    }

    m_defaults.insert(commandId, normalized);
    if (when.isEmpty())
        m_when.remove(commandId);
    else
        m_when.insert(commandId, when);

    return base::toDisposable([this, commandId, normalized]() {
        if (m_defaults.value(commandId) == normalized)
            m_defaults.remove(commandId);
    });
}

// 对位基准 getDefaultKeybindings(): IKeybindingItem[]。
// 承载差异：基准的 keybinding 是 keycode（Keybinding = number），本仓注册表按 QString 键位串存默认键位，
// 键位串→keycode 的换算在中性键位服务层做，故此处 keybinding 留空（与改造前一致，不新增信息丢失）。
QList<IKeybindingItem> KeybindingsRegistry::getDefaultKeybindings() const
{
    QList<IKeybindingItem> items;
    for (auto it = m_defaults.constBegin(); it != m_defaults.constEnd(); ++it)
    {
        IKeybindingItem item;
        item.command = it.key();
        item.when = m_when.value(it.key());
        item.isBuiltinExtension = true;
        items.append(item);
    }
    return items;
}

bool KeybindingsRegistry::setOverride(const QString &commandId, const QString &sequence)
{
    if (commandId.isEmpty())
        return false;
    if (sequence.trimmed().isEmpty())
    {
        m_overrides.remove(commandId);
        return true;
    }
    const QString normalized = normalize(sequence);
    if (normalized.isEmpty())
        return false;
    m_overrides.insert(commandId, normalized);
    return true;
}

bool KeybindingsRegistry::clearOverride(const QString &commandId) { return m_overrides.remove(commandId); }

bool KeybindingsRegistry::hasOverride(const QString &commandId) const { return m_overrides.contains(commandId); }

void KeybindingsRegistry::setOverrides(const QHash<QString, QString> &overrides)
{
    m_overrides.clear();
    for (auto it = overrides.constBegin(); it != overrides.constEnd(); ++it)
        setOverride(it.key(), it.value());
}

QString KeybindingsRegistry::sequenceFor(const QString &commandId) const
{
    if (m_overrides.contains(commandId))
        return m_overrides.value(commandId);
    return m_defaults.value(commandId);
}

QHash<QString, QString> KeybindingsRegistry::bindings() const
{
    QHash<QString, QString> out = m_defaults;
    for (auto it = m_overrides.constBegin(); it != m_overrides.constEnd(); ++it)
        out.insert(it.key(), it.value());
    out.remove(QString());
    return out;
}

QStringList KeybindingsRegistry::commandIds() const
{
    QStringList ids = bindings().keys();
    ids.sort();
    return ids;
}

QList<KeybindingConflict> KeybindingsRegistry::conflicts() const
{
    QHash<QString, QStringList> bySequence;
    const auto all = bindings();
    for (auto it = all.constBegin(); it != all.constEnd(); ++it)
        bySequence[it.value()] << it.key();

    QList<KeybindingConflict> out;
    for (auto it = bySequence.constBegin(); it != bySequence.constEnd(); ++it)
    {
        if (it.value().size() < 2)
            continue;
        QStringList ids = it.value();
        ids.sort();
        out.append(KeybindingConflict{it.key(), ids});
    }
    std::sort(out.begin(), out.end(),
              [](const KeybindingConflict &a, const KeybindingConflict &b) { return a.sequence < b.sequence; });
    return out;
}

QString KeybindingsRegistry::normalize(const QString &sequence)
{
    // 逗号在本仓既是和弦分隔符（Ctrl+K, Ctrl+P），又是可绑定的键名（基准 workbench.action.openSettings
    // 的默认 ctrl+,）。规则：紧跟 '+' 的逗号属于前一段（Ctrl+, / Ctrl+Shift+,），其余逗号才是和弦分隔。
    QStringList raw;
    int start = 0;
    for (int i = 0; i < sequence.size(); ++i)
    {
        if (sequence.at(i) != QLatin1Char(','))
            continue;
        if (i > 0 && sequence.at(i - 1) == QLatin1Char('+'))
            continue; // 键名本身，不是和弦分隔
        raw << sequence.mid(start, i - start);
        start = i + 1;
    }
    raw << sequence.mid(start);

    QStringList parts;
    for (const QString &part : raw)
    {
        const QString trimmed = part.trimmed();
        if (trimmed.isEmpty())
            return QString();
        const QKeySequence keySequence(trimmed);
        if (keySequence.isEmpty())
            return QString();
        parts << keySequence.toString(QKeySequence::PortableText);
    }
    return parts.join(QStringLiteral(", "));
}

// 和弦 = 归一化后有多段；不能靠「串里出现逗号」判断，Ctrl+, 的逗号是键名。
bool KeybindingsRegistry::isChord(const QString &sequence) { return chordSteps(sequence).size() > 1; }

QStringList KeybindingsRegistry::chordSteps(const QString &sequence)
{
    QStringList out;
    const QString normalized = normalize(sequence);
    if (normalized.isEmpty())
        return out;
    for (const QString &part : normalized.split(QStringLiteral(", ")))
        out << part;
    return out;
}

} // namespace nextpilot::plotscope::commands
