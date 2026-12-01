#pragma once

#include "base/browser/ui/grid/Dimension.h"
#include "ProductConfiguration.h"
#include "workbench/common/views/ViewContainerLocation.h"

#include <QAction>
#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <functional>

class QMainWindow;
class QWidget;

namespace ads {
class CDockAreaWidget;
class CDockManager;
class CDockSplitter;
class CDockWidget;
}

namespace nextpilot::plotscope::workbench {

using base::Dimension;

class EditorPart;
class IThemeService;
class PanelPart;
class Part;
class StatusbarPart;

// 布局（VSCode `src/vs/workbench/browser/layout.ts`）。
//
// 持 ADS 停靠体系（它就是本仓的 Grid）、各区域登记表与页签定位表；
// 职责：Part 登记 + 整体 Dimension 分发 + 区域尺寸记录。
class Layout
{
public:
    // --- 停靠体系（ADS）生命周期 ---
    //
    // 本类是 ADS 的唯一持有者（VSCode 里对应 Grid 的网格图 + Part 摆放）。
    // ensureDock 懒建：ADS 构造时按静态 flag 决定行为，故 flag 必须先设；
    // 建好后装编辑器区、记下内建样式表、补应用早到的主题缓存。
    void ensureDock(QMainWindow *window, EditorPart *editor);
    // 视图/编辑器控件的 parent：ADS 容器本体（未建时先建）。
    QWidget *dockHost(QMainWindow *window, EditorPart *editor);
    // 停靠区换肤：以 ADS 内建表为底叠 token 化样式；dock 未建时只缓存。
    void applyDockTheme(const IThemeService &theme);
    void applyProportions(EditorPart *editor);
    QByteArray saveState() const;
    bool restoreState(const QByteArray &state);
    QJsonObject geometrySnapshot(QMainWindow *window, EditorPart *editor, StatusbarPart *statusbar) const;
    // 把某个 dock 的内容真正切到前台（绕开 ADS setCurrentIndex 的早退路径）。
    static void activateDock(ads::CDockWidget *dock);

    // 按声明把内容停靠到区域（同区重复停靠并成页签）。
    // icon 是图标名（:/icons/<name>.svg）；pageKey 是该页签的稳定键（面板类型 id）。
    void addDock(nextpilot::plotscope::workbench::ViewContainerLocation location, const QString &title,
                 QWidget *content, const QString &icon = QString(), const QString &pageKey = QString());
    // 中央区内容（画布/编辑器）：首个替换占位，之后并成页签。
    // 中央区内容：groupIndex < 0 落激活组；显式传组下标则落到指定组（该组不存在时按激活组）。
    void setCentralContent(QWidget *content, const QString &title = QString(), const QString &icon = QString(),
                           int groupIndex = -1);

    // 页签标题栏动作来源（ViewPane 提供，工作台注入；空则不加标题动作）。
    using TitleActionsProvider = std::function<QList<QAction *>(QWidget *, const QString &)>;
    void setTitleActionsProvider(TitleActionsProvider provider) { m_titleActions = std::move(provider); }
    // dock 建好后的工作台装配钩子（Workbench 把 ActivityBar 与停靠容器拼成通栏）。
    void setDockCreatedHandler(std::function<void()> handler) { m_dockCreated = std::move(handler); }

    // 区域 -> ADS 停靠方位。
    static int areaFor(nextpilot::plotscope::workbench::ViewContainerLocation location);

    // --- 页签（视图页）定位与显隐 ---
    ads::CDockWidget *pageDock(const QString &pageKey) const;
    // 移除某视图页签（owner 卸载路径）：同步清 dock 簿记，再交给 ADS 销毁。
    bool removeDock(const QString &pageKey);
    // 只切该页显隐（浮动页先收回原停靠区）；是否要联动 Activity 归调用方。
    bool setPageVisible(const QString &pageKey, bool visible);
    // 单页口径：页签未关闭即"显示"（ADS 只对当前页签 isVisible 为真）。
    bool isPageVisible(const QString &pageKey) const;
    QString pageTitle(const QString &pageKey) const;
    // 聚焦：按内容控件或按区域+标题找页签并置前。
    bool focusPanel(QWidget *panel);
    bool focusByTitle(nextpilot::plotscope::workbench::ViewContainerLocation location, const QString &title);
    // 按视图 id 聚焦（启动默认面板走 defaultPanels[].viewId，不按业务标题猜）。
    bool focusByViewId(const QString &viewId);

