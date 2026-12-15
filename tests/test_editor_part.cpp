// A0-M6c 回归：中央区第二页签（脚本编辑器）里的内层页签必须被识别为多页签。
// 旧实现只看 EditorPart::content()（首个中央内容画布）的祖先链，脚本页签恒被判 false。

#include "parts/editor/editorPart.h"
#include "workbench/browser/layout.h"
#include "workbench/common/editor/editorGroupModel.h"
#include "workbench/common/editor/editorInput.h"

#include <DockAreaWidget.h>
#include <DockAreaTitleBar.h>
#include <DockAreaTabBar.h>
#include <DockManager.h>
#include <DockWidget.h>

#include <DockWidgetTab.h>

#include <QAbstractButton>
#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QMainWindow>
#include <QTabWidget>
#include <QToolButton>
#include <QWidget>

#include <cstdio>
#include <memory>

#include "doctest_compat.h"

namespace {

// 测试用输入：资源身份 = resource。dirty 翻转广播给所有 onDidChangeDirty 订户。
class TestInput final : public nextpilot::plotscope::workbench::EditorInput
{
public:
    explicit TestInput(QString resource) : m_resource(std::move(resource)) {}
    nextpilot::plotscope::workbench::IResourceEditorInput resource() const override
    {
        return {m_resource, QStringLiteral("text/plain"), m_resource};
    }
    bool isDirty() const override { return m_dirty; }
    void setDirtyCallback(std::function<void(bool)> callback) override { m_callback = std::move(callback); }
    std::unique_ptr<nextpilot::plotscope::base::IDisposable>
    onDidChangeDirty(std::function<void(bool)> listener) override
    {
        auto token = std::make_shared<Listener>(Listener{std::move(listener), true});
        m_listeners.push_back(token);
        return nextpilot::plotscope::base::toDisposable([weak = std::weak_ptr<Listener>(token)]() {
            if (auto strong = weak.lock())
                strong->alive = false;
        });
    }
    void setDirty(bool dirty)
    {
        if (m_dirty == dirty)
            return;
        m_dirty = dirty;
        if (m_callback)
            m_callback(dirty);
        for (const auto &l : m_listeners)
            if (l && l->alive && l->fn)
                l->fn(dirty);
    }

private:
    struct Listener
    {
        std::function<void(bool)> fn;
        bool alive = true;
    };
    QString m_resource;
    bool m_dirty = false;
    std::function<void(bool)> m_callback;
    std::vector<std::shared_ptr<Listener>> m_listeners;
};

} // namespace

