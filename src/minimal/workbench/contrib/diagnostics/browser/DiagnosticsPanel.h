#pragma once

#include <QWidget>

class QTableWidget;

namespace nextpilot::plotscope::workbench {
class Workbench;
}
namespace nextpilot::plotscope::workbench {
class ICommands;
}

namespace nextpilot::plotscope::workbench {

// M2.8 诊断面板（杀手场景收口）：一张表格列出全系统注册树——
// 列 kind / name / count / keys，数据走 diag.registries view action
// （GUI/脚本/CLI 同一条路径）。整改前不存在任何途径可以获得这张清单。
class DiagnosticsPanel : public QWidget
{
    Q_OBJECT
public:
    DiagnosticsPanel(nextpilot::plotscope::workbench::Workbench &workbench,
                     nextpilot::plotscope::workbench::ICommands &executor, QWidget *parent = nullptr);

    // 重新拉取 diag.registries 并填充表格（返回行数，测试断言用）。
    int refresh();

private:
    nextpilot::plotscope::workbench::Workbench &m_workbench;
    QTableWidget *m_table = nullptr;
};

// 视图工厂（A2b 笔2b 第②步导出）：装配层（BuiltinWorkbenchViews）经它把本视图
// 注册进 ViewRegistry（registerViewProvider，owner core.workbench）——旧
// 旧工厂表注册已随之删除（A2d 连宏本体一并退场）。
QWidget *createDiagnosticsPanel(nextpilot::plotscope::workbench::Workbench &workbench,
                                nextpilot::plotscope::workbench::ICommands &exec, QWidget *parent);

} // namespace nextpilot::plotscope::workbench
