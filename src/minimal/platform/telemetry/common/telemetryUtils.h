#pragma once

// VSCode `platform/telemetry/common/telemetryUtils.ts`：NullTelemetryServiceShape 实现（接口在 telemetry.h）。
#include "base/common/uri.h"
#include "platform/telemetry/common/telemetry.h"

#include <QMap>
#include <QVariantMap>
#include <functional>
#include <optional>

namespace nextpilot::plotscope::telemetry {

// === 以下逐项对位 telemetryUtils.ts 具名契约 ===

// telemetryUtils.ts:23 TelemetryTrustedValue<T>。
template <typename T> class TelemetryTrustedValue
{
public:
    explicit TelemetryTrustedValue(T value) : value(std::move(value)) {}
    bool isTrustedTelemetryValue = true;
    T value;
};

// telemetryUtils.ts:48 NullEndpointTelemetryService implements ICustomEndpointTelemetryService。
class NullEndpointTelemetryService final : public ICustomEndpointTelemetryService
{
public:
    void publicLog(const ITelemetryEndpoint &, const QString &, const ITelemetryData &) override {}
    void publicLogError(const ITelemetryEndpoint &, const QString &, const ITelemetryData &) override {}
};

// telemetryUtils.ts:63 ITelemetryAppender。
class ITelemetryAppender
{
public:
    virtual ~ITelemetryAppender() = default;
    virtual void log(const QString &eventName, const ITelemetryData &data) = 0;
    virtual void flush(std::function<void()> done) = 0;
};

// telemetryUtils.ts:79 URIDescriptor。
struct URIDescriptor
{
    std::optional<QString> mimeType;
    std::optional<QString> scheme;
    std::optional<QString> ext;
    std::optional<QString> path;
};

// telemetryUtils.ts:163 Properties（[key:string]:string）。
struct Properties
{
    QMap<QString, QString> values;
};

// telemetryUtils.ts:167 Measurements（[key:string]:number）。
struct Measurements
{
    QMap<QString, double> values;
};

// telemetryUtils.ts:209 IRemoteAuthoringConfig。
struct IRemoteAuthoringConfig
{
    QVariantMap remoteExtensionTips;
    QVariantMap virtualWorkspaceExtensionTips;
};

// telemetryUtils.ts:275 IPathEnvironment。
struct IPathEnvironment
{
    QString appRoot;
    QString extensionsPath;
    QString userDataPath;
    foundation::URI userHome;
    foundation::URI tmpDir;
};

class NullTelemetryServiceShape final : public ITelemetryService
{
public:
    void publicLog(const QString &name, const QMap<QString, QString> &properties = {},
                   const QMap<QString, double> &measurements = {}) override;
    TelemetryLevel telemetryLevel() const override { return TelemetryLevel::Off; }
};

} // namespace nextpilot::plotscope::telemetry
