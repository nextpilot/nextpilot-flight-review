#pragma once

// contextView.h —— 对位 VSCode src/vs/platform/contextview/browser/contextView.ts
// 与 base/browser/contextmenu.ts（IContextMenuDelegate 的真实定义处）。
// IContextMenuService.showContextMenu(delegate)：两种 delegate 形态（对位基准 union）：
//   - IContextMenuDelegate      : 直接给 getActions()
//   - IContextMenuMenuDelegate  : 给 menuId，由 service 经 IMenuService.getMenuActions 填 actions
// 服务负责 ContextView 宿主（独立 widget）+ ActionBar 渲染 + blockMouse + 焦点，不裁决业务。

#include "base/browser/ui/actionbar/actionbar.h" // base::IAction（对位基准 getActions(): IAction[]）
#include "base/common/event.h"
#include "base/common/layout.h"    // base::AnchorAlignment（基准 home layout.ts:16）
#include "base/common/lifecycle.h" // base::IDisposable（对位基准 render(): IDisposable）
#include "platform/instantiation/common/instantiation.h"

#include <QRect>
#include <QString>
#include <QVariant>
#include <functional>
#include <memory>
#include <vector>

class QWidget; // 对位基准 HTMLElement：Qt 侧以 QWidget 承载（前向声明，避免 contextview → Qt Widgets 头依赖）

namespace nextpilot::plotscope::workbench {

// ---- 菜单位置收敛（对位 VSCode src/vs/base/common/layout.ts:108 layout2d）----
// 纯几何、无 QWidget/屏幕依赖，便于单测：给定锚点（全局坐标矩形）、菜单尺寸、屏幕可视区
// 与期望对齐，算出菜单左上角，保证菜单完整落在可视区。基准 layout2d 对 X/Y 两轴都做
// 「先按期望方向摆 → 越界则翻到锚点另一侧（flipped）→ 仍越界则夹到可视区边缘（clamp）」，
// 本函数逐条对位该语义；X/Y 两轴都收敛，锚点贴屏幕右缘时菜单翻到锚点另一侧。
struct MenuLayoutResult
{
    QPoint topLeft;           // 收敛后的菜单左上角（屏幕全局坐标）
    bool flippedHorizontally; // 是否翻到了锚点水平另一侧（LEFT↔RIGHT）
    bool flippedVertically;   // 是否翻到了锚点垂直另一侧（下方↔上方）
};

MenuLayoutResult layoutMenuInScreen(const QRect &anchor, const QSize &menuSize, const QRect &screenAvailable,
                                    base::AnchorAlignment alignment);

// 对位基准 IContextMenuDelegate（base/browser/contextmenu.ts:28）——只取 C++ 能承载的核心面：
//   getAnchor / getActions(IAction[]) / onHide(didCancel) / anchorAlignment / blockMouse / autoSelectItem。
//   DOM 专属的 onDOMEvent / getActionViewItem / domForShadowRoot 无法在 Qt 承载，不搬（C 类差异）。
struct IContextMenuDelegate
{
    virtual ~IContextMenuDelegate() = default;
    virtual QRect getAnchor() const = 0;                           // 锚点（全局坐标）
    virtual std::vector<base::IAction> getActions() const = 0;     // 对位基准 getActions(): IAction[]
    virtual void onHide(bool didCancel) const { (void)didCancel; } // 对位基准 onHide(didCancel)
    virtual base::AnchorAlignment anchorAlignment() const { return base::AnchorAlignment::LEFT; }
    virtual bool blockMouse() const { return true; } // 对位 ContextMenuHandler.options.blockMouse
};

// 对位基准 IContextMenuMenuDelegate（contextview.ts:80）：
//   `{ menuId?, menuActionOptions?, contextKeyService?, getActions?() } & Omit<IContextMenuDelegate, 'getActions'>`
// 即：不含必须的 getActions()（由 service 用 menuId 的菜单项填充），anchor/onHide 等公共面照旧。
// C++ 承载：TS union 的两支做成 showContextMenu 两个重载（联合类型→重载，同一实现两种入口）。
// 这里独立列出公共面，不继承 IContextMenuDelegate——严格对位 `Omit<..., 'getActions'>`。
struct IContextMenuMenuDelegate
{
    virtual ~IContextMenuMenuDelegate() = default;
    virtual QRect getAnchor() const = 0;
    virtual void onHide(bool didCancel) const { (void)didCancel; }
    virtual base::AnchorAlignment anchorAlignment() const { return base::AnchorAlignment::LEFT; }
    virtual bool blockMouse() const { return true; }

