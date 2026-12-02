#include "telemetry/NullTelemetryService.h"

namespace nextpilot::plotscope::telemetry {

void NullTelemetryService::publicLog(const QString &, const QMap<QString, QString> &, const QMap<QString, double> &) {}

} // namespace nextpilot::plotscope::telemetry
