#pragma once

#include "Part.h"

#include <QHash>
#include <QRect>
#include <QString>

class QLabel;
class QStatusBar;
class QWidget;

namespace nextpilot::plotscope::statusbar {
class StatusbarService;
}
namespace nextpilot::plotscope::workbench {
struct StatusSpec;
}

namespace nextpilot::plotscope::workbench {

// Statusbar 部件（VSCode `src/vs/workbench/browser/parts/statusbar/statusbarPart.ts`）。
//
// 状态栏本体由 QMainWindow 持有，本部件接管读数与写入面（VSCode `IStatusbarService`
// 的工作台内实现）：提示文本、左右条目挂载都在这里，工作台外不再直接摸 QStatusBar。
class StatusbarPart : public Part
{
public:
    StatusbarPart();

    void attach(QStatusBar *bar);
    QStatusBar *bar() const { return m_bar; }
    // 接上状态真源（Workbench::StatusbarService）：声明建条目、文本变化改 QLabel、
    // flash 落到消息区。条目归本部件（VSCode StatusbarPart 的 createStatusItem）。
    void watch(nextpilot::plotscope::statusbar::StatusbarService *service);

    bool visible() const;
    // 窗口坐标系下的矩形（无状态栏时为空矩形）。
    QRect rectIn(QWidget *window) const;

    // --- IStatusbarService（工作台内实现面）---
    void showMessage(const QString &text, int timeoutMs = 0);
    void clearMessage();
    void addWidget(QWidget *widget, int stretch = 0);
    void addPermanentWidget(QWidget *widget, int stretch = 0);
    void removeWidget(QWidget *widget);

protected:
    QWidget *createContent(QWidget *parent) override;

private:
    void declareItem(const nextpilot::plotscope::workbench::StatusSpec &spec);
    void relayout();

    QStatusBar *m_bar = nullptr;                                            // 借用，QMainWindow 拥有
    nextpilot::plotscope::statusbar::StatusbarService *m_service = nullptr; // 借用，Workbench 拥有
    QHash<QString, QLabel *> m_labels;                                      // 条目真源在本部件
};

} // namespace nextpilot::plotscope::workbench
