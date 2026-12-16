#pragma once

// quickInput.h —— 对位 VSCode src/vs/platform/quickinput/common/quickInput.ts。
// 定义 IQuickInputService / IQuickPick / IQuickPickItem / IQuickInputButton 的 C++ 契约。
// OpenWithEditorPicker 直接建在 IQuickPick 上，不用 QInputDialog。
//
// 命名与语义严格照基准：字段用基准原名（label / description / detail / buttons /
// canAcceptInBackground / matchOnDescription / selectedItems / value ...），
// 事件用 foundation::Event<T>（对位 Event<T>），生命周期用 RAII（对位 IDisposable）。
// 基准 TS 联合类型 QuickPickInput<T> = T | IQuickPickSeparator 在 C++ 用
// std::variant 承载（见 minimal/AGENTS.md 豁免 6：语言差异只豁免实现形式）。

#include "base/common/event.h"
#include "base/common/uri.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

#include <QVariant>
#include <QString>
#include <functional>
#include <memory>
#include <optional>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::quickinput {

class IQuickAccessController;

// 对位基准 QuickInputButtonLocation（quickInput.ts）：按钮挂载位置。
enum class QuickInputButtonLocation
{
    Inline = 0,
    Input = 1,
    Title = 2
};

// 对位基准 IQuickInputButton（quickInput.ts:834）：iconClass / tooltip / label /
// alwaysVisible / location / toggle。
struct IQuickInputButton
{
    QString iconClass; // 图标名（本仓 Qt）：对位基准 iconClass/iconPath
    QString tooltip;
    QString label;
    bool alwaysVisible = false;
    QuickInputButtonLocation location = QuickInputButtonLocation::Title;
    // 对位基准 toggle?: { checked: boolean }：可切换按钮的当前状态。
    bool hasToggle = false;
    bool toggleChecked = false;
};

// 对位基准 IKeyMods（quickInput.ts:143）：accept 时按住的修饰键。
struct IKeyMods
{
    bool ctrlCmd = false;
    bool alt = false;
    bool shift = false;
    // 对位 isKeyModified(keyMods)。
    bool isKeyModified() const { return ctrlCmd || alt || shift; }
};

// 对位基准 NO_KEY_MODS。
inline const IKeyMods NO_KEY_MODS{};

// 对位基准 IQuickPickDidAcceptEvent（quickInput.ts:1006）：inBackground 表示
// 后台接受（面板保持打开）。
struct IQuickPickDidAcceptEvent
{
    bool inBackground = false;
};

// 对位基准 TriggerAction（browser/pickerQuickAccess.ts:26）：项内按钮触发后的落位动作。
// 基准声明在 browser 侧、经 IQuickPick<T> 泛型被项的子类型引用；本仓 IQuickPickItem 非泛型
// （见下 accept/trigger 注释），枚举前移到 common 供基础项引用（语言差异，成员与取值照基准）。
enum class TriggerAction
{
    NO_ACTION,      // Do nothing after the button was clicked.
    CLOSE_PICKER,   // Close the picker.
    REFRESH_PICKER, // Update the results of the picker.
    REMOVE_ITEM     // Remove the item from the picker.
};

