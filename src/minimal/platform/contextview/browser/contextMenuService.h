#pragma once

// contextMenuService.h —— 对位 VSCode platform/contextview/browser/contextMenuService.ts
// + contextMenuHandler.ts：服务持一个 ContextMenuHandler；handler 用 ContextViewHandler
// （独立 widget，基准 contextViewService.ts:12 同名类）承载 ActionBar（对位基准 ActionBar widget
// 渲染 IAction[]），blockMouse 拦截菜单外点击。
// 服务注入 IMenuService + ContextKeyService，对 IContextMenuMenuDelegate 做 menuId→actions 变换
// （对位基准 contextMenuService.ts:81 ContextMenuMenuDelegate.transform）。

#include "platform/contextview/browser/contextView.h"

#include <QCloseEvent>
#include <QKeyEvent>
#include <QObject>
#include <QPointer>
#include <QWidget>

namespace nextpilot::plotscope::commands {
class IContextKeyService;
class ICommandService;
}
namespace nextpilot::plotscope::workbench::actions {
class IMenuService;
}

class QVBoxLayout;
class QToolButton;

namespace nextpilot::plotscope::workbench {

// 对位基准 ContextViewHandler（contextViewService.ts:12）：基准持一个 ContextView 浮层并负责
// 渲染/定位/显隐；C++ 侧同一个类承载该角色（Qt::Popup 对位 DOM 浮层），持 ActionBar 渲染
// delegate.getActions()；对位基准 ActionBar 是菜单项的真正 renderer。
class ContextViewHandler final : public QWidget
{
    Q_OBJECT

public:
    explicit ContextViewHandler(QWidget *parent = nullptr);
    ~ContextViewHandler() override;

    // 对位基准 ContextView.render(container)：用 delegate 的 actions 填 ActionBar。
    void render(const std::vector<base::IAction> &actions, base::AnchorAlignment alignment);
    // 对位基准 ContextView.show(anchor)：定位到锚点并显示。
    void showAt(const QRect &anchor);
    int actionCount() const;
    bool wasCancelled() const { return m_cancelled; } // Esc/外部点击=取消；选了项=非取消

    // 对位基准 SubmenuEntryActionViewItem（menuEntryActionViewItem.ts:392）：本视图作为
    // submenu 根时供子层回指，点子项后关闭整条链；子层由 render 递归创建。
    void setRoot(ContextViewHandler *root) { m_root = root; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override; // blockMouse：菜单外点击关闭
    void keyPressEvent(QKeyEvent *event) override;              // Esc 关闭（对位基准 onKeyDown）
    void closeEvent(QCloseEvent *event) override;
    void paintEvent(QPaintEvent *event) override; // 实底背景+边框：对位基准 monaco-menu 的菜单容器背景

Q_SIGNALS:
    void closed(); // 视图关闭（handler 据此退事件回路）

private:
    // 对位基准 DropdownMenuActionViewItem 点击展开 dropdown：弹出子层 ContextView。
    void showSubmenu(QToolButton *button, const std::vector<base::IAction> &children);
    void closeSubView();

    base::ActionBar *m_actions = nullptr;
    QVBoxLayout *m_layout = nullptr;
    base::AnchorAlignment m_alignment = base::AnchorAlignment::LEFT; // render() 传入，showAt() 定位用
    bool m_cancelled = true;
    ContextViewHandler *m_root = nullptr;   // 根视图（自己为 nullptr 时即根）
    QPointer<ContextViewHandler> m_subView; // 当前展开的子菜单（层层递归由子视图持有自己的）
};

// 对位基准 ContextMenuHandler（contextMenuHandler.ts:26）：负责宿主/定位/渲染/blockMouse，
// 不裁决业务。showContextMenu 用模态 exec 保证 delegate 在菜单存活期有效（对位基准
// 事件回路；C++ 无 Promise，Promise→同步）。
class ContextMenuHandler final : public QObject
{
    Q_OBJECT

public:
    explicit ContextMenuHandler(QObject *parent = nullptr);
    ~ContextMenuHandler() override;

    bool showContextMenu(const IContextMenuDelegate &delegate);
    void hideContextMenu();
    bool isShowing() const { return m_view != nullptr && m_view->isVisible(); }
    int actionCount() const { return m_view ? m_view->actionCount() : 0; }

private:
    ContextViewHandler *m_view = nullptr;
};

// 对位基准 ContextMenuService（contextMenuService.ts:20）：持 handler，并对 menuId 形态
// delegate 做 transform（contextMenuService.ts:81），再委托 handler；show/hide 事件照基准 fire。
class ContextMenuService final : public QObject, public IContextMenuService
{
    Q_OBJECT

public:
    // 对位基准构造函数注入（contextMenuService.ts:39-46；本仓取 menuId 变换 + 菜单项执行
    // 所需三项。基准菜单项的 run 由 MenuService 造 MenuItemAction 时注入 commandService，
    // 本仓 MenuItemAction 是纯数据，run 在此绑定——属 C++/Qt 语言差异承载）。
    ContextMenuService(actions::IMenuService *menuService, commands::IContextKeyService *contextKeyService,
                       commands::ICommandService *commandService);

    void showContextMenu(const IContextMenuDelegate &delegate) override;
    void showContextMenu(const IContextMenuMenuDelegate &delegate) override;
    foundation::Event<void> onDidShowContextMenu() override { return m_onShow.event(); }
    foundation::Event<void> onDidHideContextMenu() override { return m_onHide.event(); }

    ContextMenuHandler *handler() const { return m_handler; }

private:
    // 对位基准 ContextMenuMenuDelegate.transform（contextMenuService.ts:81-101）。
    std::vector<base::IAction> transformActions(const IContextMenuMenuDelegate &delegate) const;

    ContextMenuHandler *m_handler = nullptr;
    actions::IMenuService *m_menuService = nullptr;
    commands::IContextKeyService *m_contextKeyService = nullptr;
    commands::ICommandService *m_commandService = nullptr;
    foundation::Emitter<void> m_onShow;
    foundation::Emitter<void> m_onHide;
};

} // namespace nextpilot::plotscope::workbench
