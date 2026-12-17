#pragma once

// 问题面板（workbench.panel.markers）：对位 VSCode
// `workbench/contrib/markers/browser/markersView.ts` 的最小可用形态。
//
// 数据源为 IMarkerService（对位基准 Problems 视图从 marker 读）：Workbench 把
// error/warn 级日志写入 MarkerService，本视图订阅 markerChanged 并 read() 渲染。
// 数据模型沿用基准 MarkerSeverity（Hint/Info/Warning/Error）。
// appendMessage/clearProblems 保留为公开接缝，供无 Workbench 的 headless 单测直接喂数据。

#include <QWidget>
#include <QString>
#include "platform/commands/common/commands.h"
// MarkerSeverity / IMarkerService 契约归位到 platform/markers/common。
#include "platform/markers/common/markers.h"
#include "platform/markers/common/markerService.h"

class QLabel;
class QTableWidget;

namespace nextpilot::plotscope::workbench {
class Workbench;
}

namespace nextpilot::plotscope::workbench {

// 从 platform 层引入基准对位符号，保留 workbench 侧既有调用名。
using nextpilot::plotscope::markers::MarkerSeverity;
using nextpilot::plotscope::markers::severityFromLevel;
// 本仓 severityToString 即基准 MarkerSeverity.toString 的 C++ 命名。
inline QString severityToString(MarkerSeverity severity) { return nextpilot::plotscope::markers::toString(severity); }

class MarkersView final : public QWidget
{
    Q_OBJECT
public:
    explicit MarkersView(Workbench &workbench, QWidget *parent = nullptr);

    // 追加一条（仅 Warning/Error 入表；公开供单测直接喂数据）。
    void appendMessage(const QString &level, const QString &source, const QString &text, const QString &locator);
    void clearProblems();
    int rowCount() const;

private:
    void reloadFromMarkers();
    void updateSummary();

    Workbench &m_workbench;
    QTableWidget *m_table = nullptr;
    QLabel *m_summary = nullptr;
};

// 视图工厂（导出）：工作台装配经 registerViewProvider 注册（owner core.workbench）。
QWidget *createMarkersView(Workbench &workbench, commands::ICommandService &exec, QWidget *parent);

} // namespace nextpilot::plotscope::workbench
