#include "workbench/contrib/markers/browser/markers.contribution.h"

#include "platform/markers/common/markerService.h"
#include "workbench/common/contributions.h" // WorkbenchPhase 归位基准 contributions.ts
#include "workbench/browser/parts/statusbar/statusbarPart.h"

#include <QObject>
#include <QStringList>

namespace nextpilot::plotscope::workbench {

namespace {

using nextpilot::plotscope::markers::MarkerService;
using nextpilot::plotscope::markers::MarkerStatistics;

// 基准 markers.contribution.ts:669 getMarkersText / :643 getMarkersTooltip / :679 packNumber。
// 本仓渲染层对含 codicon 的 text 只取首段图标、不显示数字（statusbarPart.cpp:115 的平台特例）；
// 为让"错误/警告计数"这一功能本身可见（铁律：只豁免载体形态，不豁免功能正确性），
// 本项用纯文本符号 + 数字呈现，图标语义用 unicode（✕ error / ⚠ warning / ⓘ info），
// ariaLabel/tooltip 保留基准英文文案。属已裁决的"Qt 无 codicon 字体"形态差异。
QString packNumber(int n)
{
    if (n > 9999)
        return QStringLiteral("10K+");
    if (n > 999)
        return QString::number(n).left(1) + QStringLiteral("K");
    return QString::number(n);
}

} // namespace

MarkersStatusBarContributions::MarkersStatusBarContributions(const instantiation::ServicesAccessor &accessor)
    : m_statusbar(accessor.get(Extensions::StatusbarSpecs))
{
    if (!m_statusbar)
        return;

    // 对位基准 markers.contribution.ts:583：addEntry(getMarkersItem(), 'status.problems', LEFT, 50)。
    IStatusbarEntry entry;
    entry.name = QStringLiteral("Problems");
    entry.text = text();
    entry.ariaLabel = tooltip();
    entry.tooltip = tooltip();
    // 基准 command 'workbench.actions.view.toggleProblems'：本仓以同名真实命令打开并聚焦 Problems。
    entry.command = QStringLiteral("workbench.actions.view.toggleProblems");
    m_problems = m_statusbar->addEntry(entry, QStringLiteral("status.problems"), StatusbarAlignment::LEFT, 50);

    // 对位基准 markerService.onMarkerChanged(() => item.update(getMarkersItem()))。
    m_markerConnection =
        QObject::connect(&MarkerService::instance(), &MarkerService::markerChanged, [this]() { refresh(); });
}

MarkersStatusBarContributions::~MarkersStatusBarContributions() { dispose(); }

void MarkersStatusBarContributions::dispose()
{
    if (m_markerConnection)
    {
        QObject::disconnect(m_markerConnection);
        m_markerConnection = QMetaObject::Connection{};
    }
    if (m_problems)
    {
        m_problems->dispose();
        m_problems = nullptr;
    }
}

void MarkersStatusBarContributions::refresh()
{
    if (!m_problems)
        return;
    IStatusbarEntry entry;
    entry.name = QStringLiteral("Problems");
    entry.text = text();
    entry.ariaLabel = tooltip();
    entry.tooltip = tooltip();
    entry.command = QStringLiteral("workbench.actions.view.toggleProblems");
    m_problems->update(entry);
}

QString MarkersStatusBarContributions::text() const
{
    const MarkerStatistics stats = MarkerService::instance().getStatistics();
    // 基准 getMarkersText：errors/warnings 恒显示，infos 仅 >0 时追加。
    const QString body = QStringLiteral("✕ %1  ⚠ %2").arg(packNumber(stats.errors), packNumber(stats.warnings));
    if (stats.infos > 0)
        return body + QStringLiteral("  ⓘ ") + packNumber(stats.infos);
    return body;
}

QString MarkersStatusBarContributions::tooltip() const
{
    const MarkerStatistics stats = MarkerService::instance().getStatistics();
    QStringList titles;
    if (stats.errors > 0)
        titles << QStringLiteral("Errors: %1").arg(stats.errors);
    if (stats.warnings > 0)
        titles << QStringLiteral("Warnings: %1").arg(stats.warnings);
    if (stats.infos > 0)
        titles << QStringLiteral("Infos: %1").arg(stats.infos);
    if (titles.isEmpty())
        return QStringLiteral("No Problems");
    return titles.join(QStringLiteral(", "));
}

// 进程级注册（对位基准 registerWorkbenchContribution2(MarkersStatusBarContributions,
// MarkersStatusBarContributions, LifecyclePhase.Restored)，见 markers.contribution.ts:723）。
namespace {
struct MarkersStatusRegistration
{
    MarkersStatusRegistration() noexcept
    {
        registerWorkbenchContribution2(
            QStringLiteral("workbench.contrib.markersStatus"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<MarkersStatusBarContributions>(a).release();
            },
            WorkbenchPhase::AfterRestored);
    }
};
[[maybe_unused]] const MarkersStatusRegistration g_markersStatusRegistration;
} // namespace

} // namespace nextpilot::plotscope::workbench
