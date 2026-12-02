#pragma once

// VSCode `ITelemetryService`（platform/telemetry/common/telemetry.ts）的最小对位。
//
// 只做事件采集接缝：publicLog(name, properties, measurements) + telemetryLevel 查询。
// 官方用 TelemetryLevel 枚举（Off/Crash/Error/All）而非布尔 opted-in；本接口对齐该口径。
// 默认实现不落盘、不联网（NullTelemetryService）——上报通道另卡，且必须在开启遥测后才挂接。
// 纯数据，无 QWidget，headless 可测。

#include "ServiceIdentifier.h"

#include <QMap>
#include <QString>

namespace nextpilot::plotscope::telemetry {

enum class TelemetryLevel
{
    Off,
    Crash,
    Error,
    All
};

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

    virtual void publicLog(const QString &name, const QMap<QString, QString> &properties = {},
                           const QMap<QString, double> &measurements = {}) = 0;

    virtual TelemetryLevel telemetryLevel() const = 0;
};

} // namespace nextpilot::plotscope::telemetry

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<telemetry::ITelemetryService>
{
    static QString value() { return QStringLiteral("vscode.telemetry"); }
};
} // namespace nextpilot::plotscope::instantiation