    // 对位基准 menuId?: MenuId（不透明 id 值，取 MenuId 静态成员）。
    virtual QString menuId() const = 0;
    // 对位基准 getActions?(): IAction[] —— 额外项，prepend 到 menu 项之前
    // （基准 contextMenuService.ts:97 `Separator.join(delegate.getActions(), target)`）。
    virtual std::vector<base::IAction> getActions() const { return {}; }
};

// 对位基准 IContextMenuService（contextview.ts:70）。
class IContextMenuService
{
public:
    virtual ~IContextMenuService() = default;
    // 对位 contextview.ts:77 showContextMenu(delegate: IContextMenuDelegate | IContextMenuMenuDelegate)。
    virtual void showContextMenu(const IContextMenuDelegate &delegate) = 0;
    virtual void showContextMenu(const IContextMenuMenuDelegate &delegate) = 0;
    virtual foundation::Event<void> onDidShowContextMenu() = 0;
    virtual foundation::Event<void> onDidHideContextMenu() = 0;
};

// 对位基准 contextview.ts:64 IOpenContextView（showContextView 的返回值，只有一个 close）。
struct IOpenContextView
{
    virtual ~IOpenContextView() = default;
    virtual void close() = 0;
};

// 对位基准 contextview.ts:30 IContextViewDelegate。
// DOM 专属字段按 C++ 承载差异裁剪：getAnchor 的 HTMLElement|StandardMouseEvent|IAnchor
// 收敛为 QRect（锚点矩形，与 IContextMenuDelegate::getAnchor 一致）；render(container) 的
// HTMLElement → QWidget*；onDOMEvent（DOM 事件）无 Qt 对位物，不承载；IContextViewRenderContext /
// IContextViewCloseAnimation / AnchorAxisAlignment / AnchorPosition 无本仓对位物，以枚举/空结构
// 占位保留签名面。canRelayout/layer/hostAsPopover 等可选字段保留为带默认实现的虚方法。
struct IContextViewDelegate
{
    virtual ~IContextViewDelegate() = default;
    virtual QRect getAnchor() const = 0;
    virtual std::unique_ptr<base::IDisposable> render(QWidget *container) = 0;
    virtual void onHide(const QVariant &data = {}) { (void)data; }
    virtual void focus() {}
    virtual void layout() {}
    virtual bool canRelayout() const { return true; }
    virtual base::AnchorAlignment anchorAlignment() const { return base::AnchorAlignment::LEFT; }
    virtual int layer() const { return 0; }
    virtual bool hostAsPopover() const { return false; }
};

// 对位基准 contextview.ts:19 IContextViewService extends IContextViewProvider。
// IContextViewProvider 的三方法（showContextView/hideContextView/layout）已并入本接口，
// 避免为纯契约再拆一层；C++ 承载：HTMLElement → QWidget*，showContextView 返回 IOpenContextView。
class IContextViewService
{
public:
    virtual ~IContextViewService() = default;
    virtual IOpenContextView *showContextView(const IContextViewDelegate &delegate, QWidget *container = nullptr) = 0;
    virtual void hideContextView(const QVariant &data = {}) = 0;
    virtual QWidget *getContextViewElement() = 0;
    virtual void layout() = 0;
    virtual base::AnchorAlignment anchorAlignment() const { return base::AnchorAlignment::LEFT; }
};

namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<IContextMenuService> ContextMenuService{
    "contextMenuService"};
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<IContextViewService> ContextViewService{
    "contextViewService"};
} // namespace Extensions

} // namespace nextpilot::plotscope::workbench