    using AreaMap = QHash<nextpilot::plotscope::workbench::ViewContainerLocation, ads::CDockAreaWidget *>;
    using PanelMap = QHash<nextpilot::plotscope::workbench::ViewContainerLocation, ads::CDockWidget *>;
    using DockListMap = QHash<nextpilot::plotscope::workbench::ViewContainerLocation, QList<ads::CDockWidget *>>;

    Layout();
    ~Layout();

    void registerPart(Part *part);
    bool unregisterPart(const QString &id);
    int partCount() const { return int(m_parts.size()); }
    Part *part(const QString &id) const;

    // 区域尺寸记录：默认值 + 显式设置（各 Part 读取）。
    Dimension regionSize(nextpilot::plotscope::workbench::ViewContainerLocation location) const;
    void setRegionSize(nextpilot::plotscope::workbench::ViewContainerLocation location, const Dimension &size);

    // 整体尺寸变化：记录后逐 Part 分发。
    void layout(const Dimension &dimension);
    Dimension size() const { return m_size; }

    // --- 停靠体系（ADS）：工作台内唯一持有者，Part/绑定器只借用 ---
    ads::CDockManager *dock() const { return m_dock; }
    void setDock(ads::CDockManager *dock) { m_dock = dock; }
    QString adsBaseQss() const { return m_adsBaseQss; }
    void setAdsBaseQss(const QString &qss) { m_adsBaseQss = qss; }
    QString dockQss() const { return m_dockQss; }
    void setDockQss(const QString &qss) { m_dockQss = qss; }

    AreaMap &lastArea() { return m_lastArea; }
    PanelMap &panels() { return m_panels; }
    DockListMap &docksByArea() { return m_docksByArea; }
    QHash<QString, ads::CDockWidget *> &dockByKey() { return m_dockByKey; }
    QHash<QWidget *, ads::CDockWidget *> &dockByWidget() { return m_dockByWidget; }
    int &dockSeq() { return m_dockSeq; }
    // 首帧按比例收窄一次就够：是否已做过归布局，不归绑定器。
    bool &proportionsApplied() { return m_proportionsApplied; }
    // 产品默认面板放置表（区域 + 视图 id）：区域登记表的一部分。
    QList<nextpilot::plotscope::product::ProductPanelPlacement> &placements() { return m_placements; }
    void setPlacements(const QList<nextpilot::plotscope::product::ProductPanelPlacement> &placements)
    {
        m_placements = placements;
    }

private:
    // 根横向分割器（Sidebar | 编辑器 | AuxiliaryBar）：打开/关闭底部面板时
    // 以它做尺寸护栏，避免 ADS 重算把左右栏宽度改掉。
    ads::CDockSplitter *rootHorizontalSplitter() const;

    QList<Part *> m_parts;
    QHash<int, Dimension> m_regionSizes;
    Dimension m_size;

    ads::CDockManager *m_dock = nullptr;
    // ADS 构造时装上的内建样式表：换肤时以它为底再叠停靠区样式。
    QString m_adsBaseQss;
    // 本部件按 token 生成的停靠区页签样式（早于 CDockManager 创建时要缓存）。
    QString m_dockQss;
    AreaMap m_lastArea;        // location -> 该侧最后一个 DockArea
    PanelMap m_panels;         // location -> 该侧主 dock
    DockListMap m_docksByArea; // location -> 全部页签（按放置顺序）
    // pageKey（面板类型 id）-> dock 页签：视图页逐页开关按钮的定位表。
    QHash<QString, ads::CDockWidget *> m_dockByKey;
    // 面板内容 widget -> 持有它的 dock 页签（raisePanel 置前用）。
    QHash<QWidget *, ads::CDockWidget *> m_dockByWidget;
    int m_dockSeq = 0; // dock objectName 消歧序号
    bool m_proportionsApplied = false;
    QMainWindow *m_window = nullptr; // 借用（宿主窗口）
    EditorPart *m_editor = nullptr;  // 借用（编辑器区，中央 dock 的参照）
    TitleActionsProvider m_titleActions;
    std::function<void()> m_dockCreated;
    QList<nextpilot::plotscope::product::ProductPanelPlacement> m_placements;
};

} // namespace nextpilot::plotscope::workbench
