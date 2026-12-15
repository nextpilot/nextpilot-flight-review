#include "DataTableEditorProvider.h"

#include "DatasetService.h"
#include "DataTableModel.h"
#include "Dataset.h"
#include "DatasetTable.h"
#include "platform/commands/common/commands.h"
#include "platform/contextview/browser/contextView.h" // IContextMenuDelegate / Extensions::ContextMenuService
#include "base/common/actions.h"                     // base::IAction

#include <QHeaderView>
#include <QLabel>
#include <QResizeEvent>
#include <QTableView>
#include <QUrl>
#include <QWidget>

namespace nextpilot::plotscope::data {

namespace {
constexpr const char *kScheme = "dataset";
constexpr const char *kMime = "application/x-dataset-table";

// 表格视图 + 底部统计条（老 DataTablePanel statsLabel）。继承 QTableView 保持
// createEditor 返回契约：调用方 qobject_cast<QTableView*> 仍成立。
class DataTableEditorView : public QTableView
{
public:
    explicit DataTableEditorView(QWidget *parent = nullptr) : QTableView(parent)
    {
        m_stats = new QLabel(this);
        m_stats->setTextInteractionFlags(Qt::TextSelectableByMouse);
        setViewportMargins(0, 0, 0, 24);
    }
    void setStatsText(const QString &text) { m_stats->setText(text); }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QTableView::resizeEvent(event);
        m_stats->setGeometry(0, height() - 24, width(), 24);
    }

private:
    QLabel *m_stats = nullptr;
};

// dataset:/<id>/<table> → {id, table}；无法解析返回 false。
// 用 path 承载 id（不用 host）：QUrl 会把纯数字 host("1") 规范化成 IP("0.0.0.1")，
// 导致 host().toInt() 失败——这是 URI 格式的真实坑，故 id 一律走 path。
bool parseRef(const nextpilot::plotscope::workbench::IResourceEditorInput &ref, int *id, QString *table)
{
    const QUrl url(ref.resource);
    if (url.scheme() != QLatin1String(kScheme))
        return false;
    QString body = url.path();
    while (body.startsWith(QLatin1Char('/')))
        body.remove(0, 1);
    const int slash = body.indexOf(QLatin1Char('/'));
    if (slash <= 0)
        return false;
    bool ok = false;
    const int parsedId = body.left(slash).toInt(&ok);
    if (!ok)
        return false;
    const QString parsedTable = body.mid(slash + 1);
    if (parsedTable.isEmpty())
        return false;
    *id = parsedId;
    *table = parsedTable;
    return true;
}
} // namespace

bool DataTableEditorProvider::canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) const
{
    if (ref.mime == QLatin1String(kMime))
        return true;
    int id = 0;
    QString table;
    return parseRef(ref, &id, &table);
}

