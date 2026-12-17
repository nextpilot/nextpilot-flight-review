#pragma once

#include "workbench/browser/part.h"
#include "workbench/browser/parts/editor/editorGroupWatermark.h"
#include "workbench/common/editor/editorGroupModel.h"
#include "editor/browser/editorBrowser.h"
#include "editor/browser/services/codeEditorService.h"

#include <QHash>
#include <QIcon>
#include <QMetaObject>
#include <QList>
#include <QPoint>
#include <QPointer>
#include <QString>
#include <QStringList>

#include <memory>
#include <functional>

class QWidget;

namespace nextpilot::plotscope::scintillaeditor {
} // namespace nextpilot::plotscope::scintillaeditor

namespace ads {
class CDockAreaWidget;
class CDockManager;
class CDockWidget;
}

namespace nextpilot::plotscope::editor {
class OutlineModelService;
} // namespace nextpilot::plotscope::editor

namespace nextpilot::plotscope::quickinput {
class IQuickInputService;
} // namespace nextpilot::plotscope::quickinput

namespace nextpilot::plotscope::workbench {

// ICodeEditor/ICodeEditorService 契约在基准属 editor 层，已归位到 editor namespace。
using nextpilot::plotscope::editor::ICodeEditor;
using nextpilot::plotscope::editor::ICodeEditorService;

class BreadcrumbsControlFactory;
class IConfigurationService;
class IThemeService;
// Editor 部件（VSCode `src/vs/workbench/browser/parts/editor/editorPart.ts`）。
//
// 中央区由若干 EditorGroupView 组成：每组一个停靠区、一条页签栏、一个当前页。
// install() 建出首个常驻组；分裂出的组在最后一个页签关闭后回收。
// 对位 VSCode CodeEditorService（editor/browser/services/codeEditorService.ts）：
// 取聚焦/激活代码编辑器。本仓由 EditorPart 承载中央区页签，故在同一实现体上提供该视图服务。
class EditorPart : public Part, public ICodeEditorService
{
public:
    EditorPart();
    ~EditorPart() override;

    // ICodeEditorService（对位 getFocusedCodeEditor / getActiveCodeEditor）。
    ICodeEditor *getFocusedCodeEditor() const override;
    ICodeEditor *getActiveCodeEditor() const override;
    std::unique_ptr<base::IDisposable>
    onDidActiveCodeEditorChange(std::function<void(ICodeEditor *)> listener) override;

    // 接管 ADS 管理器（借用，生命周期归 Layout）。
    void attach(ads::CDockManager *dock);
    ads::CDockWidget *editorDock() const { return m_editorDock; }

    // 装编辑器区（幂等）：内容未到时先摆空态占位，保证侧边 dock 排在它之后。
    void install();
    bool installed() const { return m_installed; }

    // 编辑器页签条右侧的 ＋（owner 要求的自建增强，方便新建；基准默认无此按钮）：
    // 壳只负责按钮与接线，开新文档的命令由贡献实现，组合根把 handler 设成
    // "执行 workbench.action.files.newUntitledFile"。
    void setNewEditorHandler(std::function<void()> handler) { m_newEditorHandler = std::move(handler); }

    // 编辑器标签栏右侧的"拆分编辑器"按钮（对位 VSCode editor title 的 Split Editor）：
    // 壳只画按钮，点击交给组合根执行 workbench.action.splitEditor。
    void setSplitEditorHandler(std::function<void()> handler) { m_splitEditorHandler = std::move(handler); }

    // 编辑器页签右键：壳在 ADS tabBar 上接 customContextMenuRequested，
    // 把 (屏幕坐标, 页签索引) 交给组合根注入的 handler——由它经 DI 取
    // IContextMenuService 并按 editor/title/context 弹菜单（Part 无 DI 访问器）。
    void setContextMenuHandler(std::function<void(const QPoint &screenPos, int tabIndex)> handler)
    {
        m_contextMenuHandler = std::move(handler);
    }

    // 编辑器组标题栏"..."动作菜单（对位 VSCode MenuId.EditorTitle）：与页签右键的
    // editor/title/context 是两个独立菜单（基准 editor.contribution.ts:421/514）。
    // 壳在"..."按钮上接点击，把屏幕坐标交给组合根注入的 handler，由它弹出 EditorTitle。
    void setEditorTitleMenuHandler(std::function<void(const QPoint &screenPos)> handler)
    {
        m_editorTitleMenuHandler = std::move(handler);
    }

