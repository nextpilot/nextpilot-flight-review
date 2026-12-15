#include "platform/quickinput/browser/quickInput.h"

#include "platform/quickinput/browser/quickInputController.h"

#include <QRegularExpression>

namespace nextpilot::plotscope::quickinput {

bool matchesQuickPickItem(const IQuickPickItem &item, const QString &value, bool matchOnDescription)
{
    // 对位基准 QuickPick 默认过滤：大小写不敏感的包含匹配。
    // alwaysShow 项恒显示（基准 item.alwaysShow）。
    if (item.alwaysShow || value.isEmpty())
        return true;
    if (item.label.contains(value, Qt::CaseInsensitive))
        return true;
    if (item.id.contains(value, Qt::CaseInsensitive)) // 基准 QuickPick 默认也匹配 item.id
        return true;
    if (matchOnDescription && item.description.contains(value, Qt::CaseInsensitive))
        return true;
    if (matchOnDescription && item.detail.contains(value, Qt::CaseInsensitive))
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
    // 活动项必须是当前可见、可选项中的第一个；与基准 itemActivation.first 默认一致。
    const IQuickPickItem *cur = activeItem();
    if (!cur)
    {
        const auto vis = visibleItems();
        for (const auto &entry : vis)
            if (const auto *item = std::get_if<IQuickPickItem>(&entry))
            {
                if (!item->pickable)
                    continue;
                m_activeItems = {*item};
                m_onDidChangeActive.fire(m_activeItems);
                break;
            }
    }
}

void QuickPick::setItems(const std::vector<QuickPickInput> &items)
{
    m_items = items;
    // picked 项预置为选中（对位基准 item.picked）。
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
    std::vector<QuickPickInput> result;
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
        if (matchesQuickPickItem(item, m_value, m_matchOnDescription))
            result.push_back(entry);
    }
    return result;
}

const IQuickPickItem *QuickPick::activeItem() const
{
    if (m_activeItems.empty())
        return nullptr;
    // 在 m_items（成员容器、地址稳定）里查找，不能返回 visibleItems() 临时里的元素指针。
    for (const auto &entry : m_items)
        if (const auto *item = std::get_if<IQuickPickItem>(&entry))
            if (item->id == m_activeItems.front().id && item->pickable &&
                matchesQuickPickItem(*item, m_value, m_matchOnDescription))
                return item;
    return nullptr;
}

const IQuickPickItem *QuickPick::moveActive(int delta)
{
    // pickables 指向 m_items 的元素（地址稳定），不能用 visibleItems() 的临时拷贝。
    std::vector<const IQuickPickItem *> pickables;
    for (const auto &entry : m_items)
        if (const auto *item = std::get_if<IQuickPickItem>(&entry))
            if (item->pickable && matchesQuickPickItem(*item, m_value, m_matchOnDescription))
                pickables.push_back(item);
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
    (void)inBackground; // canAcceptInBackground 时 onDidAccept 载荷带 background 语义，本仓事件用同载荷。
    std::vector<IQuickPickItem> accepted;
    if (const auto *active = activeItem())
        accepted.push_back(*active);
    else
        accepted = m_selectedItems;
    for (const auto &item : accepted)
        m_onDidAccept.fire(item);
    // 对位基准：accept 内部先发 onDidAccept 再 hide()；canAcceptInBackground 时不 hide。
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