TEST_CASE("test editor part")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    QMainWindow window;
    ads::CDockManager dock(&window);
    nextpilot::plotscope::workbench::EditorPart part;
    part.attach(&dock);
    part.install();

    // 对位 VSCode：空组不渲染页签条（EditorGroupView 的 `.tabs.hidden`），中央露出水印；
    // 组内出现真实编辑器才显示页签条（showTabs=multiple：单页签也显示）。
    // 首组的水印页签是"组的容器"，不可关闭、也不挂 titleBarActions —— 后者正是 ADS
    // 隐藏整条标题栏的必要条件（CDockAreaWidget::updateTitleBarVisibility）。
    check(part.editorDock() != nullptr, "watermark dock installed");
    check(part.editorDock()->windowTitle() == QStringLiteral("编辑器"), "watermark dock title");
    ads::CDockAreaWidget *firstArea = part.editorDock()->dockAreaWidget();
    check(firstArea != nullptr && firstArea->titleBar() != nullptr, "central area title bar exists");
    // 用 isHidden() 而非 isVisible()：测试窗口未 show()，整棵树 isVisible() 恒 false，
    // isHidden() 只反映标题栏自身被 setVisible(false/true) 设置的显隐标志。
    check(firstArea && firstArea->titleBar()->isHidden(), "empty group renders no tab bar (tabs.hidden)");
    check(part.widgets().isEmpty(), "empty group holds no editor input");

    // 先开画布：它成为首个中央内容（content() 记住的就是它）。
    auto *canvas = new QWidget;
    check(part.setContent(canvas, QStringLiteral("画布"), QIcon()) != nullptr, "canvas dock");
    check(!firstArea->titleBar()->isHidden(), "single real editor shows tab bar (showTabs=multiple)");

    // 再开脚本编辑器：兄弟页签，内层有两个脚本页签。
    auto *scriptHost = new QWidget;
    auto *scriptTabs = new QTabWidget(scriptHost);
    auto *tabOne = new QWidget;
    auto *tabTwo = new QWidget;
    scriptTabs->addTab(tabOne, QStringLiteral("脚本 1"));
    scriptTabs->addTab(tabTwo, QStringLiteral("脚本 2"));
    check(part.setContent(scriptHost, QStringLiteral("脚本编辑器"), QIcon()) != nullptr, "script dock");

    // 焦点在第二个中央页签（脚本编辑器）的内层页签里。
    check(part.isMultiTabAtFocus(scriptTabs->widget(0)), "focus in script multi-tab");
    // 焦点在首个内容画布时不算多页签。
    check(!part.isMultiTabAtFocus(canvas), "focus in canvas is not multi-tab");
    // 组内页签一律可关闭，关掉即销毁；首组关空后回落到水印空组，组本身不回收。
    check(part.activateIndex(1) && part.hasClosableTab(), "script tab closable");
    check(part.activateIndex(0) && part.hasClosableTab(), "canvas tab closable");
    check(part.closeCurrent(), "close canvas tab");
    check(part.groupCount() == 1 && part.widgets().size() == 1 && part.widgets().first() == scriptHost,
          "closing canvas leaves the other tab");
    check(part.activateIndex(0) && part.closeCurrent(), "close the last tab of the first group");
    check(part.groupCount() == 1 && part.widgets().isEmpty(), "first group falls back to the watermark empty group");
    auto *reopened = new QWidget; // 旧画布控件关闭后已 deleteLater，不能复用
    check(part.setContent(reopened, QStringLiteral("画布"), QIcon()) != nullptr, "reopen canvas after watermark");
    check(part.widgets().size() == 1 && part.widgets().first() == reopened, "reopened canvas is the only tab");
    // 关空后仍是同一条 area（骨架没被 ADS 摘掉，这正是塌陷 bug 的回归断言）。
    // 断言必须比指针本身：firstArea 是关闭前抓的裸指针，若 area 真被 ADS 销毁，
    // 只断言"非空"就是对悬垂指针求值（UB）且照样"通过"，等于没测。
    check(part.editorDock() != nullptr && part.editorDock()->dockAreaWidget() == firstArea,
          "reopened canvas keeps the same central area (pointer identity)");
    // 空组承接内容后 editorDock() 必须回填：否则 Layout 里按它算比例/归位的依赖全部失明，
    // applyProportions() 首句就 return，正是"关空后再开内容比例不重算"这条。
    check(part.editorDock() != nullptr, "editorDock() restored after the empty group takes content");
    check(firstArea && !firstArea->titleBar()->isHidden(), "tab bar visible for single real editor");

    // 中央区多组：分裂出右侧新组，新组有自己的页签；组内唯一页签关闭后回收。
    check(part.splitGroup(), "split right group");
    check(part.groupCount() == 2, "two editor groups");
    auto *compare = new QWidget;
    check(part.setContent(compare, QStringLiteral("对比"), QIcon()) != nullptr, "content into split group");
    check(part.widgets().size() == 1 && part.widgets().first() == compare, "split group has its own tab");
    check(part.hasClosableTab(), "split group tab closable");
    check(part.setActiveGroup(0), "back to first group");
    check(part.widgets().size() == 1 && part.widgets().first() == reopened, "first group keeps its tab");
    check(part.setActiveGroup(1) && part.closeCurrent(), "close split group tab");
    check(part.groupCount() == 1, "empty group recycled");

    // 分出来又不开内容：空组的水印页签可关闭，关掉它就把空组回收。
    check(part.splitGroup() && part.groupCount() == 2, "split empty group");
    check(part.closeCurrent(), "close empty group watermark");
    check(part.groupCount() == 1, "empty group recycled on close");

    // 打开落点跟随激活组：回到组 0 后不带组下标打开，内容应落在组 0。
    check(part.setActiveGroup(0), "active group back to 0");
    auto *later = new QWidget;
    check(part.setContent(later, QStringLiteral("后开"), QIcon()) != nullptr, "content lands in active group");
    check(part.widgets().size() == 2 && part.widgets().last() == later, "default placement follows active group");

    // 跨组聚焦：内容在组 0、激活组在组 1 时，activateGroupOf 要把组 0 拉回激活。
    check(part.splitGroup() && part.groupCount() == 2, "split again");
    check(part.activeGroupIndex() == 1, "split group becomes active");
    check(part.activateGroupOf(reopened), "activate the group holding the canvas");
    check(part.activeGroupIndex() == 0, "canvas group is active again");
    check(part.currentTitle() == QStringLiteral("画布"), "canvas tab raised");

    // EditorGroupModel 接入：每组持有模型作为逻辑状态源，传入 EditorInput 时 openEditor 同步。
    {
        QMainWindow window2;
        ads::CDockManager dock2(&window2);
        nextpilot::plotscope::workbench::EditorPart part2;
        part2.attach(&dock2);
        part2.install();
        using namespace nextpilot::plotscope::workbench;
        auto model0 = part2.groupModel(0);
        check(model0 != nullptr, "group 0 has an EditorGroupModel");
        check(model0->count() == 0, "model starts empty (watermark dock is not an input)");

        auto inputA = std::make_shared<TestInput>(QStringLiteral("model-a"));
        auto *dockA = part2.setContent(new QWidget, QStringLiteral("模型A"), QIcon(), -1, inputA);
        check(dockA != nullptr, "model input A opens a dock");
        check(model0->count() == 1, "model records opened input A");
        check(model0->activeEditor() == inputA, "input A becomes active in model");
        check(model0->isPinned(inputA), "programmatic open is pinned in model");

        auto inputB = std::make_shared<TestInput>(QStringLiteral("model-b"));
        part2.setContent(new QWidget, QStringLiteral("模型B"), QIcon(), -1, inputB);
        check(model0->count() == 2, "model records opened input B");
        check(model0->activeEditor() == inputB, "input B becomes active in model");

        // F9 页签脏角标（对位 VSCode multiEditorTabsControl 的 dirty dot）：
        // input 变脏 → 页签标题追加圆点；titles()/currentTitle() 语义接口仍返回干净标题。
        int dirtyEvents = 0;
        auto modelSub = model0->onDidModelChange([&dirtyEvents](const auto &e) {
            if (e.kind == nextpilot::plotscope::workbench::GroupModelChangeKind::EditorDirty)
                ++dirtyEvents;
        });
        auto *dockB = part2.dockForContent(part2.widgets().last());
        check(dockB && dockB->windowTitle() == QStringLiteral("模型B"), "dock B clean title before dirty");
        inputB->setDirty(true);
        check(dockB->windowTitle() == QStringLiteral("模型B") + QStringLiteral(" ●"), "dirty shows tab dot");
        check(part2.titles().contains(QStringLiteral("模型B")), "titles() strips dot");
        check(part2.currentTitle() == QStringLiteral("模型B"), "currentTitle() strips dot");
        check(dirtyEvents == 1, "dirty forwarded to group model (EditorDirty event)");
        inputB->setDirty(false);
        check(dockB->windowTitle() == QStringLiteral("模型B"), "clean removes tab dot");
        check(dirtyEvents == 2, "clean also fires EditorDirty event");

        // 关闭 A 所在页签 → 模型同步移除。
        part2.activateIndex(0);
        check(part2.closeCurrent(), "close input A tab");
        check(model0->count() == 1, "model removes closed input A");
        check(!model0->contains(inputA), "model no longer contains input A");

        // 边界：打开前就已脏的 input（崩溃恢复回填）在订阅建立后要立即补角标。
        auto preDirty = std::make_shared<TestInput>(QStringLiteral("model-pre-dirty"));
        preDirty->setDirty(true);
        auto *dockPre = part2.setContent(new QWidget, QStringLiteral("恢复"), QIcon(), -1, preDirty);
        check(dockPre && dockPre->windowTitle() == QStringLiteral("恢复") + QStringLiteral(" ●"),
              "pre-dirty input shows dot on open (restore path)");
        check(part2.currentTitle() == QStringLiteral("恢复"), "pre-dirty currentTitle still clean");
    }

    std::fprintf(stdout, "editor_part: ALL PASS\n");
}

