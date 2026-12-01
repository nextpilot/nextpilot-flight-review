#pragma once

#include "Part.h"

#include <QIcon>
#include <QMetaObject>
#include <QList>
#include <QPointer>
#include <QString>
#include <QStringList>

class QWidget;

namespace ads {
class CDockAreaWidget;
class CDockManager;
class CDockWidget;
}

namespace nextpilot::plotscope::workbench {

// Editor 部件（VSCode `src/vs/workbench/browser/parts/editor/editorPart.ts`）。
//
// 中央区由若干 EditorGroup 组成：每组一个停靠区、一条页签栏、一个当前页。
// install() 建出首个常驻组；分裂出的组在最后一个页签关闭后回收。
class EditorPart : public Part
{
public:
    EditorPart();
    ~EditorPart() override;

    // 接管 ADS 管理器（借用，生命周期归 Layout）。
    void attach(ads::CDockManager *dock);
    ads::CDockWidget *editorDock() const { return m_editorDock; }

    // 装编辑器区（幂等）：内容未到时先摆空态占位，保证侧边 dock 排在它之后。
    void install();
    bool installed() const { return m_installed; }

    // 往组里放内容：groupIndex < 0 落激活组。组内首内容替换占位，之后并成页签。
    // 返回承载该内容的页签（未装时 nullptr）。
    ads::CDockWidget *setContent(QWidget *content, const QString &title, const QIcon &icon, int groupIndex = -1);

    // 组：数量、激活组、在激活组右侧分裂出新组。
    int groupCount() const { return int(m_groups.size()); }
    int activeGroupIndex() const { return m_activeGroup; }
    bool setActiveGroup(int index);
    bool splitGroup();
    // 以下三个是 pillar 内的 widget 寻址辅助，无 VSCode 对位：VSCode 用
    // EditorInput/EditorGroup 定位，本仓中央区的内容以 QWidget* 交付。
    // 激活承载该内容的组，并让该页签置前（跨组聚焦用）。
    bool activateGroupOf(QWidget *content);
    // 内容所在的组下标；不在任何组返回 -1。
    int groupIndexOfContent(QWidget *content) const;
    // 承载该内容的页签；不在中央区返回 nullptr。
    ads::CDockWidget *dockForContent(QWidget *content) const;

    QWidget *content() const { return m_content; }
    // 以下页签接口按激活组寻址；跨组判定走 containsFocus。
    QList<QWidget *> widgets() const;
    QStringList titles() const;
    int currentIndex() const;
    bool activateIndex(int index);
    QString currentTitle() const;
    bool closeCurrent();
    // 激活组内首个内容（画布）是主体，不参与关闭。
    bool hasClosableTab() const;
    // 焦点是否落在某个中央页签内容里的内层页签栏（页签数 > 1）。
    bool isMultiTabAtFocus(QWidget *focus) const;
    // 焦点是否落在任一中央页签内容内（用于 Ctrl+W 不可关闭时的反馈边界）。
    bool containsFocus(QWidget *focus) const;

protected:
    QWidget *createContent(QWidget *parent) override;

private:
    // 对位 VSCode `EditorGroupView` 的最小态：只记停靠区与占位页签，
    // 未搬 EditorGroupModel（页签模型、preview、sticky 都不在此层）。
    struct EditorGroup
    {
        int id = 0;
        QPointer<ads::CDockAreaWidget> area;
        QPointer<ads::CDockWidget> home; // 占位或组内首个内容所在的页签
        bool empty = true;               // 仍是占位，未被内容替换
    };

    ads::CDockWidget *newDock(QWidget *content, const QString &title, const QIcon &icon, bool closable);
    QWidget *placeholderWidget();
    void installFirstGroup();
    void adoptGroup(ads::CDockAreaWidget *area, ads::CDockWidget *home, bool empty);
    void watchTabClose(ads::CDockWidget *dock);
    void dropGroupById(int id);
    // 对位 VSCode `EditorPart.removeEmptyGroup`：清扫已经没有页签的组。
    // 除了关闭，页签被拖出组也会让组变空，这条兜住拖拽路径。
    void removeEmptyGroups();
    int indexOfGroupId(int id) const;
    void syncActiveGroup(ads::CDockWidget *dock);
    QList<QWidget *> groupWidgets(const EditorGroup &group) const;
    int groupIndexOf(const ads::CDockAreaWidget *area) const;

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
    QList<QMetaObject::Connection> m_connections;
    QList<EditorGroup> m_groups;
};

} // namespace nextpilot::plotscope::workbench
