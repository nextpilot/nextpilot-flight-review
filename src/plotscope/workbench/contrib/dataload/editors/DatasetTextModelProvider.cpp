#include "DatasetTextModelProvider.h"

#include "DatasetTable.h"
#include "DataEngineService.h"

#include <QFileInfo>
#include <QHash>
#include <QStringList>
#include <QUuid>

namespace nextpilot::plotscope::dataengine {

namespace {

QString resolveTableName(const Dataset *dataset, const QString &wanted)
{
    for (const QString &name : dataset->tableNames())
        if (name.compare(wanted, Qt::CaseInsensitive) == 0)
            return name;
    return {};
}

QString resolveColumnName(const Table *table, const QString &wanted)
{
    if (!table)
        return {};
    for (const Column &column : table->columns)
        if (column.name.compare(wanted, Qt::CaseInsensitive) == 0)
            return column.name;
    return {};
}

const Dataset *resolveDataset(const QString &origin, data::IDataEngineService *service)
{
    if (!service)
        return nullptr;
    bool ok = false;
    const DatasetId id = origin.toInt(&ok);
    if (ok)
        return service->datasets().get(id);

    // file:/abs/path/log.ulg → 用文件名（去扩展）匹配摄取后的数据集名。
    QString wanted = origin;
    if (origin.startsWith(QStringLiteral("file:")))
        wanted = QFileInfo(origin.mid(5)).completeBaseName();

    for (DatasetId candidate : service->datasets().ids())
    {
        const Dataset *ds = service->datasets().get(candidate);
        if (ds && ds->name().compare(wanted, Qt::CaseInsensitive) == 0)
            return ds;
    }
    return nullptr;
}

} // namespace

DatasetTextModelContentProvider::DatasetTextModelContentProvider(DataEngineService *service) : m_service(service) {}

DatasetTextModelContentProvider::~DatasetTextModelContentProvider()
{
    if (m_datasetAddedConnection)
        QObject::disconnect(m_datasetAddedConnection);
}

std::shared_ptr<base::Deferred<editor::ITextModel>>
DatasetTextModelContentProvider::provideTextContent(const foundation::URI &resource)
{
    auto deferred = std::make_shared<base::Deferred<editor::ITextModel>>();
    const DatasetResource parsed = parseDatasetResource(resource);
    if (!parsed.valid)
    {
        deferred->reject(QStringLiteral("cannot resolve resource '%1'").arg(resource.toString()));
        return deferred;
    }

    const Dataset *found = resolveDataset(parsed.origin, m_service);
    if (!found)
    {
        if (resource.scheme() == QLatin1String(kDatasetScheme))
        {
            // dataset:/ 直指数据集：解析不到即错误终态。
            deferred->reject(QStringLiteral("cannot resolve resource '%1'").arg(resource.toString()));
            return deferred;
        }
        // file:/stream:/serial: 外部资源还没被打开/摄取：不 reject，挂起借条，
        // 等 DatasetTable::datasetAdded 到达后 resolve（对位 Promise 的外部事件完成）。
        // 本类按契约持有 Deferred 直至 settle（resolver 只桥接终态，不代持）。
        m_pending[parsed.origin].append(PendingRequest{resource, parsed.table, parsed.column, deferred});
        ensureWatchingDatasets();
        return deferred;
    }

    const QString table = resolveTableName(found, parsed.table);
    const QString column = resolveColumnName(found->table(table), parsed.column);
    if (table.isEmpty() || column.isEmpty())
    {
        deferred->reject(QStringLiteral("cannot resolve resource '%1'").arg(resource.toString()));
        return deferred;
    }
    // Dataset 是共享句柄（QSharedDataPointer），按值持有不复制列数据。
    deferred->resolve(std::shared_ptr<editor::ITextModel>(
        new DatasetChannelTextModel(*found, parsed.origin, table, column, resource)));
    return deferred;
}

void DatasetTextModelContentProvider::ensureWatchingDatasets()
{
    if (m_watchingDatasets || !m_service)
        return;
    m_watchingDatasets = true;
    m_signalContext = std::make_unique<QObject>();
    m_datasetAddedConnection = QObject::connect(&m_service->datasets(), &DatasetTable::datasetAdded,
                                                m_signalContext.get(), [this](DatasetId id) { resolvePending(id); });
}

void DatasetTextModelContentProvider::resolvePending(dataset::DatasetId id)
{
    if (!m_service)
        return;
    const Dataset *dataset = m_service->datasets().get(id);
    if (!dataset)
        return;

    for (auto it = m_pending.begin(); it != m_pending.end();)
    {
        // origin 匹配：dataset id 直配，或文件名（去扩展）匹配数据集名。
        bool matches = false;
        bool ok = false;
        const DatasetId wantedId = it.key().toInt(&ok);
        if (ok)
            matches = (wantedId == id);
        else
        {
            QString wanted = it.key();
            if (wanted.startsWith(QStringLiteral("file:")))
                wanted = QFileInfo(wanted.mid(5)).completeBaseName();
            matches = (dataset->name().compare(wanted, Qt::CaseInsensitive) == 0);
        }
        if (!matches)
        {
            ++it;
            continue;
        }

        // 该 origin 下所有挂起借条都由本次到达的数据集满足（表/列名直传模型惰性取数）。
        for (PendingRequest &request : it.value())
        {
            // Dataset 是共享句柄，按值持有不复制列数据。
            auto model = std::make_unique<DatasetChannelTextModel>(*dataset, it.key(), request.table, request.column,
                                                                   request.uri);
            request.deferred->resolve(std::shared_ptr<editor::ITextModel>(std::move(model)));
        }
        it = m_pending.erase(it);
    }
}

} // namespace nextpilot::plotscope::dataengine
