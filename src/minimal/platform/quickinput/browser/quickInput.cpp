#include "platform/quickinput/browser/quickInput.h"

#include "platform/quickinput/browser/quickInputController.h"

#include <QRegularExpression>
#include <algorithm>

namespace nextpilot::plotscope::quickinput {

bool matchesQuickPickItem(const IQuickPickItem &item, const QString &value, bool matchOnLabel, bool matchOnDescription,
                          bool matchOnDetail)
{
    // 对位基准 QuickPick 默认过滤：大小写不敏感的包含匹配。
    // alwaysShow 项恒显示（基准 item.alwaysShow）。
    if (item.alwaysShow || value.isEmpty())
        return true;
    // 本仓过滤面把 id 一并计入（与 label 同档）：picker/quickaccess 的候选多以稳定
    // id 命名，用户按 id 片段检索是既有契约；matchOnLabel 控制这一整档文本匹配。
    if (matchOnLabel && item.id.contains(value, Qt::CaseInsensitive))
        return true;
    if (matchOnLabel && item.label.contains(value, Qt::CaseInsensitive))
        return true;
    if (matchOnDescription && item.description.contains(value, Qt::CaseInsensitive))
        return true;
    if (matchOnDetail && item.detail.contains(value, Qt::CaseInsensitive))
        return true;
    return false;
}

QuickPick::QuickPick(QuickInputController *controller, bool useSeparators)
    : m_controller(controller), m_useSeparators(useSeparators)
{
}

QuickPick::~QuickPick() { dispose(); }

void QuickPick::refreshController()
{
    if (m_controller && !m_disposed)
        m_controller->onQuickPickChanged(this);
}

void QuickPick::resetActiveIfNeeded()
{
    // 活动项优先取可见可选项里被标记 picked 的项（对位基准 pick()：picked 项写进
    // activeItems，一次性选择结算到它）；没有 picked 项时退回第一个可见可选项
    // （基准 itemActivation.first 默认）。
    const IQuickPickItem *cur = activeItem();
    if (!cur)
    {
        const auto vis = visibleItems();
        const IQuickPickItem *fallback = nullptr;
        for (const auto &entry : vis)
            if (const auto *item = std::get_if<IQuickPickItem>(&entry))
            {
                if (!item->pickable)
                    continue;
                if (item->picked)
                {
                    m_activeItems = {*item};
                    m_onDidChangeActive.fire(m_activeItems);
                    return;
                }
                if (!fallback)
                    fallback = item;
            }
        if (fallback)
        {
            m_activeItems = {*fallback};
            m_onDidChangeActive.fire(m_activeItems);
        }
    }
}

void QuickPick::setItems(const std::vector<QuickPickInput> &items)
{
    m_items = items;
    // picked 项预置为选中（对位基准 item.picked）；活动项由 resetActiveIfNeeded
    // 统一取 picked 项（pick() 结算到它），不选排序后的第一项。
    m_selectedItems.clear();
    for (const auto &entry : m_items)
        if (const auto *item = std::get_if<IQuickPickItem>(&entry))
            if (item->picked && item->pickable)
                m_selectedItems.push_back(*item);
    m_activeItems.clear();
    resetActiveIfNeeded();
    refreshController();
}

void QuickPick::setPlaceholder(const QString &placeholder)
{
    m_placeholder = placeholder;
    refreshController();
}

void QuickPick::setValue(const QString &value)
{
    if (m_value == value)
        return;
    m_value = value;
    m_onDidChangeValue.fire(value);
    m_activeItems.clear();
    resetActiveIfNeeded();
    refreshController();
}

void QuickPick::setValueFromInput(const QString &value)
{
    // hideInput=true 时无输入语义（对位基准：input 框不渲染，不接受过滤值）。
    if (m_hideInput)
        return;
    setValue(value);
}

void QuickPick::setSelectedItems(const std::vector<IQuickPickItem> &items)
{
    m_selectedItems = items;
    refreshController();
}

void QuickPick::setCanAcceptInBackground(bool can) { m_canAcceptInBackground = can; }
void QuickPick::setMatchOnDescription(bool on)
{
    m_matchOnDescription = on;
    m_activeItems.clear();
    resetActiveIfNeeded();
    refreshController();
}
void QuickPick::setUseSeparators(bool on)
{
    m_useSeparators = on;
    refreshController();
}
void QuickPick::setTitle(const QString &title)
{
    // 对位基准 QuickPick.title setter（quickInput.ts:200）：写属性 + 刷新 UI。
    m_title = title;
    refreshController();
}
void QuickPick::setHideInput(bool hide)
{
    // 对位基准 QuickPick.hideInput setter：hideInput=true 时输入框不显示、value 恒空。
    m_hideInput = hide;
    if (hide && !m_value.isEmpty())
        m_value.clear();
    refreshController();
}
void QuickPick::setButtons(const std::vector<IQuickInputButton> &buttons)
{
    // 对位基准 QuickPick.buttons setter（quickInput.ts:286）。
    m_buttons = buttons;
    refreshController();
}

std::vector<QuickPickInput> QuickPick::visibleItems() const
{
    // 对位基准 QuickPick.value setter → ui.list.filter(filterValue(value))：
    // 过滤值先经 filterValue 改造（provider 用它剥掉自己的前缀），参与匹配的字段由
    // matchOnLabel / matchOnDescription / matchOnDetail 决定，sortByLabel 决定段内排序。
    const QString filterText = m_filterValue ? m_filterValue(m_value) : m_value;
    // 对位基准 QuickPick.updateOptions：三个 matchOn* 全关时 list.filter 置空（不过滤），
    // 列表原样显示 provider 给的候选——自出候选的 provider 关掉匹配就是为了让候选与顺序
    // 完全由自己决定（pickerQuickAccess.ts:127）。
    const bool filterEnabled = m_matchOnLabel || m_matchOnDescription || m_matchOnDetail;
    std::vector<QuickPickInput> result;
    result.reserve(m_items.size());
    for (const auto &entry : m_items)
    {
        if (const auto *sep = std::get_if<IQuickPickSeparator>(&entry))
        {
            // separator 只在 useSeparators 时显示，且不参与过滤。
            if (m_useSeparators)
                result.push_back(entry);
            continue;
        }
        const auto &item = std::get<IQuickPickItem>(entry);
        if (!filterEnabled ||
            matchesQuickPickItem(item, filterText, m_matchOnLabel, m_matchOnDescription, m_matchOnDetail))
            result.push_back(entry);
    }
    if (m_sortByLabel && !filterText.isEmpty())
    {
        // 对位基准 quickInputList.ts:803-808 sorter.compare：!sortByLabel ||
        // !lastQueryString → return 0——空查询串不排序（pick 场景保持 items 原序，
        // 活动项 = 第一个可见项）。
        // separator 是分组边界：只在相邻两个 separator 之间的连续项里按 label 排序。
        auto begin = result.begin();
        while (begin != result.end())
        {
            auto end = begin;
            while (end != result.end() && std::holds_alternative<IQuickPickItem>(*end))
                ++end;
            std::stable_sort(begin, end, [](const QuickPickInput &lhs, const QuickPickInput &rhs) {
                return std::get<IQuickPickItem>(lhs).label.localeAwareCompare(std::get<IQuickPickItem>(rhs).label) < 0;
            });
            begin = end == result.end() ? end : std::next(end);
        }
    }
    m_visibleItems = std::move(result);
    return m_visibleItems;
}

std::vector<const IQuickPickItem *> QuickPick::visiblePickables() const
{
    // 可见项由 QuickPick 自己持有（对位基准：过滤产物在 QuickPick 内部，activeItems 从中取）。
    // provider 经 items 给出的候选与过滤结果都在本缓存里，指针取自缓存元素。
    (void)visibleItems();
    std::vector<const IQuickPickItem *> out;
    for (const auto &entry : m_visibleItems)
        if (const auto *item = std::get_if<IQuickPickItem>(&entry))
            if (item->pickable)
                out.push_back(item);
    return out;
}

void QuickPick::setMatchOnLabel(bool on)
{
    m_matchOnLabel = on;
    m_activeItems.clear();
    resetActiveIfNeeded();
    refreshController();
}

void QuickPick::setMatchOnDetail(bool on)
{
    m_matchOnDetail = on;
    m_activeItems.clear();
    resetActiveIfNeeded();
    refreshController();
}

void QuickPick::setSortByLabel(bool on)
{
    m_sortByLabel = on;
    refreshController();
}

void QuickPick::setFilterValue(std::function<QString(const QString &value)> filterValue)
{
    m_filterValue = std::move(filterValue);
    m_activeItems.clear();
    resetActiveIfNeeded();
    refreshController();
}

const IQuickPickItem *QuickPick::activeItem() const
{
    if (m_activeItems.empty())
        return nullptr;
    // 在可见可选项里按 id 查找：visiblePickables 回查 m_items，地址稳定。
    for (const IQuickPickItem *item : visiblePickables())
        if (item->id == m_activeItems.front().id)
            return item;
    return nullptr;
}

const IQuickPickItem *QuickPick::moveActive(int delta)
{
    const std::vector<const IQuickPickItem *> pickables = visiblePickables();
    if (pickables.empty())
        return nullptr;

    int index = -1;
    if (m_activeItems.size() == 1)
        for (int i = 0; i < static_cast<int>(pickables.size()); ++i)
            if (pickables[i]->id == m_activeItems.front().id)
            {
                index = i;
                break;
            }
    int next = index + delta;
    if (next < 0)
        next = 0;
    if (next >= static_cast<int>(pickables.size()))
        next = static_cast<int>(pickables.size()) - 1;
    m_activeItems = {*pickables[next]};
    m_onDidChangeActive.fire(m_activeItems);
    refreshController();
    return pickables[next];
}

void QuickPick::triggerItemButton(const IQuickPickItem &item, const IQuickInputButton &button)
{
    m_onDidTriggerItemButton.fire(IQuickPickItemButtonEvent{button, item});
}

void QuickPick::triggerButton(const IQuickInputButton &button)
{
    // 对位基准 quickInput.ts onDidTriggerButton fire：窗口级按钮（Restore Defaults / Close）。
    m_onDidTriggerButton.fire(button);
}

void QuickPick::accept(bool inBackground)
{
    // 对位基准 accept(inBackground)：先发 onDidAccept({inBackground})（载荷只带后台标志，
    // 选中项由订阅方从 selectedItems/activeItem 取），再按 canAcceptInBackground 决定是否 hide()。
    m_onDidAccept.fire(IQuickPickDidAcceptEvent{inBackground});
    if (!m_canAcceptInBackground)
        hide();
}

void QuickPick::show()
{
    if (m_disposed || !m_controller)
        return;
    resetActiveIfNeeded();
    m_controller->showQuickPick(this);
}

void QuickPick::hide()
{
    if (m_disposed || !m_controller)
        return;
    if (!m_controller->isShowing(this))
        return;
    m_controller->hideQuickPick(this);
    m_onDidHide.fire();
}

bool QuickPick::isVisible() const { return m_controller && m_controller->isShowing(this); }

void QuickPick::dispose()
{
    if (m_disposed)
        return;
    if (m_controller && m_controller->isShowing(this))
        m_controller->hideQuickPick(this);
    m_disposed = true;
    m_onDidAccept.dispose();
    m_onDidHide.dispose();
    m_onDidChangeValue.dispose();
    m_onDidChangeActive.dispose();
    m_onDidTriggerItemButton.dispose();
}

} // namespace nextpilot::plotscope::quickinput
