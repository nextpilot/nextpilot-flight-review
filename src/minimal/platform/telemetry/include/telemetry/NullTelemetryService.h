#pragma once

#include "ITelemetryService.h"

namespace nextpilot::plotscope::telemetry {

// 默认遥测服务：纯 noop——不落盘、不联网、不缓存，publicLog 不产生任何可观测副作用。
// telemetryLevel() 恒 Off。需要真实上报时，在组合阶段注册另一个 ITelemetryService 实现替换，
// 而不是给 noop 实现挂 sink（官方亦无 setSink/events 等自定义 API）。
class NullTelemetryService final : public ITelemetryService
{
public:
    void publicLog(const QString &name, const QMap<QString, QString> &properties = {},
                   const QMap<QString, double> &measurements = {}) override;

    TelemetryLevel telemetryLevel() const override { return TelemetryLevel::Off; }
};

} // namespace nextpilot::plotscope::telemetry
