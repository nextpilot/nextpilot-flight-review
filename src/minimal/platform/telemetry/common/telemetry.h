#pragma once

// VSCode `ITelemetryService`（platform/telemetry/common/telemetry.ts）的最小对位。
//
// 只做事件采集接缝：publicLog(name, properties, measurements) + telemetryLevel 查询。
// 官方用 TelemetryLevel 枚举（Off/Crash/Error/All）而非布尔 opted-in；本接口对齐该口径。
// 默认实现不落盘、不联网（NullTelemetryServiceShape）——上报通道另卡，且必须在开启遥测后才挂接。
// 实现见 telemetryUtils.h/.cpp（基准 platform/telemetry/common/telemetryUtils.ts）。
// 纯数据，无 QWidget，headless 可测。

#include "platform/instantiation/common/instantiation.h"

#include <QMap>
#include <QVariant>
#include <QVariantMap>
#include <QString>
#include <optional>

namespace nextpilot::plotscope::telemetry {

enum class TelemetryLevel
{
    Off,
    Crash,
    Error,
    All
};

// 本仓的事件信封：基准 telemetry.ts 只有 ITelemetryData（:11）而没有 name/properties/measurements
// 这层具名结构，故此处无基准名可对位，属 C++ 侧承载；ITelemetryData 见下，逐字段对位基准。
struct TelemetryEvent
{
    QString name;
    QMap<QString, QString> properties;
    QMap<QString, double> measurements;
};

// 对位基准 telemetry.ts:11 ITelemetryData。
struct ITelemetryData
{
    std::optional<QString> from;
    std::optional<QString> target;
    QVariantMap data; // [key: string]: string | unknown | undefined
};

// 对位基准 telemetry.ts:85 ITelemetryEndpoint。
struct ITelemetryEndpoint
{
    QString id;
    QString aiKey;
    bool sendErrorTelemetry = false;
};

// 对位基准 telemetry.ts:93 ICustomEndpointTelemetryService。
class ICustomEndpointTelemetryService
{
public:
    virtual ~ICustomEndpointTelemetryService() = default;
    virtual void publicLog(const ITelemetryEndpoint &endpoint, const QString &eventName,
                           const ITelemetryData &data) = 0;
    virtual void publicLogError(const ITelemetryEndpoint &endpoint, const QString &eventName,
                                const ITelemetryData &data) = 0;
};

// 对位基准 telemetry.ts:121 TelemetryConfiguration（const enum）。
enum class TelemetryConfiguration
{
    OFF,
    CRASH,
    ERROR,
    ON
};

// 对位基准 telemetry.ts:128 ICommonProperties。
struct ICommonProperties
{
    QVariantMap properties; // [key: string]: string | undefined
};

class ITelemetryService
{
public:
    virtual ~ITelemetryService() = default;

    virtual void publicLog(const QString &name, const QMap<QString, QString> &properties = {},
                           const QMap<QString, double> &measurements = {}) = 0;

    // 对位基准 publicLog2<E,T>()：C++ 无 TS GDPR 泛型类型检查，退化为与 publicLog 同签名
    // （语言差异）；语义为"已隐私审批的事件"，Null 实现下与 publicLog 同行为。
    virtual void publicLog2(const QString &name, const QMap<QString, QString> &properties = {},
                            const QMap<QString, double> &measurements = {})
    {
        publicLog(name, properties, measurements);
    }

    // 对位基准 publicLogError()：错误遥测事件。
    virtual void publicLogError(const QString &name, const QMap<QString, QString> &properties = {},
                                const QMap<QString, double> &measurements = {})
    {
        (void)name;
        (void)properties;
        (void)measurements;
    }

    // 对位基准 publicLogError2<E,T>()：已审批的错误事件（C++ 退化同 publicLogError）。
    virtual void publicLogError2(const QString &name, const QMap<QString, QString> &properties = {},
                                 const QMap<QString, double> &measurements = {})
    {
        publicLogError(name, properties, measurements);
    }

    // 对位基准 sendErrorTelemetry: boolean（是否发送错误遥测）。Null 实现恒 false。
    virtual bool sendErrorTelemetry() const { return false; }

    virtual TelemetryLevel telemetryLevel() const = 0;

    // === 功能裁剪豁免（基准有但 Null 实现无意义）===
    // sessionId / machineId / devDeviceId / firstSessionDate / setExperimentProperty /
    // setCommonProperty：遥测身份与公共属性，本仓不联网不上报，加入即空壳，暂不搬。
};

} // namespace nextpilot::plotscope::telemetry

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<telemetry::ITelemetryService>
{
    static QString value() { return QStringLiteral("telemetryService"); }
};
} // namespace nextpilot::plotscope::instantiation

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::telemetry::ITelemetryService>
    TelemetryService{"telemetryService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
