#include "telemetry/NoopTelemetryService.h"

namespace nextpilot::plotscope::telemetry {

void NoopTelemetryService::publicLog(const QString &, const QMap<QString, QString> &, const QMap<QString, double> &) {}

} // namespace nextpilot::plotscope::telemetry
