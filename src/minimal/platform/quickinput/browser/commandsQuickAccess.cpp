#include "platform/quickinput/browser/commandsQuickAccess.h"

#include "base/common/fuzzyScorer.h"
#include "platform/commands/common/commands.h"
#include "platform/keybinding/common/keybindingsRegistry.h"

#include <algorithm>
#include <utility>

namespace nextpilot::plotscope::quickinput {

int CommandsHistory::defaultCommandsHistoryLength() { return 50; }

void CommandsHistory::setLimit(int limit) { m_limit = std::max(0, limit); }

void CommandsHistory::push(const QString &commandId)
{
    if (m_limit <= 0 || commandId.isEmpty())
        return;
    m_entries.insert(commandId, m_counter++);
}

int CommandsHistory::peek(const QString &commandId) const { return m_entries.value(commandId, 0); }

void CommandsHistory::remove(const QString &commandId) { m_entries.remove(commandId); }

QString AbstractCommandsQuickAccessProvider::PREFIX() { return QStringLiteral(">"); }

AbstractCommandsQuickAccessProvider::AbstractCommandsQuickAccessProvider(ICommandsQuickAccessOptions options,
                                                                         commands::CommandsRegistry *commandsRegistry,
                                                                         commands::KeybindingsRegistry *keybindings)
    : PickerQuickAccessProvider(PREFIX(), options), m_options(std::move(options)), m_commands(commandsRegistry),
      m_keybindings(keybindings)
{
}

int AbstractCommandsQuickAccessProvider::commandScore(const ICommandQuickPick &pick, const QString &query,
                                                      const QString &queryLower) const
{
    // 对位基准 label 与 id 分别匹配：拼串（标题 / 说明 / 详情）打一次分，命令 id 再打一次，取较高值。
    const QString haystack = QStringLiteral("%1 %2 %3").arg(pick.label, pick.description, pick.detail);
    const int joined = base::scoreFuzzy(haystack, query, queryLower, true);
    const int byId = base::scoreFuzzy(pick.commandId, query, queryLower, true);
    return std::max(joined, byId);
}

ICommandQuickPick AbstractCommandsQuickAccessProvider::toCommandPick(const ICommandQuickPick &pick) const
{
    ICommandQuickPick result = pick;
    // 对位基准：id 用 commandId；detail 放别名（showAlias 时）。
    result.id = pick.commandId;
    if (m_options.showAlias && !pick.commandAlias.isEmpty() && pick.commandAlias != pick.label)
        result.detail = pick.commandAlias;
    // 对位基准 accept：先记 history，再执行命令。
    const QString commandId = pick.commandId;
    result.accept = [this, commandId]() {
        m_commandsHistory.push(commandId);
        if (m_commands)
        {
            QString error;
            (void)m_commands->execute(commandId, &error);
        }
    };
    return result;
}

Picks AbstractCommandsQuickAccessProvider::getPicks(const QString &filter, const IQuickAccessProviderRunOptions &)
{
    std::vector<ICommandQuickPick> all = getCommandPicks();
    const QString query = filter.trimmed();
    const QString queryLower = query.toLower();

    std::vector<ICommandQuickPick> matched;
    matched.reserve(all.size());
    for (auto &pick : all)
    {
        // 对位基准 alwaysShow：忽略匹配分数照常展示。
        if (query.isEmpty() || pick.alwaysShow)
        {
            matched.push_back(std::move(pick));
            continue;
        }
        if (commandScore(pick, query, queryLower) > 0)
            matched.push_back(std::move(pick));
    }

    // 对位基准排序：先用过的命令排前（MRU 越近越前），未用过的按标题字典序。
    std::stable_sort(matched.begin(), matched.end(),
                     [this](const ICommandQuickPick &lhs, const ICommandQuickPick &rhs) {
                         const int lhsCounter = m_commandsHistory.peek(lhs.commandId);
                         const int rhsCounter = m_commandsHistory.peek(rhs.commandId);
                         if (lhsCounter != 0 && rhsCounter != 0)
                             return lhsCounter > rhsCounter;
                         if (lhsCounter != 0)
                             return true;
                         if (rhsCounter != 0)
                             return false;
                         return lhs.label.localeAwareCompare(rhs.label) < 0;
                     });

    Picks picks;
    picks.reserve(matched.size());
    for (const auto &pick : matched)
        picks.emplace_back(toCommandPick(pick));
    return picks;
}

} // namespace nextpilot::plotscope::quickinput
