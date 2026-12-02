#include "DiagnosticsPanel.h"

#include "Workbench.h"
#include "base/common/Result.h"

#include <QPushButton>
#include <QStringList>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::foundation::Result;
using nextpilot::plotscope::workbench::Workbench;

// 视图工厂（导出，见 DiagnosticsPanel.h）：装配层（BuiltinWorkbenchViews）经它
// 注册进 ViewRegistry（registerViewProvider，owner core.workbench）；旧工厂表注册已删。
QWidget *createDiagnosticsPanel(Workbench &workbench, nextpilot::plotscope::workbench::ICommands &executor,
                                QWidget *parent)
{
    return new DiagnosticsPanel(workbench, executor, parent);
}

DiagnosticsPanel::DiagnosticsPanel(Workbench &workbench, nextpilot::plotscope::workbench::ICommands &executor,
                                   QWidget *parent)
    : QWidget(parent), m_workbench(workbench)
{
    Q_UNUSED(executor); // 空壳直接枚举注册树，业务快照由 contrib 的诊断服务提供

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels(
        {QStringLiteral("级别"), QStringLiteral("来源"), QStringLiteral("内容"), QStringLiteral("定位")});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(m_table);

    auto *refreshBtn = new QPushButton(QStringLiteral("刷新"), this);
    connect(refreshBtn, &QPushButton::clicked, this, [this] { refresh(); });
    layout->addWidget(refreshBtn);

    refresh();
}

int DiagnosticsPanel::refresh()
{
    // 壳只诊断自身：消息流（level/source/text/locator），不读任何业务注册树。
    const auto messages = m_workbench.log().all();
    m_table->setRowCount(messages.size());
    for (int i = 0; i < messages.size(); ++i)
    {
        const auto &m = messages.at(i);
        m_table->setItem(i, 0, new QTableWidgetItem(m.level));
        m_table->setItem(i, 1, new QTableWidgetItem(m.source));
        m_table->setItem(i, 2, new QTableWidgetItem(m.text));
        m_table->setItem(i, 3, new QTableWidgetItem(m.locator));
    }
    return messages.size();
}

} // namespace nextpilot::plotscope::workbench