// 对位基准 IQuickItem（quickInput.ts:35）+ IQuickPickItem（quickInput.ts:72）。
struct IQuickPickItem
{
    QString id;
    QString label;
    QString ariaLabel;
    QString description;
    QString detail; // IQuickPickItem.detail（第二行），基准 76
    QString tooltip;
    QString iconClass; // IQuickItem.iconClass，基准 quickInput.ts:45
    std::vector<IQuickInputButton> buttons;
    bool picked = false;     // IQuickPickItem.picked，基准 92
    bool alwaysShow = false; // IQuickPickItem.alwaysShow，基准 96
    bool pickable = true;    // IQuickPickItem.pickable，基准 100
    // 对位基准 IGotoLineQuickPickItem.lineNumber / column（gotoLineQuickAccess.ts:26/27）：
    // 基准靠 IQuickPick<T> 泛型让项携带 goto 目标，本仓项非泛型（同 accept/trigger 的语言差异），
    // 字段名与语义照基准。
    std::optional<int> lineNumber;
    std::optional<int> column;
    // 对位基准 IPickerQuickAccessItem.accept / trigger（browser/pickerQuickAccess.ts:44/57）：
    // 基准靠 IQuickPick<T extends IQuickPickItem> 泛型保住项的子类型字段，本仓 IQuickPickItem
    // 非泛型、setItems 与 onDidTriggerItemButton 只承载基础项类型，行为只能挂在基础项上，
    // 否则赋值进 QuickPickInput 时丢字段（语言差异，字段名与语义照基准）。
    std::function<void()> accept;
    std::function<TriggerAction(int buttonIndex)> trigger;
};

// 对位基准 IQuickPickSeparator（quickInput.ts:106）：useSeparators 时的分隔项。
struct IQuickPickSeparator
{
    QString type = QStringLiteral("separator");
    QString id;
    QString label;
    QString description;
    QString tooltip;
    std::vector<IQuickInputButton> buttons;
};

// 对位基准 QuickPickInput<T>（quickInput.ts:30）。
using QuickPickInput = std::variant<IQuickPickItem, IQuickPickSeparator>;

// 纯候选数组 → QuickPickInput 数组：基准 provider 直接赋 picker.items = [IQuickPickItem]，
// C++ setItems 收的是 variant 承载的联合类型，故由本适配函数补齐（语言差异，非新契约）。
inline std::vector<QuickPickInput> toQuickPickInputs(std::vector<IQuickPickItem> items)
{
    std::vector<QuickPickInput> result;
    result.reserve(items.size());
    for (auto &item : items)
        result.emplace_back(std::move(item));
    return result;
}

// 对位基准 IQuickPickItemButtonEvent<T>（quickInput.ts:885）：button + item——
// 齿轮「Configure default editor」据此拿到 button.id / item.id。
struct IQuickPickItemButtonEvent
{
    IQuickInputButton button;
    IQuickPickItem item;
};

// 对位基准 IQuickPick（quickInput.ts:523）的 C++ 最小契约。字段写/读后立即作用于 UI；
// 事件 fire 时机与基准一致：onDidAccept 在 accept 时，onDidHide 在 hide 时，
// onDidChangeValue 在 value 变化时，onDidChangeActive 在 activeItems 变化时，
// onDidTriggerItemButton 在项内按钮点击时。
class IQuickPick
{
public:
    virtual ~IQuickPick() = default;

    // ---- 可写属性（写入立即生效，对位基准同名字段）----
    virtual void setItems(const std::vector<QuickPickInput> &items) = 0;
    virtual void setPlaceholder(const QString &placeholder) = 0;
    virtual void setValue(const QString &value) = 0;
    virtual void setSelectedItems(const std::vector<IQuickPickItem> &items) = 0;
    virtual void setCanAcceptInBackground(bool can) = 0;
    virtual void setMatchOnDescription(bool on) = 0;
    virtual void setUseSeparators(bool on) = 0;
    // 对位基准 QuickPick.filterValue（quickInput.ts:530）：把输入值改造后再用于过滤
    // （自出候选的 provider 用它剥掉自己的前缀），默认恒等。
    virtual void setFilterValue(std::function<QString(const QString &value)> filterValue) = 0;
    virtual std::function<QString(const QString &value)> filterValue() const = 0;
    // 对位基准 matchOnLabel / matchOnDetail / sortByLabel（quickInput.ts:695/683/712）：
    // 默认 label 参与匹配、按 label 排序；自出候选的 provider 会把三者一并关掉。
    virtual void setMatchOnLabel(bool on) = 0;
    virtual bool matchOnLabel() const = 0;
    virtual void setMatchOnDetail(bool on) = 0;
    virtual bool matchOnDetail() const = 0;
    virtual void setSortByLabel(bool on) = 0;
    virtual bool sortByLabel() const = 0;
    // 对位基准 QuickPick.title（quickInput.ts:200）：QuickPick 面板标题行，空串不显示。
    virtual void setTitle(const QString &title) = 0;
    // 对位基准 QuickPick.hideInput（quickInput.ts:855）：隐藏输入框——Customize Layout
    // 这类"面板即菜单"的 QuickPick 无过滤语义，基准固定 hideInput=true。
    virtual void setHideInput(bool hide) = 0;
    // 对位基准 QuickPick.buttons（quickInput.ts:286）：窗口级按钮行（标题行右侧），
    // 与项内 buttons 不同；点击经 onDidTriggerButton 上抛（quickInput.ts:200）。
    virtual void setButtons(const std::vector<IQuickInputButton> &buttons) = 0;

