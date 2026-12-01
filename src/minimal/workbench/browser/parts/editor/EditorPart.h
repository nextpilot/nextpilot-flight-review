#pragma once

#include "Part.h"

#include <QIcon>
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
    // 激活承载该内容的组，并让该页签置前（跨组聚焦用）。
    bool activateGroupOf(QWidget *content);
    // 内容所在的组下标；不在任何组返回 -1。
    int groupIndexOfContent(QWidget *content) const;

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
    void syncActiveGroup(ads::CDockWidget *dock);
    QList<QWidget *> groupWidgets(const EditorGroup &group) const;
    int groupIndexOf(const ads::CDockAreaWidget *area) const;

    ads::CDockManager *m_dock = nullptr;
    ads::CDockWidget *m_editorDock = nullptr;
    QWidget *m_content = nullptr;
    bool m_installed = false;
    int m_seq = 0;
    int m_groupSeq = 0;
    int m_activeGroup = 0;
    QList<EditorGroup> m_groups;
};

} // namespace nextpilot::plotscope::workbench
