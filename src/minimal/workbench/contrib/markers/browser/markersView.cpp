#include "markersView.h"

#include "workbench.h"
#include "workbenchThemeService.h"

#include <QAction>
#include <QBrush>
#include <QColor>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QTableWidget>
#include <QVBoxLayout>

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::markers::IMarker;
using nextpilot::plotscope::markers::IMarkerData;
using nextpilot::plotscope::markers::MarkerService;
using nextpilot::plotscope::workbench::Workbench;

namespace {

// severity → 语义 token（视图不认色值）。对位 VSCode markers 的 severity 着色。
QString severityColor(const WorkbenchThemeService &theme, MarkerSeverity severity)
{
    if (severity == MarkerSeverity::Error)
        return theme.color(QStringLiteral("errorForeground")).name();
    if (severity == MarkerSeverity::Warning)
        return theme.color(QStringLiteral("editorWarning.foreground")).name();
    return theme.color(QStringLiteral("descriptionForeground")).name();
}

} // namespace

// 视图工厂（导出）：工作台装配经 registerViewProvider 注册（owner core.workbench）。
QWidget *createMarkersView(Workbench &workbench, commands::ICommandService &, QWidget *parent)
{
    return new MarkersView(workbench, parent);
}

MarkersView::MarkersView(Workbench &workbench, QWidget *parent) : QWidget(parent), m_workbench(workbench)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 4, 6, 4);
    layout->setSpacing(4);

    auto *bar = new QHBoxLayout();
    bar->setSpacing(6);
    m_summary = new QLabel(this);
    bar->addWidget(m_summary);
    bar->addStretch(1);
    layout->addLayout(bar);

    // 清空对位 VSCode `workbench.actions.view.problems.clear`：挂在视图标题栏右侧
    // （view/title），不再在内容区第一行单独占一条工具条。
    auto *clearAction =
        new QAction(WorkbenchThemeService::iconFor({QStringLiteral("trash")}), QStringLiteral("清空问题"), this);
    clearAction->setToolTip(QStringLiteral("清空问题（IMarkerService.clear）"));
    connect(clearAction, &QAction::triggered, this, &MarkersView::clearProblems);
    workbench.addViewTitleAction(QStringLiteral("workbench.panel.markers"), clearAction);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels(
        {QStringLiteral("级别"), QStringLiteral("来源"), QStringLiteral("描述"), QStringLiteral("定位")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(m_table, 1);

    // 数据源：IMarkerService（对位基准 Problems 视图订阅 onMarkerChanged + read()）。
    // Workbench 把 error/warn 级日志写入 MarkerService，本视图随 markerChanged 全表重绘，
    // 不再直接把 LogService 当诊断表（那属形式空壳）。
    connect(&MarkerService::instance(), &MarkerService::markerChanged, this,
            [this](const QVector<QString> &) { reloadFromMarkers(); });

    reloadFromMarkers();
    updateSummary();
}

void MarkersView::reloadFromMarkers()
{
    m_table->setRowCount(0);
    // 对位基准 Problems 默认只显示 Warning/Error。
    for (const IMarker &m : MarkerService::instance().read())
    {
        if (m.data.severity != MarkerSeverity::Warning && m.data.severity != MarkerSeverity::Error)
            continue;
        const int row = m_table->rowCount();
        m_table->insertRow(row);

        const WorkbenchThemeService *theme = m_workbench.themeManager();
        auto *levelItem = new QTableWidgetItem(severityToString(m.data.severity));
        if (theme)
            levelItem->setForeground(QBrush(QColor(severityColor(*theme, m.data.severity))));
        m_table->setItem(row, 0, levelItem);
        m_table->setItem(row, 1, new QTableWidgetItem(m.data.source));
        m_table->setItem(row, 2, new QTableWidgetItem(m.data.message));
        m_table->setItem(row, 3, new QTableWidgetItem(m.resource));
    }
}

// 测试接缝：无 Workbench 的 headless 单测直接喂数据也走 IMarkerService（基准数据源），
// markerChanged 信号触发 reloadFromMarkers 渲染，保证 UI 与测试同一条数据路径。
void MarkersView::appendMessage(const QString &level, const QString &source, const QString &text,
                                const QString &locator)
{
    const MarkerSeverity severity = severityFromLevel(level);
    if (severity != MarkerSeverity::Warning && severity != MarkerSeverity::Error)
        return;
    IMarkerData data;
    data.severity = severity;
    data.message = text;
    data.source = source;
    data.startLineNumber = 1;
    data.startColumn = 1;
    MarkerService::instance().changeOne(source, locator, {data});
}

void MarkersView::clearProblems()
{
    // 对位基准：清 IMarkerService 数据源，markerChanged 触发全表重绘。
    MarkerService::instance().clear();
    m_table->setRowCount(0);
    updateSummary();
}

void MarkersView::updateSummary() { m_summary->setText(QStringLiteral("%1 条").arg(m_table->rowCount())); }

int MarkersView::rowCount() const { return m_table ? m_table->rowCount() : 0; }

} // namespace nextpilot::plotscope::workbench