    // ---- 只读回（测试/消费方）----
    virtual std::vector<QuickPickInput> items() const = 0;
    virtual QString value() const = 0;
    virtual QString placeholder() const = 0;
    virtual std::vector<IQuickPickItem> selectedItems() const = 0;
    // 对位基准 IQuickPick.activeItems（quickInput.ts:266）：当前活动项（0 或 1 项）。
    virtual std::vector<IQuickPickItem> activeItems() const = 0;
    virtual bool canAcceptInBackground() const = 0;
    virtual bool matchOnDescription() const = 0;
    virtual bool useSeparators() const = 0;
    virtual bool isVisible() const = 0;
    virtual QString title() const = 0;
    virtual bool hideInput() const = 0;
    virtual std::vector<IQuickInputButton> buttons() const = 0;

    // ---- 事件（对位基准 Event<T> 同名字段）----
    // 对位基准 onDidAccept: Event<IQuickPickDidAcceptEvent>（quickInput.ts:1063）。
    virtual foundation::Event<IQuickPickDidAcceptEvent> onDidAccept() = 0;
    // 对位基准 ariaLabel（quickInput.ts:1042）：面板的屏幕阅读器标签。
    virtual void setAriaLabel(const QString &ariaLabel) = 0;
    virtual QString ariaLabel() const = 0;
    // 对位基准 keyMods（quickInput.ts:1092）：最近一次 accept 的修饰键状态。
    virtual IKeyMods keyMods() const = 0;
    virtual foundation::Event<void> onDidHide() = 0;
    virtual foundation::Event<QString> onDidChangeValue() = 0;
    virtual foundation::Event<std::vector<IQuickPickItem>> onDidChangeActive() = 0;
    virtual foundation::Event<IQuickPickItemButtonEvent> onDidTriggerItemButton() = 0;
    // 对位基准 QuickPick.onDidTriggerButton（quickInput.ts:345）：窗口级按钮点击。
    virtual foundation::Event<IQuickInputButton> onDidTriggerButton() = 0;

    // ---- 生命周期 ----
    virtual void show() = 0;
    virtual void hide() = 0;
    virtual void dispose() = 0;
};

// 对位基准 IQuickInputService（quickInput.ts:967）的 C++ 最小面：
// createQuickPick —— 核心入口；pick —— 一次性选择。
class IQuickInputService
{
public:
    virtual ~IQuickInputService() = default;

    // createQuickPick(options?: { useSeparators: boolean })：对位基准 1017-1018 重载。
    virtual std::unique_ptr<IQuickPick> createQuickPick(bool useSeparators = false) = 0;

    // 对位基准 config.quickInput.alignment（quickInputActions.ts alignQuickInputTop/Center
    // 改写配置）：QuickPick overlay 显示位置 Top（默认）或 Center。状态归 service。
    virtual void setCentered(bool on) = 0;
    virtual bool isCentered() const = 0;

