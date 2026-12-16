#pragma once

// quickInput.h —— 文件名与路径对位 VSCode src/vs/platform/quickinput/browser/quickInput.ts。
// 基准该文件同处 QuickInput(:153)/QuickPick(:524)/InputBox(:1182)/QuickWidget(:1327) 四个类；
// 本文件承载 QuickPick 实现（对位 :524），IQuickPick 契约在 common/quickInput.h（对位基准同名
// common 文件），UI 渲染交给 QuickInputController（对位 quickInputController.ts）。
// 过滤逻辑在本类内（可脱离 Qt 显示单测，对位基准 QuickPick 不直接持有 DOM）。

#include "platform/quickinput/common/quickInput.h"

#include <QString>
#include <memory>
#include <vector>

class QWidget;

namespace nextpilot::plotscope::quickinput {

class QuickInputController;

// 对位基准 QuickPick（quickInput.ts:524）：items / value / active / selected 的语义载体。
// setXxx 写入后立即刷新 controller（若在显示），并 fire 对应事件。
class QuickPick final : public IQuickPick
{
public:
    explicit QuickPick(QuickInputController *controller, bool useSeparators);
    ~QuickPick() override;

    // IQuickPick —— 属性写
    void setItems(const std::vector<QuickPickInput> &items) override;
    void setPlaceholder(const QString &placeholder) override;
    void setValue(const QString &value) override;
    void setSelectedItems(const std::vector<IQuickPickItem> &items) override;
    void setCanAcceptInBackground(bool can) override;
    void setMatchOnDescription(bool on) override;
    void setMatchOnLabel(bool on) override;
    void setMatchOnDetail(bool on) override;
    void setSortByLabel(bool on) override;
    void setFilterValue(std::function<QString(const QString &value)> filterValue) override;
    void setUseSeparators(bool on) override;
    void setTitle(const QString &title) override;
    void setHideInput(bool hide) override;
    void setButtons(const std::vector<IQuickInputButton> &buttons) override;
    void setAriaLabel(const QString &ariaLabel) override { m_ariaLabel = ariaLabel; }

    // IQuickPick —— 属性读
    std::vector<QuickPickInput> items() const override { return m_items; }
    QString value() const override { return m_value; }
    QString placeholder() const override { return m_placeholder; }
    std::vector<IQuickPickItem> selectedItems() const override { return m_selectedItems; }
    std::vector<IQuickPickItem> activeItems() const override { return m_activeItems; }
    bool canAcceptInBackground() const override { return m_canAcceptInBackground; }
    bool matchOnDescription() const override { return m_matchOnDescription; }
    bool matchOnLabel() const override { return m_matchOnLabel; }
    bool matchOnDetail() const override { return m_matchOnDetail; }
    bool sortByLabel() const override { return m_sortByLabel; }
    std::function<QString(const QString &value)> filterValue() const override { return m_filterValue; }
    bool useSeparators() const override { return m_useSeparators; }
    QString ariaLabel() const override { return m_ariaLabel; }
    IKeyMods keyMods() const override { return m_keyMods; }
    bool isVisible() const override;
    QString title() const override { return m_title; }
    bool hideInput() const override { return m_hideInput; }
    std::vector<IQuickInputButton> buttons() const override { return m_buttons; }

    // IQuickPick —— 事件
    foundation::Event<IQuickPickDidAcceptEvent> onDidAccept() override { return m_onDidAccept.event(); }
    foundation::Event<void> onDidHide() override { return m_onDidHide.event(); }
    foundation::Event<QString> onDidChangeValue() override { return m_onDidChangeValue.event(); }
    foundation::Event<std::vector<IQuickPickItem>> onDidChangeActive() override { return m_onDidChangeActive.event(); }
    foundation::Event<IQuickPickItemButtonEvent> onDidTriggerItemButton() override
    {
        return m_onDidTriggerItemButton.event();
    }
    foundation::Event<IQuickInputButton> onDidTriggerButton() override { return m_onDidTriggerButton.event(); }

    // IQuickPick —— 生命周期
    void show() override;
    void hide() override;
    void dispose() override;

    // --- controller 回调（由 QuickInputController 调用，非契约面）---
    // 按 filterValue(value) 过滤后的可见项（matchOnLabel / matchOnDescription / matchOnDetail
    // 决定参与匹配的字段；alwaysShow 项恒显示；separator 恒显示；sortByLabel 时按 label 升序）。
    std::vector<QuickPickInput> visibleItems() const;
    // 键盘：活动项上下移动（跳过 separator / pickable=false），返回新的活动项。
    const IQuickPickItem *moveActive(int delta);
    // 当前活动项；无可见项返回 nullptr。
    const IQuickPickItem *activeItem() const;
    // 触发项内按钮（controller 的按钮点击回调进来）。
    void triggerItemButton(const IQuickPickItem &item, const IQuickInputButton &button);
    // 触发窗口级按钮（controller 的标题行按钮点击进来）——fire onDidTriggerButton。
    void triggerButton(const IQuickInputButton &button);
    // accept：先发 onDidAccept（活动项或选中项），再 hide()（onDidHide）——对位基准时序。
    void accept(bool inBackground = false);
    // 由 controller 在 value 被编辑时调用（保持与 setValue 同一事件语义）。
    void setValueFromInput(const QString &value);

private:
    void refreshController();
    void resetActiveIfNeeded();
    // 可见且可选的项（指针指向 m_visibleItems 的元素，地址在下次 visibleItems() 前稳定）。
    std::vector<const IQuickPickItem *> visiblePickables() const;

    QuickInputController *m_controller;
    bool m_useSeparators = false;
    bool m_disposed = false;
    std::vector<QuickPickInput> m_items;
    QString m_value;
    QString m_placeholder;
    std::vector<IQuickPickItem> m_selectedItems;
    std::vector<IQuickPickItem> m_activeItems;
    // 当前可见项（对位基准：QuickPick 内部持有过滤产物，activeItems 从它取）。
    mutable std::vector<QuickPickInput> m_visibleItems;
    bool m_canAcceptInBackground = false;
    bool m_matchOnDescription = false;
    bool m_matchOnLabel = true;
    bool m_matchOnDetail = false;
    bool m_sortByLabel = true;
    QString m_title;
    bool m_hideInput = false;
    QString m_ariaLabel;
    IKeyMods m_keyMods = NO_KEY_MODS;
    std::vector<IQuickInputButton> m_buttons;
    // 对位基准 filterValue（默认恒等；provider 用来剥掉自己的前缀）。
    std::function<QString(const QString &value)> m_filterValue = [](const QString &value) { return value; };

    foundation::Emitter<IQuickPickDidAcceptEvent> m_onDidAccept;
    foundation::Emitter<void> m_onDidHide;
    foundation::Emitter<QString> m_onDidChangeValue;
    foundation::Emitter<std::vector<IQuickPickItem>> m_onDidChangeActive;
    foundation::Emitter<IQuickPickItemButtonEvent> m_onDidTriggerItemButton;
    foundation::Emitter<IQuickInputButton> m_onDidTriggerButton;
};

// 大小写不敏感的过滤谓词（可独立单测）：对位基准 QuickPick 的默认过滤。
// matchOnLabel / matchOnDescription / matchOnDetail 决定参与匹配的字段（基准同名字段）。
bool matchesQuickPickItem(const IQuickPickItem &item, const QString &value, bool matchOnLabel, bool matchOnDescription,
                          bool matchOnDetail);

} // namespace nextpilot::plotscope::quickinput
