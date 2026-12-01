#pragma once

#include "ITelemetryService.h"

#include <QList>

#include <functional>

namespace nextpilot::plotscope::telemetry {

// 默认遥测服务：不落盘、不联网，isOptedIn() 恒 false。只把事件放进有界环形缓冲
// 供诊断/测试断言（默认 1000 条）；真正的上报 sink 只能在 opted-in 后由上层挂接。
class NoopTelemetryService final : public ITelemetryService
{
public:
    using Sink = std::function<void(const TelemetryEvent &)>;

    explicit NoopTelemetryService(int capacity = 1000);

    void sendTelemetryEvent(const QString &name, const QMap<QString, QString> &properties = {},
                            const QMap<QString, double> &measurements = {}) override;

    bool isOptedIn() const override { return false; }

    QList<TelemetryEvent> events() const { return m_events; }
    void clearEvents() { m_events.clear(); }
    int capacity() const { return m_capacity; }
    int droppedCount() const { return m_dropped; }

    // 上报 sink：仅在显式 opted-in 的应用场景注入；默认空 = 不上报。
    void setSink(Sink sink) { m_sink = std::move(sink); }

private:
    int m_capacity;
    int m_dropped = 0;
    QList<TelemetryEvent> m_events;
    Sink m_sink;
};

} // namespace nextpilot::plotscope::telemetry
