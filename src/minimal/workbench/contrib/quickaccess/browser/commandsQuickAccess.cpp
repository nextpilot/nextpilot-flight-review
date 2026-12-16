#include "workbench/contrib/quickaccess/browser/commandsQuickAccess.h"

#include "base/common/fuzzyScorer.h"
#include "base/common/lifecycle.h"
#include "platform/actions/common/actions.h"
#include "platform/commands/common/commands.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/keybinding/common/keybindingsRegistry.h"

#include <QHash>

#include <algorithm>
#include <utility>

namespace nextpilot::plotscope::workbench {

namespace {
// 对位基准 commandHistory 的容量（commandsQuickAccess.ts 的 mru 上限）。
constexpr int kCommandHistorySize = 24;
} // namespace

CommandsQuickAccessProvider::CommandsQuickAccessProvider(commands::CommandsRegistry *commands,
                                                         commands::KeybindingsRegistry *keybindings,
                                                         MenuRegistry *menuRegistry)
    : m_commands(commands), m_keybindings(keybindings), m_menuRegistry(menuRegistry)
{
}

QString CommandsQuickAccessProvider::prefix() const { return QStringLiteral(">"); }

QString CommandsQuickAccessProvider::placeholder() const { return QStringLiteral("输入命令名或关键字…"); }

std::vector<IQuickPickItem> CommandsQuickAccessProvider::getGlobalCommandPicks() const
{
    std::vector<IQuickPickItem> items;
    if (!m_commands || !m_keybindings || !m_menuRegistry)
        return items;

    QHash<QString, QStringList> conflicts;
    for (const commands::KeybindingConflict &conflict : m_keybindings->conflicts())
        for (const QString &id : conflict.commandIds)
            conflicts[id] << conflict.sequence;

    // 对位基准 CommandsQuickAccessProvider.getGlobalCommandPicks()（commandsQuickAccess.ts:226）：
    //   `menuService.getMenuActions(MenuId.CommandPalette, ...)` —— 命令面板的候选来自
    //   MenuRegistry 的 MenuId.CommandPalette 贡献点，不再全量遍历命令注册表。
    // 新增命令只需 registerAction2(f1=true) 或 appendMenuItem(MenuId.CommandPalette)，
    // 无需修改候选的数据源代码。
    const QList<RibbonMenuItem> contributed = m_menuRegistry->getMenuItems(MenuId::commandPalette());
    for (const RibbonMenuItem &menuItem : contributed)
    {
        const QString id = menuItem.command;
        if (id.isEmpty())
            continue;
        // 只贡献但未声明元数据的命令不入面板（对位基准 action.item.title 缺失时跳过）。
        const commands::CommandPresentation *command = m_commands->getCommandPresentation(id);
        if (!command)
            continue;

        IQuickPickItem item;
        item.id = id;
        // 对位基准 getCommandLabel：有 category 时拼成 "{category}: {title}"。
        item.label = command->category.isEmpty() ? command->title
                                                 : QStringLiteral("%1: %2").arg(command->category, command->title);
        item.description = m_keybindings->sequenceFor(id);
        if (conflicts.contains(id))
            item.description += QStringLiteral(" (冲突)");
        // IQuickPickItem.detail 承载 id 与关键字：模糊打分与去重都按它。
        item.detail = id;

        // when 取菜单项 precondition（基准 command.precondition），回落 metadata.when。
        const QString when = menuItem.when.isEmpty() ? command->when : menuItem.when;
        if (!when.isEmpty())
        {
            const commands::ContextKeyExpr expr = commands::contextKeyService().whenExpr(when);
            if (!expr.evaluate(commands::contextKeyService()))
            {
                item.pickable = false;
                item.description = QStringLiteral("条件不满足：%1").arg(when);
            }
        }
        if (item.pickable && command->enabledState && !command->enabledState() && command->disabledReason)
        {
            item.pickable = false;
            item.description = command->disabledReason();
        }

        items.push_back(item);
    }
    return items;
}

int CommandsQuickAccessProvider::itemScore(const IQuickPickItem &item, const QString &value,
                                           const QString &valueLower) const
{
    // 标题/说明/详情拼接串打一次分，id 单独打一次，取较高值（对位基准 label 与 id 分别匹配）。
    const QString haystack = QStringLiteral("%1 %2 %3").arg(item.label, item.description, item.detail);
    // 对位基准 scoreFuzzy(target, query, queryLower, allowNonContiguousMatches)：
    // queryLower 由调用方预计算传入；命令面板沿用子序列跳字匹配。
    const int joined = base::scoreFuzzy(haystack, value, valueLower, true);
    const int byId = base::scoreFuzzy(item.id, value, valueLower, true);
    return qMax(joined, byId);
}

std::vector<IQuickPickItem> CommandsQuickAccessProvider::getPicks(const QString &rawValue) const
{
    std::vector<IQuickPickItem> all = getGlobalCommandPicks();
    // 对位基准 updatePickerItems：picker.value 仍含 ">" 前缀，匹配用的是去掉前缀后的查询串。
    const QString value = rawValue.startsWith(prefix()) ? rawValue.mid(prefix().size()) : rawValue;
    const QString query = value.trimmed();
    if (query.isEmpty())
        return all;

    const QString queryLower = query.toLower();
    std::vector<std::pair<int, IQuickPickItem>> scored;
    for (auto &item : all)
    {
        // 对位基准 alwaysShow：忽略匹配分数照常展示。
        if (item.alwaysShow)
        {
            scored.emplace_back(0, std::move(item));
            continue;
        }
        const int score = itemScore(item, query, queryLower);
        if (score > 0)
            scored.emplace_back(score, std::move(item));
    }

    // MRU 命中项排前（对位基准 commandHistory 加权），其余按分数降序且保持声明顺序。
    std::stable_sort(scored.begin(), scored.end(), [this](const auto &lhs, const auto &rhs) {
        const bool lhsRecent = m_commandHistory.contains(lhs.second.id);
        const bool rhsRecent = m_commandHistory.contains(rhs.second.id);
        if (lhsRecent != rhsRecent)
            return lhsRecent;
        return lhs.first > rhs.first;
    });

    std::vector<IQuickPickItem> result;
    result.reserve(scored.size());
    for (auto &entry : scored)
        result.push_back(std::move(entry.second));
    return result;
}

std::unique_ptr<IDisposable> CommandsQuickAccessProvider::provide(IQuickPick *picker, const CancellationToken &token,
                                                                  const IQuickAccessProviderRunOptions &options)
{
    Q_UNUSED(token);
    auto store = std::make_unique<base::DisposableStore>();
    if (!picker)
        return store;

    // 对位基准 provide()：picker.items 一次性给全集，filter 按输入值打分过滤
    // （基准 QuickPick.filter 由 provider 覆写成模糊打分，本仓同款经 setFilter 注入）。
    picker->setItems(quickinput::toQuickPickInputs(getGlobalCommandPicks()));
    picker->setFilter([this](const QString &value) { return quickinput::toQuickPickInputs(getPicks(value)); });

    store->add(picker
                   ->onDidAccept()([this, picker, options](const IQuickPickItem &item) {
                       if (!item.pickable)
                           return;
                       // 对位基准：handleAccept（本次打开专属回调）优先，否则执行命令。
                       if (options.handleAccept)
                       {
                           options.handleAccept(item, false);
                           return;
                       }
                       m_commandHistory.removeAll(item.id);
                       m_commandHistory.prepend(item.id);
                       if (m_commandHistory.size() > kCommandHistorySize)
                           m_commandHistory = m_commandHistory.mid(0, kCommandHistorySize);
                       if (m_commands)
                       {
                           QString error;
                           (void)m_commands->execute(item.id, &error);
                       }
                       picker->hide();
                   })
                   .release());

    return store;
}

} // namespace nextpilot::plotscope::workbench