// 停靠归属守卫：vendored ADS 只有停靠区级 setAllowedAreas，拖拽时目标区的
// allowedAreas 会被当成"可接收落点"，侧栏视图因此能落进编辑器组。
// Layout::installDockPlacementGuards 在 dockWidgetAdded 里把落进编辑器组的侧栏视图搬回侧区。
TEST_CASE("test dock placement guards")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    QMainWindow window;
    nextpilot::plotscope::workbench::Layout layout;
    nextpilot::plotscope::workbench::EditorPart part;
    layout.ensureDock(&window, &part);
    part.install();

    auto *panel = new QWidget;
    layout.addDock(nextpilot::plotscope::workbench::ViewContainerLocation::Sidebar, QStringLiteral("资源管理器"), panel,
                   QString(), QStringLiteral("test.explorer"));
    ads::CDockWidget *sideDock = layout.pageDock(QStringLiteral("test.explorer"));
    check(sideDock != nullptr, "side dock registered");
    check(sideDock->dockAreaWidget() && !part.isEditorArea(sideDock->dockAreaWidget()),
          "side dock lands outside editor area");

    // 侧栏视图被投进编辑器区 → 守卫退回侧区（回弹是排队执行的，这里把事件循环转一圈）。
    layout.dock()->addDockWidget(ads::CenterDockWidgetArea, sideDock);
    QCoreApplication::processEvents();
    check(sideDock->dockAreaWidget() != nullptr, "side dock still docked after center drop");
    check(!part.isEditorArea(sideDock->dockAreaWidget()), "side dock bounced out of editor area");

    // 页签 ×（[W23a]）：全局开 ActiveTabHasCloseButton，但关闭按钮只在页签自身可关闭时
    // 才显示（ADS updateCloseButtonVisibility = Closable && active && flag）。侧栏视图
    // Closable=false → 侧栏页签没有 ×；编辑器页签 Closable=true → 当前页签才有 ×。
    check(ads::CDockManager::testConfigFlag(ads::CDockManager::ActiveTabHasCloseButton),
          "close button on the active tab enabled");
    check(!ads::CDockManager::testConfigFlag(ads::CDockManager::AllTabsHaveCloseButton),
          "close button only on the active tab");
    // dock 标题栏参考 VSCode：没有浮起/钉住/最小化按钮（拖出页签仍是浮窗入口）。
    check(!ads::CDockManager::testConfigFlag(ads::CDockManager::DockAreaHasUndockButton),
          "dock area has no undock/float button (VSCode parity)");
    check(ads::CDockManager::autoHideConfigFlags() == ads::CDockManager::AutoHideFlags(),
          "dock area auto-hide/pin/minimize disabled (VSCode parity)");
    check(!sideDock->features().testFlag(ads::CDockWidget::DockWidgetClosable),
          "side view tab is not closable (no close button)");

    // 编辑器页签仍可关闭（关掉即销毁）并可浮出来成独立窗口。
    auto *editorContent = new QWidget;
    ads::CDockWidget *editorTab = part.setContent(editorContent, QStringLiteral("画布"), QIcon());
    check(editorTab != nullptr, "editor tab created");
    check(editorTab->features().testFlag(ads::CDockWidget::DockWidgetClosable), "editor tab closable");
    check(editorTab->features().testFlag(ads::CDockWidget::DockWidgetFloatable), "editor tab floatable");
    check(editorTab->features().testFlag(ads::CDockWidget::DockWidgetDeleteOnClose), "editor tab deleted on close");

    // 编辑器标签栏右侧：owner 要求的 ＋ 新建按钮（自建增强）+ 对位基准的拆分/更多两项。
    // ＋ 由事件循环末尾补插（ADS 布局重建后），先跑一轮事件循环再断言。
    QCoreApplication::processEvents();
    ads::CDockAreaWidget *editorArea = part.activeGroupArea();
    QToolButton *newTabButton =
        editorArea ? editorArea->titleBar()->findChild<QToolButton *>(QStringLiteral("ps.editor.newTabButton"))
                   : nullptr;
    check(newTabButton != nullptr, "editor tab bar shows the new-editor (+) button");
    // ＋ 必须紧跟页签右边，而不是跟拆分/更多一起待在最右侧操作区。
    if (editorArea && newTabButton)
    {
        ads::CDockAreaTitleBar *tb = editorArea->titleBar();
        check(tb->indexOf(newTabButton) == tb->indexOf(tb->tabBar()) + 1,
              "new-editor (+) button sits immediately right of the tab bar");
    }
    int newEditorRequests = 0;
    part.setNewEditorHandler([&newEditorRequests]() { ++newEditorRequests; });
    if (newTabButton)
        newTabButton->click();
    check(newEditorRequests == 1, "new-editor (+) button invokes the handler");
    QToolButton *splitButton =
        editorArea ? editorArea->titleBar()->findChild<QToolButton *>(QStringLiteral("ps.editor.splitButton"))
                   : nullptr;
    check(splitButton != nullptr, "editor tab bar shows the split-editor button");
    if (editorArea && newTabButton && splitButton)
        check(editorArea->titleBar()->indexOf(newTabButton) < editorArea->titleBar()->indexOf(splitButton),
              "new-editor (+) button is left of the fixed right-side actions");
    QToolButton *moreButton =
        editorArea ? editorArea->titleBar()->findChild<QToolButton *>(QStringLiteral("ps.editor.moreButton")) : nullptr;
    check(moreButton != nullptr, "editor tab bar shows the more-actions button");
    int splitRequests = 0;
    part.setSplitEditorHandler([&splitRequests]() { ++splitRequests; });
    splitButton->click();
    check(splitRequests == 1, "split-editor button invokes the handler");

    // 浮出来再落回中央：编辑器页签允许浮成独立窗口，浮起/落回都不能把编辑组搞坏。
    editorTab->setFloating();
    QCoreApplication::processEvents();
    check(editorTab->isFloating(), "editor tab floats out");
    // ADS 没有 setFloating(false)：落回走 addDockWidget(Center)（同一路径拖回中央区时用）。
    layout.dock()->addDockWidget(ads::CenterDockWidgetArea, editorTab);
    QCoreApplication::processEvents();
    check(!editorTab->isFloating(), "editor tab docks back");
    check(part.groupCount() == 1, "floating round trip keeps one editor group");
    check(part.widgets().size() == 1 && part.widgets().first() == editorContent, "floating round trip keeps the tab");

    // 反方向的第二条落位路径：编辑器页签被拖到侧区页签条上（ADS 走 addDockWidgetTabToArea，
    // 目标是"已有侧栏视图的停靠区"）。对位 VSCode：侧栏不接编辑器页签，必须搬回编辑器组。
    const int groupsBeforeTabDrop = part.groupCount();
    layout.dock()->addDockWidgetTabToArea(editorTab, sideDock->dockAreaWidget());
    QCoreApplication::processEvents();
    for (int i = 0; i < 20 && editorTab->dockAreaWidget() == nullptr; ++i)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    ads::CDockAreaWidget *afterTabDrop = editorTab->dockAreaWidget();
    check(afterTabDrop != nullptr, "editor tab still docked after side tab-area drop");
    check(part.isEditorArea(afterTabDrop), "editor tab bounced out of side area (tab-area drop)");
    check(part.groupCount() == groupsBeforeTabDrop, "group count unchanged after tab-area drop");

    // 反方向：编辑器页签被投进侧区（用户把绘图页签往侧栏拖）。此时原编辑组一个页签都不剩，
    // ADS 把整条 area 连根摘掉、页签挂进侧区（区内还有侧栏视图），组 area 悬空后崩溃（[W29]）。
    // 守卫必须把页签搬回中央编辑器区，组与内容都不能丢，且不得与侧栏视图混在一条 area。
    ads::CDockAreaWidget *editorAreaBefore = editorTab->dockAreaWidget();
    layout.dock()->addDockWidget(ads::LeftDockWidgetArea, editorTab);
    QCoreApplication::processEvents();
    QCoreApplication::processEvents();
    // 回弹是排队执行的，转两圈事件循环让 singleShot(0) 落地。
    for (int i = 0; i < 20 && editorTab->dockAreaWidget() == nullptr; ++i)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    ads::CDockAreaWidget *areaAfter = editorTab->dockAreaWidget();
    check(areaAfter != nullptr, "editor tab still docked after side drop");
    bool mixedIntoRegion = false;
    if (areaAfter)
    {
        for (ads::CDockWidget *inArea : areaAfter->dockWidgets())
            if (inArea && !part.isEditorDock(inArea))
                mixedIntoRegion = true;
    }
    check(!mixedIntoRegion, "editor tab is not mixed into a side region area");
    check(part.isEditorArea(areaAfter), "editor tab bounced back into editor area");
    check(part.groupCount() == 1, "editor group survives a side drop");
    check(part.widgets().size() == 1 && part.widgets().first() == editorContent,
          "editor tab content survives a side drop");
    check(editorAreaBefore == nullptr || editorAreaBefore->dockWidgets().isEmpty() ||
              part.isEditorArea(editorAreaBefore),
          "original editor area is not repurposed as a side area");

    // 页签 × 的点击路径：ADS 关闭按钮发 closeRequested → DockAreaTabBar → dock->close()。
    // 这里直接点那个按钮，验证"× 关掉的是这个页签、清空后中央回落到水印空组"。
    ads::CDockWidgetTab *tabButton = editorTab->tabWidget();
    check(tabButton != nullptr, "editor tab has a tab widget");
    QAbstractButton *closeButton = tabButton->findChild<QAbstractButton *>(QStringLiteral("tabCloseButton"));
    check(closeButton != nullptr && !closeButton->isHidden(), "active editor tab shows its close button");
    closeButton->click();
    QCoreApplication::processEvents();
    QCoreApplication::processEvents();
    check(part.groupCount() == 1 && part.widgets().isEmpty(), "close button empties the first group");
    // 首组关空后组留着并露出水印（中央区不消失）：主路径是关闭前先插水印页签保位
    // （area 不空 → ADS 不摘 area → 根分割器方向不被改写），兜底路径才排队重建。
    for (int i = 0; i < 20 && part.widgets().isEmpty(); ++i)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    // 组仍是空组（titles() 不列水印页签），用"再开一个内容仍落回同一组"作为可机械判定的证据。
    auto *again = new QWidget;
    check(part.setContent(again, QStringLiteral("再来一页"), QIcon()) != nullptr, "content opens after close button");
    check(part.widgets().size() == 1 && part.widgets().first() == again, "reopened content is the only tab");

    // 回归：编辑器标签栏右侧是编辑器组级控件，切到第二个页签仍须可见且可点。
    // ADS 只把当前激活 tab 所属 dock 的 titleBarActions 渲染成按钮，故每个编辑器
    // dock 都要挂同一组动作，否则切到后建的页签按钮就消失。
    auto *editorContent2 = new QWidget;
    ads::CDockWidget *editorTab2 = part.setContent(editorContent2, QStringLiteral("第二个画布"), QIcon());
    check(editorTab2 != nullptr, "second editor tab created");
    QCoreApplication::processEvents();
    ads::CDockAreaWidget *area2 = part.activeGroupArea();
    QToolButton *splitButton2 =
        area2 ? area2->titleBar()->findChild<QToolButton *>(QStringLiteral("ps.editor.splitButton")) : nullptr;
    QToolButton *moreButton2 =
        area2 ? area2->titleBar()->findChild<QToolButton *>(QStringLiteral("ps.editor.moreButton")) : nullptr;
    check(splitButton2 != nullptr, "split-editor button survives switching to second tab");
    check(moreButton2 != nullptr, "more-actions button survives switching to second tab");
    splitRequests = 0;
    if (splitButton2)
        splitButton2->click();
    check(splitRequests == 1, "split-editor button on second tab invokes the handler");

    // U1/U2 回归：标签栏右侧"..."弹独立的 EditorTitle 动作菜单（不是页签右键的
    // EditorTitleContext），且不得改变当前激活页签。组合根给"..."注入独立的 handler，
    // 只传屏幕坐标；页签右键 handler（带 tabIndex）不应被"..."触发。
    bool editorTitleInvoked = false;
    QPoint editorTitlePos;
    int contextMenuInvocations = 0;
    part.setEditorTitleMenuHandler([&](const QPoint &pos) {
        editorTitleInvoked = true;
        editorTitlePos = pos;
    });
    part.setContextMenuHandler([&](const QPoint &, int) { ++contextMenuInvocations; });
    QCoreApplication::processEvents();
    if (moreButton2)
        moreButton2->click();
    check(editorTitleInvoked, "more-actions button invokes the EditorTitle handler (U2)");
    check(!editorTitlePos.isNull(), "more-actions handler receives a screen position");
    check(contextMenuInvocations == 0, "more-actions does NOT use the tab context-menu handler");
}

