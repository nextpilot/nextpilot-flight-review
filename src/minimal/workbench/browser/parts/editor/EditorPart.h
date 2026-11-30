#pragma once

#include "Part.h"

#include <QIcon>
#include <QList>
#include <QString>
#include <QStringList>

class QWidget;

namespace ads {
class CDockManager;
class CDockWidget;
}

namespace nextpilot::plotscope::workbench {

// Editor 部件（VSCode `src/vs/workbench/browser/parts/editor/editorPart.ts`）。
//
// 编辑器区是工作台层固定主体：不接受其它视图停靠、页签不可拖出（Movable/Floatable=false）。
// 画布先到就占主位，之后到达的编辑器（脚本等）并成同区页签。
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

    // 首个内容替换占位；之后的内容并成页签。返回承载它的页签（未装时 nullptr）。
    ads::CDockWidget *setContent(QWidget *content, const QString &title, const QIcon &icon);

    QWidget *content() const { return m_content; }
    QList<QWidget *> widgets() const;
    QStringList titles() const;
    int currentIndex() const;
    bool activateIndex(int index);
    QString currentTitle() const;
    bool closeCurrent();
    // 当前中央页签是否可关闭：首个中央内容（画布）是主体，不参与关闭。
    bool hasClosableTab() const;
    // 焦点是否落在某个中央页签内容里的内层页签栏（页签数 > 1）。
    bool isMultiTabAtFocus(QWidget *focus) const;
    // 焦点是否落在任一中央页签内容内（用于 Ctrl+W 不可关闭时的反馈边界）。
    bool containsFocus(QWidget *focus) const;

protected:
    QWidget *createContent(QWidget *parent) override;

private:
    ads::CDockManager *m_dock = nullptr;
    ads::CDockWidget *m_editorDock = nullptr;
    QWidget *m_content = nullptr;
    bool m_installed = false;
    int m_seq = 0;
};

} // namespace nextpilot::plotscope::workbench