    // 编辑器页签双击（对位基准 multiEditorTabsControl.ts:1261 的双击 pin / 切组尺寸）：
    // 壳在 ADS tabBar 上装事件过滤器捕获 MouseButtonDblClick，把命中的页签索引交给
    // 组合根注入的 handler——由它查 groupModel 的 pinned 态与配置，执行 pin 或（本仓
    // 无 ADS 对位的）组尺寸切换。纯决策逻辑在 multiEditorTabsControl.h。
    void setTabDoubleClickHandler(std::function<void(int tabIndex)> handler)
    {
        m_tabDoubleClickHandler = std::move(handler);
    }

    // 空组水印的数据源（对位 VSCode `EditorGroupWatermark.entries`）：条目文案/图标/键位
    // 由组合根按 MenuId.CommandPalette 贡献与 KeybindingsRegistry 组装后注入，壳只呈现。
    void setWatermarkEntries(const QList<WatermarkEntry> &entries)
    {
        m_watermarkEntries = entries;
        syncWatermarks();
    }
    // 水印条目点击后的落点（组合根注入：执行该条目对应的命令）。
    void setWatermarkCommandHandler(std::function<void(const QString &)> handler)
    {
        m_watermarkCommandHandler = std::move(handler);
        syncWatermarks();
    }
    // 字标随主题切换两套资源（基准 CSS `letterpress-light/dark.svg`）：由组合根在装配
    // 与 themeChanged 时下发，壳只按值选图，不自己判主题。
    void setWatermarkScheme(theme::ColorScheme scheme)
    {
        if (m_watermarkScheme == scheme)
            return;
        m_watermarkScheme = scheme;
        syncWatermarks();
    }

    // 面包屑控制条所需的服务（对位基准以 DI 注入 BreadcrumbsControlFactory）：
    // 配置管 breadcrumbs.* 与开关，主题管 breadcrumb.* 取色，quickInput 管 useQuickPick 弹层
    // （对位基准 BreadcrumbsControl 注入 IQuickInputService，经 quickAccess().show(prefix) 开面板）。
    // 组合根在装配期注入；未注入时组内容容器不挂面包屑（等价于 breadcrumbs.enabled=false）。
    void setBreadcrumbServices(IConfigurationService *configuration, IThemeService *theme,
                               ::nextpilot::plotscope::editor::OutlineModelService *outlineService,
                               ::nextpilot::plotscope::quickinput::IQuickInputService *quickInput);

    // 往组里放内容：groupIndex < 0 落激活组。组内首内容替换占位，之后并成页签。
    // 返回承载该内容的页签（未装时 nullptr）。
    // input 非空时同步进该组的 EditorGroupModel（对位基准 openEditor），
    // 让模型成为编辑器顺序/MRU/preview/sticky 的唯一状态源；空则仅摆 UI（存量调用兼容）。
    ads::CDockWidget *setContent(QWidget *content, const QString &title, const QIcon &icon, int groupIndex = -1,
                                 const workbench::EditorInputPtr &input = nullptr);

    // 每组持有的 EditorGroupModel（对位基准 EditorGroupView.model）：逻辑状态源，供上层查询。
    workbench::EditorGroupModel *groupModel(int index) const;
    workbench::EditorGroupModel *activeGroupModel() const;

    // 组：数量、激活组、在激活组右侧分裂出新组。
    int groupCount() const { return int(m_groups.size()); }
    int activeGroupIndex() const { return m_activeGroup; }
    bool setActiveGroup(int index);
    bool splitGroup();
    // 以下三个是 pillar 内的 widget 寻址辅助，无 VSCode 对位：VSCode 用
    // EditorInput/EditorGroupView 定位，本仓中央区的内容以 QWidget* 交付。
    // 激活承载该内容的组，并让该页签置前（跨组聚焦用）。
    bool activateGroupOf(QWidget *content);
    // 内容所在的组下标；不在任何组返回 -1。
    int groupIndexOfContent(QWidget *content) const;
    // 承载该内容的页签；不在中央区返回 nullptr。
    ads::CDockWidget *dockForContent(QWidget *content) const;
    // 激活组内第 tabIndex 个页签对应的 EditorInput（供双击 pin 判定；无 input/越界返回空）。
    workbench::EditorInputPtr inputAt(int tabIndex) const;
    // 关闭承载该内容的页签（对位基准 EditorGroupView.closeEditor）：经 ADS dock->close()
    // 触发既有 watchTabClose → 从组模型移除 input。供 IEditorService.saveAs 替换编辑器用。
    bool closeContent(QWidget *content);