TEST_CASE("editor batch close: Close Others / to the Right / All / Saved (U3)")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    QMainWindow window;
    ads::CDockManager dock(&window);
    nextpilot::plotscope::workbench::EditorPart part;
    part.attach(&dock);
    part.install();
    QCoreApplication::processEvents();

    // 首内容替换水印空组；再开三个页签，组内共 4 个可关闭页签。
    auto i0 = std::make_shared<TestInput>(QStringLiteral("a.txt"));
    auto i1 = std::make_shared<TestInput>(QStringLiteral("b.txt"));
    auto i2 = std::make_shared<TestInput>(QStringLiteral("c.txt"));
    auto i3 = std::make_shared<TestInput>(QStringLiteral("d.txt"));
    check(part.setContent(new QWidget, QStringLiteral("a"), QIcon(), -1, i0) != nullptr, "tab a");
    check(part.setContent(new QWidget, QStringLiteral("b"), QIcon(), -1, i1) != nullptr, "tab b");
    check(part.setContent(new QWidget, QStringLiteral("c"), QIcon(), -1, i2) != nullptr, "tab c");
    check(part.setContent(new QWidget, QStringLiteral("d"), QIcon(), -1, i3) != nullptr, "tab d");
    QCoreApplication::processEvents();
    check(part.widgets().size() == 4, "four closable tabs");

    // Close to the Right：激活第 1 个（index 1），应关掉它右边两个（c/d），剩 a/b。
    check(part.activateIndex(1), "activate index 1");
    check(part.closeTabsToRight() == 2, "close two tabs to the right");
    QCoreApplication::processEvents();
    check(part.widgets().size() == 2, "two tabs remain after close-to-right");

    // Close Others：激活 index 1（b），关掉其它（a），只剩 b。
    check(part.activateIndex(1), "activate index 1 again");
    check(part.closeOtherTabs() == 1, "close the one other tab");
    QCoreApplication::processEvents();
    check(part.widgets().size() == 1, "one tab remains after close-others");

    // 再开三个页签测 Close Saved：b/c/d，其中 c 置脏，应只关 b/d（非脏），c 留下。
    auto j1 = std::make_shared<TestInput>(QStringLiteral("e.txt"));
    auto j2 = std::make_shared<TestInput>(QStringLiteral("f.txt"));
    part.setContent(new QWidget, QStringLiteral("c2"), QIcon(), -1, i2); // 复用已关的 c input? 新建保证独立
    part.setContent(new QWidget, QStringLiteral("e"), QIcon(), -1, j1);
    part.setContent(new QWidget, QStringLiteral("f"), QIcon(), -1, j2);
    QCoreApplication::processEvents();
    const int before = part.widgets().size();
    // 把 i2 标脏：脏判断走 m_inputByDockName → isDirty。i2 曾随 c 页签关闭从映射移除，
    // 故这里新开一个明确持有脏 input 的页签，确保映射存在。
    auto dirty = std::make_shared<TestInput>(QStringLiteral("g-dirty.txt"));
    dirty->setDirty(true);
    part.setContent(new QWidget, QStringLiteral("g-dirty"), QIcon(), -1, dirty);
    QCoreApplication::processEvents();
    const int closed = part.closeSavedTabs();
    check(closed > 0, "close-saved closes non-dirty tabs");
    QCoreApplication::processEvents();
    check(part.widgets().size() == before + 1 - closed, "only the dirty tab survives close-saved");
    // 脏页签仍是当前唯一页签（其它都关了）。
    check(part.widgets().size() == 1, "dirty tab is the only survivor");

    // Close All：把唯一脏页签也关掉，组回到水印空组（widgets 空）。
    check(part.closeAllTabs() == 1, "close-all closes the dirty tab too (Close All ignores dirty)");
    QCoreApplication::processEvents();
    check(part.widgets().isEmpty(), "all tabs closed");
}

