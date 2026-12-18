#include "DataFileViewerProvider.h"

#include "DataTableModel.h"
#include "Dataset.h"
#include "FileIngest.h"
#include "ParserCatalog.h"

#include <QComboBox>
#include <QFileInfo>
#include <QHeaderView>
#include <QLabel>
#include <QTableView>
#include <QUrl>
#include <QVBoxLayout>

namespace nextpilot::plotscope::data {

// 一次解析的产物：所有页签共享，最后一个引用归零即析构。
struct DataFileViewerProvider::CacheEntry
{
    dataengine::Dataset dataset;
    QString table;
    QString path;
};

namespace {

using dataengine::Dataset;

// 资源标识转本地绝对路径：裸路径与 file: 形式都接受。
QString localPath(const QString &resource)
{
    if (QFileInfo(resource).isAbsolute())
        return QFileInfo(resource).absoluteFilePath();
    const QUrl url(resource);
    if (url.isLocalFile())
        return QFileInfo(url.toLocalFile()).absoluteFilePath();
    return QString();
}

// 展示表：单表格式直接用它；多 topic 的数据集取行数最多的一张。
QString widestTable(const Dataset &ds)
{
    QString best;
    int bestRows = -1;
    for (const QString &name : ds.tableNames())
    {
        const dataengine::Table *table = ds.table(name);
        if (table && table->rows > bestRows)
        {
            best = name;
            bestRows = table->rows;
        }
    }
    return best;
}

// 只读表格页：数据集与模型同寿命，模型只持裸指针，析构时显式解绑。
class DataFileViewerView final : public QWidget
{
public:
    explicit DataFileViewerView(std::shared_ptr<DataFileViewerProvider::CacheEntry> entry, QWidget *parent)
        : QWidget(parent), m_entry(std::move(entry))
    {
        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        const QStringList tables = m_entry->dataset.tableNames();
        m_selector = new QComboBox(this);
        for (const QString &name : tables)
        {
            const dataengine::Table *table = m_entry->dataset.table(name);
            m_selector->addItem(QStringLiteral("%1（%2 行）").arg(name).arg(table ? table->rows : 0), name);
        }
        m_selector->setCurrentIndex(qMax(0, m_selector->findData(m_entry->table)));
        m_selector->setVisible(tables.size() > 1);
        layout->addWidget(m_selector);

        m_model = new DataTableModel(this);
        m_model->setDataset(&m_entry->dataset, m_entry->table);

        m_table = new QTableView(this);
        m_table->setModel(m_model);
        m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_table->horizontalHeader()->setStretchLastSection(true);
        m_table->verticalHeader()->hide();
        layout->addWidget(m_table, 1);

        QObject::connect(m_selector, &QComboBox::currentIndexChanged, this,
                         [this](int) { m_model->setDataset(&m_entry->dataset, m_selector->currentData().toString()); });
    }

    ~DataFileViewerView() override
    {
        // 成员先于子对象销毁：成员里的 Dataset 会先析构，模型必须提前解绑。
        m_model->setDataset(nullptr, QString());
    }

    DataTableModel *model() const { return m_model; }
    QTableView *tableView() const { return m_table; }

private:
    std::shared_ptr<DataFileViewerProvider::CacheEntry> m_entry;
    QComboBox *m_selector = nullptr;
    DataTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;
};

} // namespace

QWidget *DataFileViewerProvider::createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                                              QWidget *parent)
{
    const QString path = localPath(ref.resource);
    if (path.isEmpty())
        return errorPage(parent, QStringLiteral("无法识别资源路径：%1").arg(ref.resource));
    const std::shared_ptr<CacheEntry> entry = acquire(path);
    if (!entry)
        // 对位基准：打不开时给出可见失败，不静默换编辑器（选型已由 selector 决定）。
        return errorPage(parent, m_lastError.isEmpty() ? QStringLiteral("无法打开：%1").arg(path) : m_lastError);
    return new DataFileViewerView(entry, parent);
}

QWidget *DataFileViewerProvider::errorPage(QWidget *parent, const QString &message)
{
    auto *label = new QLabel(message, parent);
    label->setObjectName(QStringLiteral("dataFileViewer.error"));
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    label->setMargin(24);
    return label;
}

std::shared_ptr<DataFileViewerProvider::CacheEntry> DataFileViewerProvider::acquire(const QString &path)
{
    auto it = m_cache.find(path);
    if (it != m_cache.end())
    {
        if (std::shared_ptr<CacheEntry> existing = it->lock())
            return existing;
        m_cache.erase(it);
    }

    ++m_parses;
    std::shared_ptr<CacheEntry> entry;
    if (!parse(path, &entry))
        return nullptr;
    m_cache.insert(path, entry);
    return entry;
}

int DataFileViewerProvider::cachedCount()
{
    int live = 0;
    for (auto it = m_cache.begin(); it != m_cache.end();)
    {
        if (it->expired())
            it = m_cache.erase(it);
        else
        {
            ++live;
            ++it;
        }
    }
    return live;
}

bool DataFileViewerProvider::parse(const QString &path, std::shared_ptr<CacheEntry> *out)
{
    const QFileInfo info(path);
    const QString parserId = context::ParserCatalog::formatForPath(path);
    if (parserId.isEmpty())
    {
        m_lastError = QStringLiteral("没有可用的解析器: %1").arg(path);
        return false;
    }

    auto entry = std::make_shared<CacheEntry>();
    entry->path = path;
    entry->dataset = Dataset::create(info.fileName(), parserId);
    if (entry->dataset.isNull())
    {
        m_lastError = QStringLiteral("无法创建数据集: %1").arg(info.fileName());
        return false;
    }

    QString err;
    if (!context::parseFileIntoDataset(path, entry->dataset, &err))
    {
        m_lastError = err;
        return false;
    }

    entry->table = widestTable(entry->dataset);
    if (entry->table.isEmpty())
    {
        m_lastError = QStringLiteral("解析结果为空: %1").arg(info.fileName());
        return false;
    }

    *out = entry;
    return true;
}

} // namespace nextpilot::plotscope::data