    // pick(picks, options?)：对位基准 IPickOptions 的 placeHolder / title / canPickMany / matchOnDescription。
    // canPickMany=true 时返回全部选中项；用户取消返回空。
    struct PickOptions
    {
        QString placeHolder;
        QString title;
        bool canPickMany = false;
        bool matchOnDescription = false;
    };
    virtual std::vector<IQuickPickItem> pick(const std::vector<QuickPickInput> &picks, const PickOptions &options) = 0;
    // 对位基准 options? 可选重载。
    std::vector<IQuickPickItem> pick(const std::vector<QuickPickInput> &picks) { return pick(picks, PickOptions{}); }

    // 对位基准 quickInput.ts:967 IQuickInputService.quickAccess：快速访问调度面。
    virtual IQuickAccessController &quickAccess() = 0;
};

// 服务标识（对位基准 IQuickInputService 的 ServiceIdentifier；本仓 Extensions 命名约定）。
// === 以下逐项对位 quickinput/common/quickInput.ts 具名契约 ===
// IMatch/ThemeColor/ResolvedKeybinding/IItemAccessor 等本仓未建模，用 QVariant 承载字段位置。

// quickInput.ts:21 IQuickItemHighlights。
struct IQuickItemHighlights
{
    QVariant label; // IMatch[]
    std::optional<QVariant> description;
};

// quickInput.ts:26 IQuickPickItemHighlights extends IQuickItemHighlights。
struct IQuickPickItemHighlights : IQuickItemHighlights
{
    std::optional<QVariant> detail;
};

// quickInput.ts:35 IQuickItem（本仓 IQuickPickItem 已含其字段，此为基准独立具名）。
struct IQuickItem
{
    std::optional<QString> id;
    QString label;
    std::optional<QString> ariaLabel;
    std::optional<QString> description;
    std::optional<bool> italic;
    std::optional<bool> strikethrough;
    std::optional<QStringList> iconClasses;
    QVariant iconPath; // { dark: URI; light?: URI }
    std::optional<QString> iconClass;
    QVariant iconColor; // ThemeColor
    std::optional<IQuickItemHighlights> highlights;
    QVariant buttons; // IQuickInputButton[]
    std::optional<bool> disabled;
};

// quickInput.ts:131 IQuickNavigateConfiguration。
struct IQuickNavigateConfiguration
{
    QVariant keybindings; // ResolvedKeybinding[]
};

// quickInput.ts:135 IPickOptions。
struct IPickOptions
{
    std::optional<QString> title;
    std::optional<QString> placeHolder;
    std::optional<QString> prompt;
    std::optional<bool> canPickMany;
    std::optional<bool> ignoreFocusLost;
    std::optional<bool> isCappedAt;
    std::optional<QVariant> matchOnDescription;
    std::optional<QVariant> matchOnDetail;
    QVariant activeItem; // T | undefined
};

// quickInput.ts:227 IInputOptions。
struct IInputOptions
{
    std::optional<QString> title;
    std::optional<QString> value;
    std::optional<QList<int>> valueSelection; // [number, number]
    std::optional<QString> prompt;
    std::optional<QString> placeHolder;
    std::optional<bool> password;
    std::optional<bool> ignoreFocusLost;
    QVariant validateInput; // (input) => Promise<...>
    QVariant anchor;
    QString anchorPosition; // 'above' | 'overlay'
};

// quickInput.ts:282 QuickInputHideReason。
enum class QuickInputHideReason
{
    Blur = 1,
    Gesture,
    Other
};

// quickInput.ts:300 IQuickInputHideEvent。
struct IQuickInputHideEvent
{
    QuickInputHideReason reason = QuickInputHideReason::Other;
};

// quickInput.ts:307 QuickInputType（const enum）。
enum class QuickInputType
{
    QuickPick,
    InputBox,
    QuickWidget,
    QuickTree
};