// 空组水印：条目渲染与水印控件的呈现规则（对位 VSCode EditorGroupWatermark）。
TEST_CASE("watermark view renders entries and respects compact")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    using namespace nextpilot::plotscope::workbench;

    EditorGroupWatermark view;
    view.resize(800, 700);
    check(view.objectName() == QStringLiteral("ps.editor.watermark"), "watermark view selector");

    // 字标：两套资源按主题切换，缺图时不静默画空（退回应用图标）。
    view.setScheme(nextpilot::plotscope::theme::ColorScheme::LIGHT);
    view.setScheme(nextpilot::plotscope::theme::ColorScheme::DARK);
    auto *brand = view.findChild<QLabel *>(QStringLiteral("ps.editor.watermark.letterpress"));
    check(brand != nullptr && !brand->pixmap().isNull(), "letterpress has an image for both schemes");

    // 条目：注入几条就画几行；空键位/空文案的行不渲染（基准 filterEntries 的下游保障）。
    QList<WatermarkEntry> entries;
    entries.append(WatermarkEntry{QStringLiteral("workbench.action.showCommands"), QStringLiteral("显示所有命令"),
                                  QIcon(), QStringLiteral("F1")});
    entries.append(WatermarkEntry{QStringLiteral("workbench.action.quickOpen"), QStringLiteral("转到文件"), QIcon(),
                                  QStringLiteral("Ctrl+P")});
    entries.append(WatermarkEntry{QStringLiteral("workbench.action.openSettings"), QString(), QIcon(),
                                  QStringLiteral("Ctrl+,")}); // 空文案 → 不渲染
    view.setEntries(entries);
    const auto rows = view.findChildren<QPushButton *>(QStringLiteral("ps.editor.watermark.entry"));
    check(rows.size() == 2, "rows are rendered per complete entry");

    // 点击转发：行被点后把命令 id 交给组合根。
    QString clicked;
    view.setCommandHandler([&clicked](const QString &id) { clicked = id; });
    rows.first()->click();
    check(clicked == QStringLiteral("workbench.action.showCommands"), "entry click forwards the command id");

    // 多组/矮组只留字标：基准 CSS 的 `.shortcuts { display: none }`。
    auto *shortcuts = view.findChild<QWidget *>(QStringLiteral("ps.editor.watermark.shortcuts"));
    check(shortcuts != nullptr, "shortcuts container exists");
    view.setCompact(true);
    check(shortcuts->isHidden(), "compact group hides the shortcut list");
    view.setCompact(false);
    check(!shortcuts->isHidden(), "single group shows the shortcut list again");

    // 条目为空（tips 关闭时的形态）：快捷键区隐藏、字标仍在。
    view.setEntries({});
    check(shortcuts->isHidden(), "no entries hides the shortcut list");
    check(!brand->pixmap().isNull(), "letterpress survives with tips disabled");
}

