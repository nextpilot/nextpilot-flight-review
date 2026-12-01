#pragma once

// VSCode `ITelemetryService`（platform/telemetry/common）的最小对位。
//
// 只做"事件采集接缝"：sendTelemetryEvent(name, properties, measurements) +  opted-in
// 查询。默认实现不落盘、不联网（NoopTelemetryService）——任何上报通道另卡，且必须
// 在用户 opted-in 后才可挂接。纯数据，无 QWidget，headless 可测。

#include "ServiceIdentifier.h"

#include <QMap>
#include <QString>

namespace nextpilot::plotscope::telemetry {

struct TelemetryEvent
{
    QString name;
    QMap<QString, QString> properties;
    QMap<QString, double> measurements;
};

class ITelemetryService
{
public:
    virtual ~ITelemetryService() = default;

    virtual void sendTelemetryEvent(const QString &name, const QMap<QString, QString> &properties = {},
                                    const QMap<QString, double> &measurements = {}) = 0;

    virtual bool isOptedIn() const = 0;
};

} // namespace nextpilot::plotscope::telemetry

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<telemetry::ITelemetryService>
{
    static QString value() { return QStringLiteral("vscode.telemetry"); }
};
} // namespace nextpilot::plotscope::instantiation