QWidget *DataTableEditorProvider::createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                                               QWidget *parent)
{
    int id = 0;
    QString table;
    if (!parseRef(ref, &id, &table))
        return nullptr;
    auto *service = serviceFrom(m_accessor);
    if (!service)
        return nullptr;
    const dataset::Dataset *ds = service->datasets().get(id);
    if (!ds || !ds->table(table))
        return nullptr;

    auto *view = new DataTableEditorView(parent);
    auto *model = new DataTableModel(view);
    model->setDataset(ds, table);
    view->setModel(model);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->horizontalHeader()->setStretchLastSection(true);
    view->verticalHeader()->hide();

    // 右键列头/单元格：列统计 + 添加为曲线（老 DataTablePanel 1:1 语义）。
    // 全 UI 统一机制：业务菜单项组装为 base::IAction[]，经 DI 取 IContextMenuService
    // 弹 ContextView widget + ActionBar（基准 showContextMenu 的自定义 delegate 分支），
    // 不再各自 QMenu::exec。
    view->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(view, &QTableView::customContextMenuRequested, view,
                     [this, view, ds, id, table](const QPoint &pos) {
                         const QModelIndex idx = view->indexAt(pos);
                         if (!idx.isValid() || !ds)
                             return;
                         const dataset::Table *tbl = ds->table(table);
                         const int schemaCol = idx.column() - 1; // 第 0 列是 time
                         if (!tbl || schemaCol < 0 || schemaCol >= tbl->columns.size())
                             return;
                         const QString colName = tbl->columns.at(schemaCol).name;

                         std::vector<base::IAction> actions;
                         base::IAction stats;
                         stats.id = QStringLiteral("data.table.stats");
                         stats.text = QStringLiteral("列统计");
                         stats.trigger = [view, ds, table, colName, tbl]() {
                             QVector<double> values;
                             if (ds->readColumnRows(table, colName, 0, tbl->rows, values) < 0)
                             {
                                 view->setStatsText(QStringLiteral("✘ 无法读取列: %1").arg(colName));
                                 return;
                             }
                             const auto result = ds->stats(values, false);
                             if (!result)
                             {
                                 view->setStatsText(QStringLiteral("✘ 统计失败: %1").arg(colName));
                                 return;
                             }
                             view->setStatsText(QStringLiteral("%1: N=%2  min=%3  max=%4  均值=%5  σ=%6")
                                                    .arg(colName)
                                                    .arg(result->count)
                                                    .arg(result->min, 0, 'g', 10)
                                                    .arg(result->max, 0, 'g', 10)
                                                    .arg(result->mean, 0, 'g', 10)
                                                    .arg(result->stdDev, 0, 'g', 10));
                         };
                         actions.push_back(std::move(stats));
                         base::IAction curve;
                         curve.id = QStringLiteral("data.table.addCurve");
                         curve.text = QStringLiteral("添加为曲线");
                         curve.trigger = [id, table, colName]() {
                             // 与数据树「画到当前画布」同一命令面。
                             QVariantMap args;
                             args.insert(QStringLiteral("dataset"), id);
                             args.insert(QStringLiteral("table"), table);
                             args.insert(QStringLiteral("column"), colName);
                             commands::commandsRegistry().executeById(QStringLiteral("data.channel.activate"), args);
                         };
                         actions.push_back(std::move(curve));

                         auto *ctxMenuSvc = m_accessor.get(workbench::Extensions::ContextMenuService);
                         if (!ctxMenuSvc)
                             return;
                         struct TableDelegate final : workbench::IContextMenuDelegate
                         {
                             QPoint screenPos;
                             std::vector<base::IAction> actions;
                             QRect getAnchor() const override { return QRect(screenPos, QSize(1, 1)); }
                             std::vector<base::IAction> getActions() const override { return actions; }
                         } delegate;
                         delegate.screenPos = view->viewport()->mapToGlobal(pos);
                         delegate.actions = std::move(actions);
                         ctxMenuSvc->showContextMenu(static_cast<const workbench::IContextMenuDelegate &>(delegate));
                     });

    // 悬垂指针防护：model 只持有 registry 里 Dataset 的裸指针（只读快照）。
    // registry 移除/清空该数据集时先解绑 model，避免 table 指针悬垂导致 UAF。
    // context 用 model 本身：视图销毁后连接自动断开，不留悬垂 lambda。
    QObject::connect(&service->datasets(), &dataset::DatasetTable::datasetRemoved, model,
                     [model, id](dataset::DatasetId removed) {
                         if (removed == id)
                             model->setDataset(nullptr, QString());
                     });
    // 中枢整体销毁（dispose/关停）时 registry 直接析构、不发 datasetRemoved；
    // 追加 destroyed 解绑，避免 model 持有已进入析构的 Dataset 裸指针。
    QObject::connect(&service->datasets(), &QObject::destroyed, model,
                     [model](QObject *) { model->setDataset(nullptr, QString()); });

    m_editors.insert(ref.resource, view); // QPointer 值：视图销毁自动置空，不留悬垂
    return view;
}

bool DataTableEditorProvider::save(const nextpilot::plotscope::workbench::IResourceEditorInput &) { return true; }

bool DataTableEditorProvider::saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &) { return true; }

void DataTableEditorProvider::setDirtyCallback(std::function<void(bool)> callback) { Q_UNUSED(callback); }

} // namespace nextpilot::plotscope::data
