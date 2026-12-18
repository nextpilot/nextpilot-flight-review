#include "Recorders.h"

#include "McapCodec.h"
#include "RawCodec.h"
#include "RecordingBackend.h"
#include "RecordingFormat.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QVariantMap>

#include <algorithm>

namespace nextpilot::plotscope::rec {

struct Recorders::Entry
{
    RecorderInfo info;
    std::shared_ptr<Recorder> recorder;
};

Recorders::Recorders()
{
    // 进程启动期登记内置机制选项（raw/mcap × file/udp）。
    // 幂等：Hub 内部对重复 id 先到者为准。
    RecordingFormatRegistry::installBuiltinFormats();
    RecordingBackendRegistry::installBuiltinBackends();
}

Recorders::~Recorders() { stopAll(); }

int Recorders::start(const QString &formatId, const QString &backendId, const QString &endpoint, const QString &topic,
                     QString *err, int sourceId)
{
    if (endpoint.isEmpty())
    {
        if (err)
            *err = QStringLiteral("录制端点不能为空");
        return -1;
    }

    // header/schema 记录来源元信息：格式自包含（mcap 回放无需外部模板）。
    QJsonObject meta;
    meta.insert(QStringLiteral("format"), formatId);
    meta.insert(QStringLiteral("backend"), backendId);
    meta.insert(QStringLiteral("endpoint"), endpoint);
    const QByteArray headerJson = QJsonDocument(meta).toJson(QJsonDocument::Compact);

    QString createErr;
    auto rec = Recorder::create(formatId, backendId, endpoint, headerJson, &createErr);
    if (!rec.ok())
    {
        if (err)
            *err = createErr.isEmpty() ? rec.error().message : createErr;
        return -1;
    }

    const int id = m_nextId++;
    auto *entry = new Entry();
    entry->info.id = id;
    entry->info.sourceId = sourceId;
    entry->info.formatId = formatId;
    entry->info.backendId = backendId;
    entry->info.endpoint = endpoint;
    entry->info.topic = topic.isEmpty() ? QStringLiteral("/data") : topic;
    entry->info.open = true;
    entry->recorder = rec.value();
    m_entries.insert(id, entry);
    return id;
}

int Recorders::writeForSource(int sourceId, const QByteArray &payload, quint64 timeNs, QString *err)
{
    int written = 0;
    for (Entry *entry : m_entries)
    {
        if (!entry || !entry->recorder || !entry->info.open)
            continue;
        // -1 = 录制所有源；>=0 只录绑定源。
        if (entry->info.sourceId >= 0 && entry->info.sourceId != sourceId)
            continue;
        QString oneErr;
        if (entry->recorder->writeMessage(entry->info.topic, payload, timeNs, &oneErr))
        {
            entry->info.bytes = entry->recorder->bytesWritten();
            ++written;
        }
        else if (err && oneErr.isEmpty() == false && written == 0)
        {
            *err = oneErr; // 只回报第一条失败，避免覆盖已成功路的进度
        }
    }
    return written;
}

bool Recorders::writeMessage(int id, const QByteArray &payload, quint64 timeNs, QString *err)
{
    Entry *entry{m_entries.value(id, nullptr)};
    if (!entry || !entry->recorder)
    {
        if (err)
            *err = QStringLiteral("录制路不存在: %1").arg(id);
        return false;
    }
    if (!entry->recorder->writeMessage(entry->info.topic, payload, timeNs, err))
        return false;
    entry->info.bytes = entry->recorder->bytesWritten();
    return true;
}

bool Recorders::writeBytes(int id, const QByteArray &data, QString *err)
{
    Entry *entry{m_entries.value(id, nullptr)};
    if (!entry || !entry->recorder)
    {
        if (err)
            *err = QStringLiteral("录制路不存在: %1").arg(id);
        return false;
    }
    if (!entry->recorder->writeBytes(data, err))
        return false;
    entry->info.bytes = entry->recorder->bytesWritten();
    return true;
}

bool Recorders::stop(int id, QString *err)
{
    Entry *entry{m_entries.take(id)};
    if (!entry)
    {
        if (err)
            *err = QStringLiteral("录制路不存在: %1").arg(id);
        return false;
    }
    const bool ok = entry->recorder ? entry->recorder->close(err) : true;
    delete entry;
    return ok;
}

void Recorders::stopAll()
{
    for (Entry *entry : m_entries)
    {
        if (entry->recorder)
            entry->recorder->close(nullptr);
        delete entry;
    }
    m_entries.clear();
}

QVariantList Recorders::formatOptions() const
{
    QVariantList out;
    for (const QString &id : RecordingFormatRegistry::ids())
    {
        const auto *f = RecordingFormatRegistry::format(id);
        out.append(QVariantMap{{QStringLiteral("id"), id},
                               {QStringLiteral("displayName"), f ? f->displayName : id},
                               {QStringLiteral("description"), f ? f->description : QString()}});
    }
    return out;
}

QVariantList Recorders::backendOptions() const
{
    QVariantList out;
    for (const QString &id : RecordingBackendRegistry::ids())
    {
        const auto *b = RecordingBackendRegistry::backend(id);
        out.append(QVariantMap{{QStringLiteral("id"), id},
                               {QStringLiteral("displayName"), b ? b->displayName : id},
                               {QStringLiteral("description"), b ? b->description : QString()}});
    }
    return out;
}

QVariantList Recorders::list() const
{
    QVariantList rows;
    // 按 id 升序遍历，保证状态显示稳定。
    QList<int> ids = m_entries.keys();
    std::sort(ids.begin(), ids.end());
    for (int id : ids)
    {
        const Entry *entry = m_entries.value(id, nullptr);
        if (!entry)
            continue;
        QVariantMap row;
        row.insert(QStringLiteral("id"), entry->info.id);
        row.insert(QStringLiteral("sourceId"), entry->info.sourceId);
        row.insert(QStringLiteral("format"), entry->info.formatId);
        row.insert(QStringLiteral("backend"), entry->info.backendId);
        row.insert(QStringLiteral("endpoint"), entry->info.endpoint);
        row.insert(QStringLiteral("topic"), entry->info.topic);
        row.insert(QStringLiteral("bytes"), entry->info.bytes);
        row.insert(QStringLiteral("open"), entry->info.open);
        rows.append(row);
    }
    return rows;
}

const RecorderInfo *Recorders::info(int id) const
{
    const Entry *entry{m_entries.value(id, nullptr)};
    return entry ? &entry->info : nullptr;
}

} // namespace nextpilot::plotscope::rec