// 连续开关同一组：area 骨架不换、组数不变（塌陷回归的重复版）。
TEST_CASE("empty group survives repeated open-close cycles")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    QMainWindow window;
    ads::CDockManager dock(&window);
    nextpilot::plotscope::workbench::EditorPart part;
    part.attach(&dock);
    part.install();
    QCoreApplication::processEvents();

    ads::CDockAreaWidget *const area = part.editorDock() ? part.editorDock()->dockAreaWidget() : nullptr;
    check(area != nullptr, "first group has a central area");

    for (int i = 0; i < 5; ++i)
    {
        auto *content = new QWidget;
        check(part.setContent(content, QStringLiteral("循环%1").arg(i), QIcon()) != nullptr, "open content");
        check(part.widgets().size() == 1, "single tab while open");
        check(part.closeCurrent(), "close the only tab");
        QCoreApplication::processEvents();
        check(part.groupCount() == 1, "group stays after closing the last tab");
        check(part.widgets().isEmpty(), "group is empty after closing the last tab");
        check(part.editorDock() == nullptr, "no editor dock while the group is empty");
        ads::CDockWidget *watermark = nullptr;
        for (ads::CDockWidget *candidate : dock.dockWidgetsMap())
            if (candidate && candidate->objectName().startsWith(QStringLiteral("ps.dock.editor.watermark")))
                watermark = candidate;
        check(watermark != nullptr, "empty group is held by a watermark dock");
        check(watermark && watermark->dockAreaWidget() == area, "watermark keeps the original area");
    }
}
