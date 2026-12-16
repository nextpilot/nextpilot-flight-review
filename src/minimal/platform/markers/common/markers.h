#pragma once

// 对位 VSCode `src/vs/platform/markers/common/markers.ts`：MarkerSeverity 分级契约。
// 位值 1/2/4/8 与基准 `markers.ts:62` 完全一致；compare 按严重度降序（基准 namespace
// MarkerSeverity.compare 即 b - a）。纯声明、无 Widgets/业务依赖，属 platform 层。

#include "base/common/uri.h"

#include <QList>
#include <QVariant>
#include <QString>
#include <functional>
#include <optional>

namespace nextpilot::plotscope::markers {

// 对位基准 markers.ts:13 IMarkerReadOptions。
// 本仓承载：owner/resource 用 QString（与 IMarker 一致），severities/take/ignoreResourceFilters 补基准字段。
struct IMarkerReadOptions
{
    QString owner;
    QString resource;
    std::optional<int> severities;
    std::optional<int> take;
    std::optional<bool> ignoreResourceFilters;
};

// 对位基准 markers.ts:21 IMarkerChangeOptions。
struct IMarkerChangeOptions
{
    std::optional<bool> isTruncated;
};

// 对位基准 markers.ts:48 IRelatedInformation。
struct IRelatedInformation
{
    foundation::URI resource;
    QString message;
    int startLineNumber = 0;
    int startColumn = 0;
    int endLineNumber = 0;
    int endColumn = 0;
};

// 对位基准 markers.ts:57 MarkerTag（const enum）。
enum class MarkerTag
{
    Unnecessary = 1,
    Deprecated = 2
};

// 对位 VSCode `MarkerSeverity`（markers.ts:62）。
enum class MarkerSeverity
{
    Hint = 1,
    Info = 2,
    Warning = 4,
    Error = 8,
};

// 对位基准 `MarkerSeverity.compare`（markers.ts:71）：按严重度降序。
inline int compare(MarkerSeverity a, MarkerSeverity b) { return static_cast<int>(b) - static_cast<int>(a); }

// 对位基准 `MarkerSeverity.toString`（markers.ts:80）：Error/Warning/Info/Hint 显示名。
QString toString(MarkerSeverity severity);

// 本仓适配：message level 字符串（info/warn/error/debug）→ MarkerSeverity（未识别按 Hint）。
// 基准无此函数（VSCode 消息流不带 level 字符串），属 C++ 侧适配层。
MarkerSeverity severityFromLevel(const QString &level);

// 对位基准 markers.ts:115 IMarkerData（已归位：原在 markerService.h）。
// 本仓承载：code 用 QString、URI 类字段用 QString（基准 code 的 {value,target} 分支用 QVariant 承载
// 会破坏消费端，故 code 保持 QString + 另设 codeTarget 承载 target 分支）。
struct IMarkerData
{
    QString code;
    MarkerSeverity severity = MarkerSeverity::Hint;
    QString message;
    QString source;
    int startLineNumber = 0;
    int startColumn = 0;
    int endLineNumber = 0;
    int endColumn = 0;
    int modelVersionId = 0;
    std::optional<QList<IRelatedInformation>> relatedInformation;
    std::optional<QList<MarkerTag>> tags;
    std::optional<QString> origin;
};

// 对位基准 markers.ts:130 IResourceMarker。本仓 resource 用 QString（与消费端一致）。
struct IResourceMarker
{
    QString resource;
    IMarkerData marker;
};

// 对位基准 markers.ts:135 IMarker（本仓以 data 聚合 IMarkerData，字段语义对位基准平铺成员）。
struct IMarker
{
    QString owner;
    QString resource;
    IMarkerData data;
};

// 对位基准 markers.ts:152 MarkerStatistics。
struct MarkerStatistics
{
    int errors = 0;
    int warnings = 0;
    int infos = 0;
    int unknowns = 0;
};

// 对位基准 markers.ts:25 IMarkerService（Promise/Event 用回调/信号承载）。
struct IMarkerService
{
    virtual ~IMarkerService() = default;
    using Done = std::function<void()>;
    virtual MarkerStatistics getStatistics() const = 0;
    virtual bool isSourceTruncated(const foundation::URI &resource) const = 0;
    virtual void changeOne(const QString &owner, const foundation::URI &resource, const QList<IMarkerData> &markers,
                           const IMarkerChangeOptions &options) = 0;
    virtual void changeAll(const QString &owner, const QList<IResourceMarker> &markers,
                           const IMarkerChangeOptions &options) = 0;
    virtual void remove(const QString &owner, const std::optional<foundation::URI> &resource = std::nullopt,
                        const std::optional<QString> &source = std::nullopt) = 0;
    virtual QList<IMarker> read(const IMarkerReadOptions &options) const = 0;
};

} // namespace nextpilot::plotscope::markers