// quickInput.ts:317 IQuickInput extends IDisposable（方法面，轻量签名承载）。
class IQuickInput
{
public:
    virtual ~IQuickInput() = default;
    virtual QuickInputType type() const = 0;
    virtual void show() = 0;
    virtual void hide() = 0;
    virtual void dispose() = 0;
};

// quickInput.ts:423 IQuickWidget extends IQuickInput。
class IQuickWidget : public IQuickInput
{
public:
    ~IQuickWidget() override = default;
    virtual void widget(QVariant *out) const = 0;
};

// quickInput.ts:436 IQuickPickWillAcceptEvent。
struct IQuickPickWillAcceptEvent
{
    std::function<void()> veto;
};

// quickInput.ts:459 ItemActivation。
enum class ItemActivation
{
    NONE,
    FIRST,
    SECOND,
    LAST
};

// quickInput.ts:481 QuickPickFocus。
enum class QuickPickFocus
{
    First = 1,
    Second,
    Last,
    Next,
    Previous,
    NextPage,
    PreviousPage,
    NextSeparator,
    PreviousSeparator
};

// quickInput.ts:877 IQuickInputButtonWithToggle extends IQuickInputButton。
struct IQuickInputButtonWithToggle
{
    struct Toggle
    {
        bool checked = false;
    } toggle;
};

// quickInput.ts:899 IQuickPickSeparatorButtonEvent。
struct IQuickPickSeparatorButtonEvent
{
    QVariant button; // IQuickInputButton
    IQuickPickSeparator separator;
};

// quickInput.ts:914 IQuickPickItemButtonContext extends IQuickPickItemButtonEvent。
struct IQuickPickItemButtonContext
{
    QVariant button;
    QVariant item; // IQuickPickItem
    std::function<void()> removeItem;
};

// quickInput.ts:926 IQuickPickItemWithResource = IQuickPickItem & { resource?: URI }。
struct IQuickPickItemWithResource
{
    IQuickPickItem item;
    std::optional<foundation::URI> resource;
};

// quickInput.ts:928 QuickPickItemScorerAccessor implements IItemAccessor。
class QuickPickItemScorerAccessor
{
public:
    struct Options
    {
        std::optional<bool> skipDescription;
        std::optional<bool> skipPath;
    };
    explicit QuickPickItemScorerAccessor(std::optional<Options> options = std::nullopt) : m_options(std::move(options))
    {
    }
    QString getItemLabel(const IQuickPickItemWithResource &item) const { return item.item.label; }

private:
    std::optional<Options> m_options;
};

// quickInput.ts:965 QuickInputAlignment = 'top' | 'center' | 'custom'。
enum class QuickInputAlignment
{
    Top,
    Center,
    Custom
};

// quickInput.ts:754 IInputBox extends IQuickInput。
class IInputBox : public IQuickInput
{
public:
    ~IInputBox() override = default;
    virtual QString value() const = 0;
    virtual void value(const QString &v) = 0;
};

// quickInput.ts:1091 IQuickTree extends IQuickInput。
class IQuickTree : public IQuickInput
{
public:
    ~IQuickTree() override = default;
    virtual QVariant treeData() const = 0;
};

// quickInput.ts:1242 IQuickTreeItem extends IQuickItem。
struct IQuickTreeItem : IQuickItem
{
    QVariant checked; // boolean | 'mixed'
};

// quickInput.ts:1272 IQuickTreeCheckboxEvent。
struct IQuickTreeCheckboxEvent
{
    QVariant item;    // IQuickTreeItem
    QVariant checked; // boolean | 'mixed'
};

// quickInput.ts:1288 IQuickTreeItemButtonEvent。
struct IQuickTreeItemButtonEvent
{
    QVariant button;
    QVariant item; // IQuickTreeItem
};

namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<IQuickInputService> QuickInputService{
    "quickInputService"};
} // namespace Extensions

} // namespace nextpilot::plotscope::quickinput
