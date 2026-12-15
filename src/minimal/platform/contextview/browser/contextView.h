#pragma once

// contextView.h —— 对位 VSCode src/vs/platform/contextview/browser/contextView.ts
// 与 base/browser/contextmenu.ts（IContextMenuDelegate 的真实定义处）。
// IContextMenuService.showContextMenu(delegate)：两种 delegate 形态（对位基准 union）：
//   - IContextMenuDelegate      : 直接给 getActions()
//   - IContextMenuMenuDelegate  : 给 menuId，由 service 经 IMenuService.getMenuActions 填 actions
// 服务负责 ContextView 宿主（独立 widget）+ ActionBar 渲染 + blockMouse + 焦点，不裁决业务。

#include "base/browser/ui/actionbar/actionbar.h" // base::IAction（对位基准 getActions(): IAction[]）
#include "base/common/event.h"
#include "platform/instantiation/common/instantiation.h"

#include <QRect>
#include <QString>
#include <functional>
#include <vector>

namespace nextpilot::plotscope::workbench {

// 对位基准 AnchorAlignment（contextview.ts）：菜单相对锚点的水平对齐。
enum class AnchorAlignment
{
    LEFT,
    RIGHT,
};

// ---- 菜单位置收敛（对位 VSCode src/vs/base/common/layout.ts:108 layout2d）----
// 纯几何、无 QWidget/屏幕依赖，便于单测：给定锚点（全局坐标矩形）、菜单尺寸、屏幕可视区
// 与期望对齐，算出菜单左上角，保证菜单完整落在可视区。基准 layout2d 对 X/Y 两轴都做
// 「先按期望方向摆 → 越界则翻到锚点另一侧（flipped）→ 仍越界则夹到可视区边缘（clamp）」，
// 本函数逐条对位该语义。IL2K1V：此前 showAt 只翻 Y、X 直接 move，编辑器最大化时 ⋮ 锚点
// 贴屏幕右缘，菜单向右展开整个飞出屏幕——即缺失此处的水平收敛。
struct MenuLayoutResult
{
    QPoint topLeft;           // 收敛后的菜单左上角（屏幕全局坐标）
    bool flippedHorizontally; // 是否翻到了锚点水平另一侧（LEFT↔RIGHT）
    bool flippedVertically;   // 是否翻到了锚点垂直另一侧（下方↔上方）
};

MenuLayoutResult layoutMenuInScreen(const QRect &anchor, const QSize &menuSize, const QRect &screenAvailable,
                                    AnchorAlignment alignment);

// 对位基准 IContextMenuDelegate（base/browser/contextmenu.ts:28）——只取 C++ 能承载的核心面：
//   getAnchor / getActions(IAction[]) / onHide(didCancel) / anchorAlignment / blockMouse / autoSelectItem。
//   DOM 专属的 onDOMEvent / getActionViewItem / domForShadowRoot 无法在 Qt 承载，不搬（C 类差异）。
struct IContextMenuDelegate
{
    virtual ~IContextMenuDelegate() = default;
    virtual QRect getAnchor() const = 0;                           // 锚点（全局坐标）
    virtual std::vector<base::IAction> getActions() const = 0;     // 对位基准 getActions(): IAction[]
    virtual void onHide(bool didCancel) const { (void)didCancel; } // 对位基准 onHide(didCancel)
    virtual AnchorAlignment anchorAlignment() const { return AnchorAlignment::LEFT; }
    virtual bool blockMouse() const { return true; } // 对位 ContextMenuHandler.options.blockMouse
};

// 对位基准 IContextMenuMenuDelegate（contextview.ts:80）：
//   `{ menuId?, menuActionOptions?, contextKeyService?, getActions?() } & Omit<IContextMenuDelegate, 'getActions'>`
// 即：不含必须的 getActions()（由 service 用 menuId 的菜单项填充），anchor/onHide 等公共面照旧。
// C++ 承载：TS union 的两支做成 showContextMenu 两个重载（豁免第6条：联合类型→重载，同一实现两种入口）。
// 这里独立列出公共面，不继承 IContextMenuDelegate——严格对位 `Omit<..., 'getActions'>`。
struct IContextMenuMenuDelegate
{
    virtual ~IContextMenuMenuDelegate() = default;
    virtual QRect getAnchor() const = 0;
    virtual void onHide(bool didCancel) const { (void)didCancel; }
    virtual AnchorAlignment anchorAlignment() const { return AnchorAlignment::LEFT; }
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

namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<IContextMenuService> ContextMenuService{
    "contextMenuService"};
} // namespace Extensions

} // namespace nextpilot::plotscope::workbench