    QWidget *content() const { return m_content; }
    // 停靠归属判定（对位基准：编辑器页签只属于编辑器组，侧栏/面板视图不属于）：
    // 判断某个停靠区是不是编辑器组、某个页签是不是编辑器页签，供停靠手势守卫用。
    bool isEditorArea(const ads::CDockAreaWidget *area) const;
    bool isEditorDock(const ads::CDockWidget *dock) const;
    // 当前激活组所在的停靠区；无组返回 nullptr。
    ads::CDockAreaWidget *activeGroupArea() const;
    // 以下页签接口按激活组寻址；跨组判定走 containsFocus。
    QList<QWidget *> widgets() const;
    QStringList titles() const;
    int currentIndex() const;
    bool activateIndex(int index);
    QString currentTitle() const;
    bool closeCurrent();
    // 批量关闭（对位基准 editorCommands.ts 的 Close Others / Close to the Right /
    // Close All / Close Saved，作用于激活组）。返回实际关闭的页签数。
    // 组内首个不可关闭的占位/主体页签一律跳过；Close Saved 仅关非脏页签，
    // 脏判断走 m_inputByDockName → EditorInput::isDirty（对位基准 isDirty）。
    int closeOtherTabs();
    int closeTabsToRight();
    int closeAllTabs();
    int closeSavedTabs();
    // 激活组内首个内容（画布）是主体，不参与关闭。
    bool hasClosableTab() const;
    // 焦点是否落在某个中央页签内容里的内层页签栏（页签数 > 1）。
    bool isMultiTabAtFocus(QWidget *focus) const;
    // 焦点是否落在任一中央页签内容内（用于 Ctrl+W 不可关闭时的反馈边界）。
    bool containsFocus(QWidget *focus) const;

    // 布局恢复后的兜底：快照里中央区曾被整区关掉时，restoreState 会把中央 area
    // 一并清空（ADS 把空 area 从容器摘走），这里补回不可关闭的"欢迎"占位页签。
    void ensureCentralArea();

    // 布局恢复后的对位：ADS 的 restoreState 会删掉并重建整棵 area/容器树，
    // 这里缓存的 area 是 QPointer，恢复后必然悬空。必须按活树重新绑回，
    // 否则后继 setContent 会误判"页签栏没了"而在中央再建一条 area
    // （用户看到的是第二个"设置"页签栏，且原中央区被 ADS 收起）。
    void reconcileAfterLayoutRestore();

protected:
    QWidget *createContent(QWidget *parent) override;

private:
    // 对位 VSCode `EditorGroupView`：只管停靠区与页签呈现；编辑器顺序/MRU/preview/
    // sticky/selection 由 model（EditorGroupModel，基准 EditorGroupView.model）承载。
    struct EditorGroupView
    {
        int id = 0;
        QPointer<ads::CDockAreaWidget> area;
        QPointer<ads::CDockWidget> home;                    // 占位或组内首个内容所在的页签
        bool empty = true;                                  // 仍是占位，未被内容替换
        std::shared_ptr<workbench::EditorGroupModel> model; // 该组编辑器逻辑状态源（QList 元素需可拷贝）
    };

    // 对位基准 EditorGroupView 的内容容器：页签内容是「面包屑槽位 + 编辑器」的容器，
    // 22px 由容器的布局让出，编辑器自身不含面包屑几何。非代码编辑器内容原样返回。
    // 组内容容器对外寻址：面包屑槽位是包在编辑器外的容器层，取编辑器本体要穿透它。
    QWidget *contentFor(QWidget *widget) const;
    QWidget *wrapWithBreadcrumbs(QWidget *content);
    // 按内容（编辑器本体）取它所在的容器；未包容器时返回原值。
    QWidget *hostForContent(QWidget *content) const;

