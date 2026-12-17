#pragma once

// pickerQuickAccess.h —— 对位 VSCode src/vs/platform/quickinput/browser/pickerQuickAccess.ts：
// TriggerAction / PickerQuickAccessPick（基准 IPickerQuickAccessItem）/
// IPickerQuickAccessProviderOptions / PickerQuickAccessProvider。
// 自己出候选的 provider 的基类，职责与基准逐条对应：
//   - 关掉 picker 自带的 label/description/detail 匹配与 label 排序，候选与顺序由 provider 定；
//   - 把 picker.filterValue 设成剥掉本 provider 前缀，更新时按 value 去掉前缀后 trim 取候选；
//   - 空结果时给 noResultsPick 占位；
//   - accept 先 hide() 再结算（runOptions.handleAccept 优先，其次 pick 项自己的 accept）；
//   - 项内按钮按 TriggerAction 结算（关面板 / 重取 / 移除该项）。
// 未实现（如实标注）：基准的 Promise 慢速候选（FastAndSlowPicks / mergeDelay / busy）
// 与后台接受（inBackground 手势）—— 本仓 quick input 没有异步候选与后台接受面。

#include "base/common/cancellation.h"
#include "base/common/lifecycle.h"
#include "platform/quickinput/common/quickAccess.h"
#include "platform/quickinput/common/quickInput.h"

#include <QString>
#include <functional>
#include <memory>
#include <optional>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::quickinput {

// 对位基准 pickerQuickAccess.ts:26 `export enum TriggerAction`：项内按钮触发后的落位动作。
// 基准声明在本文件（browser 侧），故枚举本体落此处；common/quickInput.h 只留前置声明
// 给 IQuickPickItem.trigger 的返回类型。
enum class TriggerAction
{
    NO_ACTION,      // Do nothing after the button was clicked.
    CLOSE_PICKER,   // Close the picker.
    REFRESH_PICKER, // Update the results of the picker.
    REMOVE_ITEM     // Remove the item from the picker.
};

// 对位基准 pickerQuickAccess.ts:36 IPickerQuickAccessItem extends IQuickPickItem。
struct IPickerQuickAccessItem : IQuickPickItem
{
    std::function<void(const IKeyMods &, const QVariant &)> accept;
    std::function<QVariant(int, const IKeyMods &)> trigger;
    std::function<void(const IKeyMods &, const QVariant &)> attach;
};

// 对位基准 pickerQuickAccess.ts:72 IPickerQuickAccessSeparator extends IQuickPickSeparator。
struct IPickerQuickAccessSeparator : IQuickPickSeparator
{
    std::function<QVariant(int, const IKeyMods &)> trigger;
};

using nextpilot::plotscope::base::IDisposable;
using nextpilot::plotscope::foundation::CancellationToken;
// 对位基准 IQuickAccessProvider（common/quickAccess.ts:120）：本仓声明在 workbench 命名空间
// （契约层归位尚未覆盖到它），这里按基准的持有关系直接继承，不再自造一层接口。
using nextpilot::plotscope::workbench::IQuickAccessProvider;
// 对位基准 Pick<T> = T | IQuickPickSeparator（pickerQuickAccess.ts:104）。
using Pick = QuickPickInput;
// 对位基准 Picks<T> = readonly Pick<T>[] | PicksWithActive<T>（pickerQuickAccess.ts:106）：
// PicksWithActive 承载 active 项，本仓 picker 用 selectedItems 表达同一语义（语言差异）。
using Picks = std::vector<Pick>;

// 对位基准 IPickerQuickAccessProviderOptions。
struct IPickerQuickAccessProviderOptions
{
    bool canAcceptInBackground = false;
    // 空结果占位：固定项或按输入生成的项（基准两者取其一）。
    std::optional<IQuickPickItem> noResultsPick;
    std::function<IQuickPickItem(const QString &filter)> noResultsPickFn;
    bool shouldSkipTrimPickFilter = false;
};

class PickerQuickAccessProvider : public IQuickAccessProvider
{
public:
    explicit PickerQuickAccessProvider(QString prefix, IPickerQuickAccessProviderOptions options = {});

    QString prefix() const override { return m_prefix; }
    std::unique_ptr<IDisposable> provide(IQuickPick *picker, const CancellationToken &token,
                                         const IQuickAccessProviderRunOptions &options) override;

protected:
    // 对位基准 _getPicks(filter, disposables, token, runOptions)：
    // filter 已由基类去掉前缀并 trim，候选的选择、过滤与排序都在实现里做。
    virtual Picks getPicks(const QString &filter, const IQuickAccessProviderRunOptions &runOptions) = 0;

    const IPickerQuickAccessProviderOptions &providerOptions() const { return m_options; }

private:
    QString m_prefix;
    IPickerQuickAccessProviderOptions m_options;
};

// 取数函数签名：对位基准里各 provider 子类实现的 _getPicks(filter, disposables, token, runOptions)，
// 本仓以闭包注入同签名（前缀、picker 生命周期仍由基类 PickerQuickAccessProvider 拥有）。
using PickerPicksFn = std::function<Picks(const QString &filter, const IQuickAccessProviderRunOptions &runOptions)>;

} // namespace nextpilot::plotscope::quickinput
