#include "telemetry/NoopTelemetryService.h"

namespace nextpilot::plotscope::telemetry {

NoopTelemetryService::NoopTelemetryService(int capacity) : m_capacity(capacity > 0 ? capacity : 1) {}

void NoopTelemetryService::sendTelemetryEvent(const QString &name, const QMap<QString, QString> &properties,
                                              const QMap<QString, double> &measurements)
{
    TelemetryEvent event;
    event.name = name;
    event.properties = properties;
    event.measurements = measurements;

    if (m_events.size() >= m_capacity)
    {
        m_events.removeFirst();
        ++m_dropped;
    }
    m_events.append(event);
    if (m_sink)
        m_sink(event);
}

} // namespace nextpilot::plotscope::telemetry