    ads::CDockWidget *newDock(QWidget *content, const QString &title, const QIcon &icon, bool closable);
    QWidget *placeholderWidget();
    // 建水印内容并对齐基准：字标 + 快捷键条目（条目由组合根注入）。
    EditorGroupWatermark *watermarkWidget();
    // 建一个空组水印页签（基准：空组的容器）。primary 表示首组锚点，占固定 objectName，
    // 供布局恢复/中央区兜底按名寻址；其余组用水印页签取唯一名，避免同名互相覆盖。
    ads::CDockWidget *newWatermarkDock(bool primary);
    // 把水印重灌到所有空组的水印视图上（条目/命令注入、组数变化时同步）。
    void syncWatermarks();
    void installFirstGroup();
    void adoptGroup(ads::CDockAreaWidget *area, ads::CDockWidget *home, bool empty);
    // 把活树里的 area 绑给某个组建为它的停靠区（组内切页签同步激活组也在这里接线）。
    void bindGroupArea(EditorGroupView &group, ads::CDockAreaWidget *area);
    // 编辑器页签落回中央区（浮窗/拖拽回来）：原组 area 可能已被 ADS 销毁，这里按活树重新绑回。
    void adoptReturnedTab(ads::CDockWidget *dock);
    // 在编辑器页签条右侧挂"拆分/更多"按钮（对位 VSCode editor group 的
    // editor actions：组级控件，不随当前 tab 变化）。ADS 只渲染当前激活 tab
    // 所属 dock 的 titleBarActions，故每个编辑器 dock 都要挂一份（幂等）。
    // 在该 dock 上挂拆分/更多标题栏动作（对位基准；走 setTitleBarActions，落在最右侧操作区）。
    void installEditorTitleActions(ads::CDockWidget *dock);
    // 在页签右边插 ＋ 新建按钮（owner 要求的自建增强，非基准对位；幂等），并触发拆分/更多装配。
    void installNewTabButton(ads::CDockAreaWidget *area);
    // 事件循环处理完 ADS 布局重建后，对所有有效组 area 幂等补插 ＋（对位 base 布局刷新时机）。
    void ensureNewTabButtonsNow();
    // 在该组页签条上接右键 → editor/title/context（幂等）。
    void installTabContextMenu(ads::CDockAreaWidget *area);
    // 在该组页签条上装双击过滤器 → pin / 切组尺寸（幂等，对位基准双击语义）。
    void installTabDoubleClick(ads::CDockAreaWidget *area);
    void watchTabClose(ads::CDockWidget *dock);
    // 批量关闭的公共实现：对激活组页签按谓词筛选，逐个走 closeDockWidget()
    // （与 closeCurrent 同一路径，触发 watchTabClose 从组模型移除 input）。
    int closeTabsWhere(const std::function<bool(int, ads::CDockWidget *)> &accept);
    // 首组被关空后把水印常驻页签补回，保证中央区永远不消失（对位 VSCode 的空组 + watermark）。
    void restoreWatermark(int groupId);
    // 关闭组内最后一个页签之前先插一个水印常驻页签占住该 area：
    // ADS 只在 area 的 ContentsLayout 空掉时才摘 area（DockAreaWidget.cpp removeDockWidget），
    // 先插水印就不会走到"摘 area → 根分割器方向被改写 → 布局塌陷"这条路径。
    // closing 是被关闭的那个页签：关闭若被拦下，靠它判定并撤销本次保位。
    bool holdGroupWithWatermark(int groupIndex, ads::CDockWidget *closing = nullptr);
    // 中央区归位：容器里没有中央 area 时的插入入口（见实现里的方向改写说明）。
    ads::CDockAreaWidget *addCentralDock(ads::CDockWidget *dock);
    // 把 input 同步进组的 EditorGroupModel（对位基准 openEditor），并记录 dock→input 映射。
    void syncModelOpen(int groupIndex, ads::CDockWidget *dock, const workbench::EditorInputPtr &input);
    void dropGroupById(int id);
    // 对位 VSCode `EditorPart.removeEmptyGroup`：清扫已经没有页签的组。
    // 除了关闭，页签被拖出组也会让组变空，这条兜住拖拽路径。
    void removeEmptyGroups();
    int indexOfGroupId(int id) const;
    void syncActiveGroup(ads::CDockWidget *dock);
    QList<QWidget *> groupWidgets(const EditorGroupView &group) const;
    int groupIndexOf(const ads::CDockAreaWidget *area) const;

