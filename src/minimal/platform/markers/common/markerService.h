#pragma once

// 对位 VSCode platform/markers/common/markerService.ts + markers.ts：
// IMarkerService / MarkerService / IMarkerData / IMarker / IResourceMarker /
// MarkerStatistics / IMarkerReadOptions / IMarkerChangeOptions 集中于此。
// 基准 URI 在 C++ 侧以 QString 承载（语言差异，同 IResourceEditorInput→QString 定调）；
// 基准 Event<readonly URI[]> 以 Qt 信号 markerChanged 承载（headless 可链，Qt Core）。

#include "platform/markers/common/markers.h"

#include <QMap>
#include <QObject>
#include <QSet>
#include <QString>
#include <QVector>
#include <optional>

namespace nextpilot::plotscope::markers {

// IMarkerData/IResourceMarker/IMarker/MarkerStatistics/IMarkerReadOptions/IMarkerChangeOptions
// 已归位到 markers.h（基准 markers.ts 的归属文件），本文件经 include 可见。
// 对位基准 markerService.ts:25 DoubleResourceMap<V>（按 owner + resource 两级索引）。
template <typename V> class DoubleResourceMap
{
public:
    void set(const QString &owner, const QString &resource, const V &value) { m_map[owner][resource] = value; }
    std::optional<V> get(const QString &owner, const QString &resource) const
    {
        auto o = m_map.constFind(owner);
        if (o == m_map.constEnd())
            return std::nullopt;
        auto r = o->constFind(resource);
        if (r == o->constEnd())
            return std::nullopt;
        return r.value();
    }
    bool contains(const QString &owner, const QString &resource) const { return get(owner, resource).has_value(); }

private:
    QMap<QString, QMap<QString, V>> m_map;
};

// 对位基准 markerService.ts:91 MarkerStats implements MarkerStatistics。
struct MarkerStats
{
    int errors = 0;
    int warnings = 0;
    int infos = 0;
    int unknowns = 0;
};

// 对位基准 markerService.ts:86 IMarkers（marker owner 集合）。
struct IMarkers
{
    QSet<QString> owners;
};

// 对位基准 markerService.ts IMarkerService + markers.ts:161 MarkerService。
// C++ 承载：单例服务（进程级 INSTANCE），Qt 信号代 Event，QString 代 URI。
class MarkerService : public QObject
{
    Q_OBJECT
public:
    static MarkerService &instance();

    // 对位基准 IMarkerService::getStatistics。
    MarkerStatistics getStatistics() const;
    // 对位基准 IMarkerService::changeOne：owner+resource 下整批替换。
    void changeOne(const QString &owner, const QString &resource, const QVector<IMarkerData> &markers,
                   const IMarkerChangeOptions &options = {});
    // 对位基准 IMarkerService::changeAll。
    void changeAll(const QString &owner, const QVector<IResourceMarker> &data);
    // 对位基准 IMarkerService::remove。
    void remove(const QString &owner, const QVector<QString> &resources);
    // 对位基准 IMarkerService::read(filter?)。
    QVector<IMarker> read(const IMarkerReadOptions &filter = {}) const;
    // 对位基准 IMarkerService::isSourceTruncated。
    bool isSourceTruncated(const QString &resource) const;
    // 对位基准 IMarkerService::clear（markers.ts 实现层）——卸载/复位用。
    void clear();

Q_SIGNALS:
    // 对位基准 IMarkerService::onMarkerChanged: Event<readonly URI[]>。
    void markerChanged(const QVector<QString> &resources);

private:
    MarkerService() = default;
    QVector<IMarker> m_markers;
};

} // namespace nextpilot::plotscope::markers
