#pragma once

// 对位 VSCode `src/vs/base/browser/ui/actionbar/actionbar.ts:67 ActionBar extends Disposable
// implements IActionRunner`：有状态动作栏容器，持有动作视图项集合，提供
// push/pull/clear/hasAction/getAction/getContainer/dispose + onDidRun/onWillRun/onDidBlur/onDidCancel。
//
// C++ 承载（语言差异，不破坏基准契约）：
//   - 基准的 IActionViewItem 在 Qt 里由 QAction 承载（QAction 同时是动作数据 + 可挂载到
//     QWidget/SARibbonBar 的视图项），故 `_viewItems: IActionViewItem[]` → `QList<QAction*>`。
//   - 基准事件 Event<T> → Qt signal（QObject 发射），AUTOMOC 已开启。
//   - 基准 Disposable → QObject 析构中 clear()（dispose 语义）。
//   - DOM 专属的焦点导航/ARIA/hoverDelegate/getWidth/getHeight 在 QAction 层无对应实体，
//     未实现，不立空壳。
//
// IAction 仍是纯数据（base/common/actions.h）；QAction 创建/同步归本类（基准 ActionViewItem.render）。

#include "base/common/actions.h"  // IAction
#include "base/common/keyCodes.h" // KeyCode（ActionTrigger.keys）

#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariant>

class QAction;

namespace nextpilot::plotscope::base {

// 对位 actionbar.ts:33 `export const enum ActionsOrientation`。
enum class ActionsOrientation
{
    HORIZONTAL,
    VERTICAL,
};

// 对位 actionbar.ts:38 `export interface ActionTrigger`。
struct ActionTrigger
{
    QList<KeyCode> keys;  // 基准 `keys?: KeyCode[]`
    bool keyDown = false; // 基准 `keyDown: boolean`（必填）
};

// 对位 actionbar.ts:43 `export interface IActionBarOptions`。
// 承载 orientation / context / ariaLabel / ariaRole / triggerKeys / focusOnlyEnabledItems。
// 未承载（DOM/hover 专属，QAction 层无对应实体，不立空壳）：actionViewItemProvider、
// hoverDelegate、allowContextMenu、preventLoopNavigation、highlightToggledItems。
struct IActionBarOptions
{
    ActionsOrientation orientation = ActionsOrientation::HORIZONTAL; // actionbar.ts:117 默认 HORIZONTAL
    QVariant context;                                                // 基准 `context?: unknown`
    QString ariaLabel;
    QString ariaRole;
    // actionbar.ts:118-121 默认值：keys = [Enter, Space]，keyDown = false
    ActionTrigger triggerKeys{{KeyCode::Enter, KeyCode::Space}, false};
    bool focusOnlyEnabledItems = false;
};

// 对位 actionbar.ts:63 `export interface IActionOptions extends IActionViewItemOptions`：
// 只取 index（IActionViewItemOptions 是 DOM/hover 专属字段，未承载）。
struct IActionOptions
{
    int index = -1; // -1 = 追加到末尾；>=0 = 插入到该位置（对位 push 的 options.index）
};

class ActionBar : public QObject
{
    Q_OBJECT

public:
    // 对位基准 `new ActionBar(container, options)`（actionbar.ts:112）。container 是动作挂载的
    // 宿主 widget（QWidget/SARibbonBar），本类不拥有它——所有权仍归宿主窗口。可为 nullptr。
    explicit ActionBar(QObject *container = nullptr, const IActionBarOptions &options = {}, QObject *parent = nullptr);
    ~ActionBar() override;

    // 对位基准 `this.options`（actionbar.ts:115）与 `_orientation` / `_triggerKeys`（117-121）。
    const IActionBarOptions &options() const { return m_options; }
    ActionsOrientation orientation() const { return m_options.orientation; }
    const ActionTrigger &triggerKeys() const { return m_options.triggerKeys; }

    // 对位基准 `get viewItems(): readonly IActionViewItem[]`（actionbar.ts:83）。
    // QAction parent 归宿主，宿主先析构时 QPointer 自动置空，账本不解引用悬垂指针。
    QList<QAction *> viewItems() const;
    // 对位基准 `isEmpty()`（actionbar.ts:448 clear 内部调用）。
    bool isEmpty() const { return m_viewItems.isEmpty(); }
    // 基准通过 viewItems.length 计数；C++ 提供等价 count()。
    int count() const { return m_viewItems.size(); }

    // 对位基准 `push(arg, options)`（actionbar.ts:353）：创建 QAction（render IAction）、加入集合，
    // 返回该 QAction 供调用方按宿主方式挂载（SARibbonPanel/QToolBar）。单一 IAction 形态。
    QAction *push(const IAction &item, const IActionOptions &options = {});
    // 批量形态（对位 `push(ReadonlyArray<IAction>)`）。
    QList<QAction *> push(const QList<IAction> &items, const IActionOptions &options = {});

    // 对位基准 `getAction(indexOrElement)`（actionbar.ts:328）的 index 形态。
    QAction *getAction(int index) const;
    // 对位基准 `hasAction(action)`（actionbar.ts:324）：基准按 IAction.id 比对，本仓按 QString id。
    bool hasAction(const QString &actionId) const;

    // 对位基准 `pull(index)`（actionbar.ts:438）：从集合移除并销毁该动作视图项。
    void pull(int index);
    // 对位基准 `clear()`（actionbar.ts:447）：清空集合并销毁全部动作视图项（幂等）。
    void clear();

    // 对位基准 `getContainer()`（actionbar.ts:320）。
    QObject *getContainer() const { return m_container; }
    // Qt 承载：宿主延迟绑定（SARibbonBar 由宿主 attach，晚于本对象构造）。重新绑定前先
    // 清账本，避免新旧宿主的 QAction 混在同一个容器里。对位基准无此法——基准 container
    // 构造期确定；此处仅为 Qt 异步 attach 时机的承载。
    void setContainer(QObject *container) { m_container = container; }

    // 就地同步 IAction 字段到既有 QAction（基准 ActionViewItem 在 run 前的状态刷新承载）。
    static void update(QAction *action, const IAction &item);

    // 对位基准 `dispose()`（actionbar.ts:618）：销毁全部视图项。Qt 承载下析构自动调用，
    // 公开供调用方显式提前释放（幂等）。
    void dispose() { clear(); }

Q_SIGNALS:
    // 对位基准 onDidRun/onWillRun（IActionRunner）/ onDidBlur/onDidCancel（actionbar.ts:100-110）。
    // 每个 push 的 QAction::triggered 会先发 willRun 再发 didRun。
    void willRun(QAction *action);
    void didRun(QAction *action);
    void didBlur();
    void didCancel();

private:
    QObject *m_container = nullptr;       // 挂载宿主（借用，不拥有）
    IActionBarOptions m_options;          // 对位 this.options（actionbar.ts:115）
    QList<QPointer<QAction>> m_viewItems; // 对位 _viewItems；QAction parent = m_container（其生命周期），
                                          // QPointer 在宿主先析构时自动置空，杜绝悬垂解引用
};

// 对位 actionbar.ts:626 `export function prepareActions(actions: IAction[]): IAction[]`：
// 去掉首尾分隔符、压缩连续分隔符（分隔符按 `Separator.ID` 判定）。
QList<IAction> prepareActions(QList<IAction> actions);

} // namespace nextpilot::plotscope::base