    // 面包屑服务（组合根注入）。
    IConfigurationService *m_configuration = nullptr;
    IThemeService *m_theme = nullptr;
    ::nextpilot::plotscope::editor::OutlineModelService *m_outlineModelService = nullptr;
    ::nextpilot::plotscope::quickinput::IQuickInputService *m_quickInput = nullptr;
    QMetaObject::Connection m_themeConnection;
    // 内容容器：host → 编辑器本体、编辑器本体 → host（对外接口按本体寻址）。
    QHash<QWidget *, QWidget *> m_contentByHost;
    QHash<QWidget *, QWidget *> m_hostByContent;
    // 每个组内容容器一条面包屑 factory（对位基准每组一个 BreadcrumbsControlFactory）。
    // parent 是容器的面包屑槽位，随容器销毁；这里只留弱引用。
    QHash<QWidget *, QPointer<BreadcrumbsControlFactory>> m_breadcrumbsByHost;

    ads::CDockManager *m_dock = nullptr;
    // 首组占位/首个内容的页签；页签可关闭即销毁，销毁时本指针置空（不持有）。
    ads::CDockWidget *m_editorDock = nullptr;
    QWidget *m_content = nullptr;
    bool m_installed = false;
    int m_seq = 0;
    int m_groupSeq = 0;
    int m_activeGroup = 0;
    bool m_reaping = false; // removeEmptyGroups 重入保护（拆 area 会再触发信号）
    // 连到已有 QObject 上的信号连接。Part 不是 QObject，析构时无法靠父子关系自动
    // 断开，只能自己记下来显式 disconnect，免得回调打回已销毁的 this。
    // 激活编辑器变化订阅者（对位 onDidActiveCodeEditorChange 的监听表）。
    std::vector<std::pair<int, std::function<void(ICodeEditor *)>>> m_activeCodeEditorListeners;
    int m_activeCodeEditorListenerId = 0;
    void notifyActiveCodeEditorChanged();
    QList<QMetaObject::Connection> m_connections;
    QList<EditorGroupView> m_groups;
    // dock 的 objectName（唯一 seq）→ 该页签对应的 EditorInput，供关闭时从 model 移除。
    QHash<QString, workbench::EditorInputPtr> m_inputByDockName;
    // 页签脏角标：每个 input 的 onDidChangeDirty 订阅句柄，按 dock objectName 索引，
    // 供该页签关闭时 dispose（对位基准 registerEditorListeners 返回的 IDisposable）。
    // shared_ptr 而非 unique_ptr：QHash detach 要求 value 可拷贝。
    QHash<QString, std::shared_ptr<base::IDisposable>> m_dirtySubscriptions;
    // ＋ 按钮点击后的落点（组合根注入：执行 workbench.action.files.newUntitledFile）。
    std::function<void()> m_newEditorHandler;
    // "拆分编辑器"按钮点击后的落点（组合根注入：执行 workbench.action.splitEditor）。
    std::function<void()> m_splitEditorHandler;
    // 页签右键落点（组合根注入：DI 取 IContextMenuService 弹 editor/title/context）。
    std::function<void(const QPoint &screenPos, int tabIndex)> m_contextMenuHandler;
    // 标题栏"..."落点（组合根注入：弹 editor/title 的 EditorTitle 动作菜单）。
    std::function<void(const QPoint &screenPos)> m_editorTitleMenuHandler;
    // 页签双击落点（组合根注入：查 pinned 态执行 pin / 组尺寸切换）。
    std::function<void(int tabIndex)> m_tabDoubleClickHandler;
    // 空组水印条目（组合根注入）与水印条目点击落点。
    QList<WatermarkEntry> m_watermarkEntries;
    std::function<void(const QString &)> m_watermarkCommandHandler;
    theme::ColorScheme m_watermarkScheme = theme::ColorScheme::DARK;
};

} // namespace nextpilot::plotscope::workbench
