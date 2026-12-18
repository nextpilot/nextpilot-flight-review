#include "DatasetTextModel.h"

#include <QStringList>

namespace nextpilot::plotscope::dataengine {

namespace {

constexpr int kSnapshotPixels = 1024;
constexpr int kValueLineCap = 4096;

QString number(double v) { return QString::number(v, 'g', 17); }

} // namespace

QStringList datasetTextModelSchemes()
{
    return {QLatin1String(kDatasetScheme), QLatin1String(kFileScheme), QLatin1String(kStreamScheme),
            QLatin1String(kSerialScheme)};
}

DatasetResource parseDatasetResource(const foundation::URI &uri)
{
    DatasetResource out;
    const QString scheme = uri.scheme();

    // 已摄取数据集的通道：dataset:/<id>/<table>/<column>。
    if (scheme == QLatin1String(kDatasetScheme))
    {
        const QStringList parts = uri.path().split(QLatin1Char('/'), Qt::SkipEmptyParts);
        if (parts.size() < 3)
            return out;
        out.origin = parts.at(0);
        out.table = parts.at(1);
        out.column = parts.at(2);
        out.valid = true;
        return out;
    }

    // 外部资源：file:/abs/log.ulg?table=imu&column=x、stream:/<id>?...、serial:/COM3?...。
    // scheme + path 是资源身份，table/column 走 query（对位 VSCode URI 的查询段语义）。
    if (scheme == QLatin1String(kFileScheme) || scheme == QLatin1String(kStreamScheme) ||
        scheme == QLatin1String(kSerialScheme))
    {
        out.origin = scheme + QLatin1Char(':') + uri.path();
        const QStringList pairs = uri.query().split(QLatin1Char('&'), Qt::SkipEmptyParts);
        for (const QString &pair : pairs)
        {
            const int eq = pair.indexOf(QLatin1Char('='));
            if (eq < 0)
                continue;
            const QString key = pair.left(eq);
            const QString value = pair.mid(eq + 1);
            if (key == QStringLiteral("table"))
                out.table = value;
            else if (key == QStringLiteral("column"))
                out.column = value;
        }
        out.valid = !out.table.isEmpty() && !out.column.isEmpty();
        return out;
    }

    return out;
}

foundation::URI makeDatasetResourceUri(const QString &origin, const QString &table, const QString &column)
{
    return foundation::URI(QStringLiteral("dataset"), {}, QStringLiteral("/%1/%2/%3").arg(origin, table, column));
}

QString DatasetTextSnapshot::read() const
{
    QStringList lines;
    lines.reserve(m_lod.size() + 1);
    lines.append(QStringLiteral("x,min,max"));
    for (const LodTriple &triple : m_lod)
        lines.append(QStringLiteral("%1,%2,%3").arg(number(triple.x), number(triple.min), number(triple.max)));
    return lines.join(QLatin1Char('\n'));
}

DatasetChannelTextModel::DatasetChannelTextModel(Dataset dataset, const QString &origin, const QString &table,
                                                 const QString &column, foundation::URI uri)
    : m_dataset(std::move(dataset)), m_origin(origin), m_table(table), m_column(column), m_uri(std::move(uri))
{
}

int DatasetChannelTextModel::getVersionId() const { return static_cast<int>(m_dataset.generation()); }

QString DatasetChannelTextModel::getValue() const
{
    const Table *table = m_dataset.table(m_table);
    const int rows = table ? table->rows : 0;
    const int cap = qMin(rows, kValueLineCap);
    QStringList lines;
    lines.reserve(cap + 1);
    lines.append(QStringLiteral("t,value"));
    for (int row = 0; row < cap; ++row)
        lines.append(getLineContent(row + 1));
    return lines.join(QLatin1Char('\n'));
}

std::unique_ptr<editor::ITextSnapshot> DatasetChannelTextModel::createSnapshot() const
{
    const Table *table = m_dataset.table(m_table);
    if (!table)
        return std::make_unique<DatasetTextSnapshot>(QVector<LodTriple>{});
    return std::make_unique<DatasetTextSnapshot>(lodMinMax(table->firstTimeNs, table->lastTimeNs, kSnapshotPixels));
}

int DatasetChannelTextModel::getLineCount() const
{
    const Table *table = m_dataset.table(m_table);
    return table ? table->rows : 0;
}

QString DatasetChannelTextModel::getLineContent(int lineNumber) const
{
    if (lineNumber < 1 || lineNumber > getLineCount())
        return {};
    QVector<double> time;
    QVector<double> value;
    if (m_dataset.readTimeRows(m_table, lineNumber - 1, 1, time) != 1 ||
        m_dataset.readColumnRows(m_table, m_column, lineNumber - 1, 1, value) != 1)
        return {};
    return QStringLiteral("%1,%2").arg(number(time.first()), number(value.first()));
}

void DatasetChannelTextModel::dispose()
{
    if (m_disposed)
        return;
    m_disposed = true;
    m_willDispose.fire();
}

QVector<LodTriple> DatasetChannelTextModel::lodMinMax(TimeNs t0Ns, TimeNs t1Ns, int px) const
{
    return m_dataset.lodMinMax(m_table, m_column, t0Ns, t1Ns, px);
}

} // namespace nextpilot::plotscope::dataengine
