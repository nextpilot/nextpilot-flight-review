#include "DatasetCommands.h"
#include "DataExplorerShared.h"
#include "DataExplorerTree.h"

#include "ChannelMime.h"
#include "DataDialogs.h"
#include "IDataEngineService.h"
#include "DataSource.h"
#include "Dataset.h"
#include "DatasetTable.h"
#include "ParserCatalog.h"
#include "IngestOrchestrator.h"
#include "recording/Recorders.h"
#include "XlsxWriter.h"
#include "Source.h"
#include "platform/commands/common/commands.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/notification/common/notification.h"
#include "platform/dialogs/common/dialogs.h"
#include "platform/storage/common/storage.h"
#include "workbench/common/contributions.h"
#include "workbench/common/views.h"
#include "workbench/services/editor/common/editorService.h"
#include "platform/extensions/common/extensions.h"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QColor>
#include <QCursor>
#include <QDrag>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QHeaderView>
#include <QIcon>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QFormLayout>
#include <QHash>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QPolygonF>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QTextStream>
#include <QToolButton>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <utility>

namespace nextpilot::plotscope::contrib::data {

namespace {

using namespace explorer;

// 配置一律走 VSCode 官方 IStorageService 契约（platform/storage），不再自建 QSettings。
// 与用户偏好（recent/transforms）走 Application 作用域，工作区现场（workspace sources）走 Workspace。
// 基准 1.1480 消费范式：getObject(key, scope) 读、store(key, QJsonValue, scope) 写。
using storage::IStorageService;
using storage::StorageScope;

// 从容器取官方契约。headless/测试容器未注册 storage 时，回退到进程内实现
// （对位 VSCode InMemoryStorageService：是 IStorageService 的合法实现，非自造契约），
// 保证命令在前台/headless 两种装配下行为一致。
IStorageService &workspaceStorage(const instantiation::ServicesAccessor &accessor)
{
    static IStorageService *fallback = [] {
        // 极简内存实现：只覆盖 dataload 用到的 get/store（QJsonValue），其余给安全默认。
        struct InMemory final : IStorageService
        {
            QHash<QString, QJsonValue> values;
            QString get(const QString &key, StorageScope, const QString &fallbackValue) const override
            {
                const auto it = values.constFind(key);
                return it == values.cend() ? fallbackValue : it.value().toString();
            }
            bool getBoolean(const QString &key, StorageScope, bool fb) const override
            {
                const auto it = values.constFind(key);
                return it == values.cend() ? fb : it.value().toBool();
            }
            double getNumber(const QString &key, StorageScope, double fb) const override
            {
                const auto it = values.constFind(key);
                return it == values.cend() ? fb : it.value().toDouble();
            }
            QJsonObject getObject(const QString &key, StorageScope, const QJsonObject &fb = {}) const override
            {
                const auto it = values.constFind(key);
                return it == values.cend() ? fb : it.value().toObject();
            }
            void store(const QString &key, const QJsonValue &value, StorageScope) override
            {
                values.insert(key, value);
            }
            void remove(const QString &key, StorageScope) override { values.remove(key); }
            void flush() override {}
            bool isNew(StorageScope) const override { return values.isEmpty(); }
        };
        static InMemory *instance = new InMemory;
        return instance;
    }();
    if (auto *svc = accessor.get(workbench::Extensions::StorageService))
        return *svc;
    return *fallback;
}

QStringList readRecentFiles(IStorageService &storage)
{
    const QJsonArray arr = storage.getObject(QString::fromLatin1(kRecentKey), StorageScope::Application)
                               .value(QStringLiteral("files"))
                               .toArray();
    QStringList out;
    for (const QJsonValue &v : arr)
        out.append(v.toString());
    return out;
}
void pushRecentFile(IStorageService &storage, const QString &path)
{
    if (path.isEmpty())
        return;
    QStringList files = readRecentFiles(storage);
    files.removeAll(path);
    files.prepend(path);
    if (files.size() > kRecentMax)
        files = files.mid(0, kRecentMax);
    QJsonArray arr;
    for (const QString &f : files)
        arr.append(f);
    storage.store(QString::fromLatin1(kRecentKey), QJsonObject{{QStringLiteral("files"), arr}},
                  StorageScope::Application);
}

// 从当前数据源注册表导出工作区源清单（对位老 WorkspaceDataConfig::sources）。
// 只落"可重放"的源条目：origin / kind / parserIds / 派生配方指纹。
QJsonArray snapshotWorkspaceSources(::nextpilot::plotscope::dataengine::IDataEngineService *service)
{
    QJsonArray arr;
    if (!service)
        return arr;
    for (int id : service->orchestrator().sourceIds())
    {
        const nextpilot::plotscope::dataengine::DataSourceInfo *info = service->orchestrator().sourceInfo(id);
        if (!info || info->origin.isEmpty())
            continue;
        QJsonObject item;
        item.insert(QStringLiteral("name"), info->name);
        item.insert(QStringLiteral("origin"), info->origin);
        item.insert(QStringLiteral("kind"), static_cast<int>(info->kind));
        QJsonArray parsers;
        // 解析参数：主解析器的 options JSON 一并落盘，工作区重放时经 data.load 透传，
        // 让导入对话框收集的解析选项（如分隔符/列映射）在恢复后仍生效。
        QByteArray parserOptions;
        for (const auto &b : info->parsers)
            if (b.active)
            {
                parsers.append(b.parserId);
                if (parserOptions.isEmpty())
                    parserOptions = b.options;
            }
        item.insert(QStringLiteral("parserIds"), parsers);
        if (!parserOptions.isEmpty())
            item.insert(QStringLiteral("parserOptions"), QString::fromUtf8(parserOptions));
        // 该源产出的每个数据集上的派生配方（origin+table+column+filter+params）。
        QJsonArray recipes;
        for (int dsId : info->datasetIds)
        {
            for (const auto &e : service->derived().all())
            {
                if (e.datasetId != dsId)
                    continue;
                QJsonObject r;
                r.insert(QStringLiteral("table"), e.table);
                r.insert(QStringLiteral("column"), e.column);
                r.insert(QStringLiteral("filter"), e.filterId);
                if (!e.paramsJson.isEmpty())
                    r.insert(QStringLiteral("params"), e.paramsJson);
                recipes.append(r);
            }
        }
        item.insert(QStringLiteral("deriveRecipes"), recipes);
        arr.append(item);
    }
    return arr;
}

using namespace nextpilot::plotscope;
using dataengine::Dataset;
using dataengine::DatasetId;
using dataengine::DataSourceInfo;
using dataengine::SourceKind;
using dataengine::SourceState;
using dataengine::Table;

// 打开数据集的第一张表到数据表格编辑器。
int openDatasetTable(const instantiation::ServicesAccessor &accessor, int id, const QString &table,
                     workbench::IEditorService *editors)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service || !models || !editors || !models->getModel(id))
        return -1;
    workbench::IResourceEditorInput ref;
    ref.resource = QStringLiteral("dataset:/%1/%2").arg(id).arg(QString::fromLatin1(QUrl::toPercentEncoding(table)));
    ref.mime = QStringLiteral("application/x-dataset-table");
    ref.label = models->getModel(id)->name();
    editors->openEditor(QStringLiteral("workbench.editor.dataTable"), ref);
    return id;
}

// ---------------------------------------------------------------------------
// 数据源操作命令：经 serviceFrom(accessor) 取数据领域服务 + 编排器/DatasetTable 真实现。
// 对位老 DataManagerPanel 经 IIntentExecutor 下发的数据命令；按 VSCode 契约
// 统一走 CommandsRegistry 注册，widget 只按 id 调用，不持有任何老架构对象。
// ---------------------------------------------------------------------------

// data.remove：移除数据源（连带其数据集），注册表发 sourceRemoved → 树自动刷新。
QVariant executeRemoveSource(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service || !models)
        return false;
    const int id = args.value(QStringLiteral("id"), -1).toInt();
    QVector<int> datasetIds;
    if (!service->orchestrator().removeSource(id, &datasetIds))
        return false;
    // 源移除后其独占数据集一并清理，避免留下无源孤儿数据集。
    for (int dsId : datasetIds)
        models->destroyModel(dsId);
    return true;
}

// data.pause / data.resume：切换实时源的 Streaming/Paused 状态（setState 发 sourceChanged）。
QVariant executePauseSource(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return false;
    return service->orchestrator().setSourceState(args.value(QStringLiteral("id"), -1).toInt(), SourceState::Paused);
}

QVariant executeResumeSource(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return false;
    return service->orchestrator().setSourceState(args.value(QStringLiteral("id"), -1).toInt(), SourceState::Streaming);
}

// data.source.rename：改显示名（update 发 sourceChanged）。
QVariant executeRenameSource(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return false;
    const int id = args.value(QStringLiteral("id"), -1).toInt();
    const DataSourceInfo *info = service->orchestrator().sourceInfo(id);
    if (!info)
        return false;
    const QString name = args.value(QStringLiteral("name")).toString();
    if (name.isEmpty())
        return false;
    DataSourceInfo updated = *info;
    updated.name = name;
    return service->orchestrator().updateSource(id, updated);
}

// data.source.info：返回数据源详情，供"数据源信息…"对话框展示。
QVariant executeSourceInfo(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return QVariantMap();
    const DataSourceInfo *info = service->orchestrator().sourceInfo(args.value(QStringLiteral("id"), -1).toInt());
    if (!info)
        return QVariantMap();
    QVariantMap out;
    out.insert(QStringLiteral("id"), info->id);
    out.insert(QStringLiteral("name"), info->name);
    out.insert(QStringLiteral("origin"), info->origin);
    out.insert(QStringLiteral("format"), info->formatHint);
    out.insert(QStringLiteral("state"), stateText(info->state));
    out.insert(QStringLiteral("datasets"), info->datasetIds.size());
    out.insert(QStringLiteral("bytesRead"), info->bytesRead);
    out.insert(QStringLiteral("bytesTotal"), info->bytesTotal);
    return out;
}

// data.time.align：源级时间对齐（老 DataCommandsHandler::alignTime 的 1:1 迁移）。
// 五种模式只改"出口偏移"，原始时间戳从不改写：
//   base   → 本源归零并设为活动源；reset → 归零；
//   start/end/center → 用本源与基准源的原始时间范围求差。
// 偏移是宿主态唯一真值，经 plot.offset.set 推给画布重推 x（不在 Dataset 里存双份）。
QVariant executeTimeAlign(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    const auto failAlign = [](const QString &why) {
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), why}};
    };
    if (!service || !models)
        return failAlign(QStringLiteral("数据服务未初始化"));

    const QString mode = args.value(QStringLiteral("mode")).toString();
    static const QStringList kModes{QStringLiteral("base"), QStringLiteral("start"), QStringLiteral("end"),
                                    QStringLiteral("center"), QStringLiteral("reset")};
    if (!kModes.contains(mode))
        return failAlign(QStringLiteral("mode 须为 base/start/end/center/reset 之一"));

    // 未指定源时取第一个源（新架构没有单一"活动源"全局态，GUI 传入 source 更精确）。
    int srcId = args.value(QStringLiteral("source"), -1).toInt();
    if (srcId < 0)
    {
        const QVector<int> ids = service->orchestrator().sourceIds();
        if (!ids.isEmpty())
            srcId = ids.first();
    }
    const DataSourceInfo *srcInfo = service->orchestrator().sourceInfo(srcId);
    if (!srcInfo || srcInfo->datasetIds.isEmpty())
        return failAlign(QStringLiteral("该数据源没有可对齐的数据集"));

    // 原始范围（不含出口偏移）：拿叠加后的范围去算会自我累积。
    const auto rangeOf = [service,
                          models](int sourceId) -> std::optional<std::pair<dataengine::TimeNs, dataengine::TimeNs>> {
        const DataSourceInfo *info = service->orchestrator().sourceInfo(sourceId);
        if (!info)
            return std::nullopt;
        std::optional<dataengine::TimeNs> lo;
        std::optional<dataengine::TimeNs> hi;
        for (int dsId : info->datasetIds)
        {
            const dataengine::Dataset *ds = models->getModel(dsId);
            if (!ds)
                continue;
            const auto r = ds->rawTimeRangeNs();
            if (!r)
                continue;
            if (!lo || r->first < *lo)
                lo = r->first;
            if (!hi || r->second > *hi)
                hi = r->second;
        }
        if (!lo || !hi)
            return std::nullopt;
        return std::make_pair(*lo, *hi);
    };

    const auto srcRange = rangeOf(srcId);
    if (!srcRange)
        return failAlign(QStringLiteral("该数据源没有时间数据（表为空）"));

    dataengine::TimeNs offset = 0;
    int baseId = srcId;
    if (mode == QLatin1String("base") || mode == QLatin1String("reset"))
    {
        // 归零：offset 保持 0，不需要基准。
    }
    else
    {
        baseId = args.value(QStringLiteral("base"), -1).toInt();
        if (baseId < 0)
        {
            // 未指定基准时自动取另一个源，省得用户先切活动源。
            for (int id : service->orchestrator().sourceIds())
            {
                if (id != srcId)
                {
                    baseId = id;
                    break;
                }
            }
        }
        if (baseId < 0 || baseId == srcId)
            return failAlign(QStringLiteral("需要另一个数据源作为基准：请再打开一个源，或用 base 参数指定"));
        const auto baseRange = rangeOf(baseId);
        if (!baseRange)
            return failAlign(QStringLiteral("基准数据源没有时间数据"));
        if (mode == QLatin1String("start"))
            offset = baseRange->first - srcRange->first;
        else if (mode == QLatin1String("end"))
            offset = baseRange->second - srcRange->second;
        else // center：中点对齐，整除不丢符号。
        {
            const dataengine::TimeNs srcMid = srcRange->first + (srcRange->second - srcRange->first) / 2;
            const dataengine::TimeNs baseMid = baseRange->first + (baseRange->second - baseRange->first) / 2;
            offset = baseMid - srcMid;
        }
    }

    // 唯一真值推送：plot.offset.set 由 plot 贡献桥接到命令面，更新 AppContext 后画布重推 x。
    QVariantMap offArgs;
    offArgs.insert(QStringLiteral("sourceId"), srcId);
    offArgs.insert(QStringLiteral("offsetSec"), static_cast<double>(offset) / 1e9);
    const bool pushed = executeIfRegistered(kCmdOffsetSet, offArgs);

    QVariantMap out;
    out.insert(QStringLiteral("ok"), true);
    out.insert(QStringLiteral("pushed"), pushed);
    out.insert(QStringLiteral("source"), srcId);
    out.insert(QStringLiteral("base"), baseId);
    out.insert(QStringLiteral("mode"), mode);
    out.insert(QStringLiteral("offsetNs"), QVariant::fromValue<qlonglong>(static_cast<qlonglong>(offset)));
    out.insert(QStringLiteral("rawMinNs"), QVariant::fromValue<qlonglong>(static_cast<qlonglong>(srcRange->first)));
    out.insert(QStringLiteral("rawMaxNs"), QVariant::fromValue<qlonglong>(static_cast<qlonglong>(srcRange->second)));
    return out;
}

// data.export.csv：把数据集的表导出为 CSV 文件（dir 参数指定目录，缺省当前目录）。
// 逐表一个文件，数值列走 readColumnRows，文本列走 readTextRows，附 time 列。
QVariant executeExportCsv(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service || !models)
        return false;
    const int dsId = args.value(QStringLiteral("id"), -1).toInt();
    const dataengine::Dataset *ds = models->getModel(dsId);
    if (!ds)
        return false;
    const QString dirPath = args.value(QStringLiteral("dir")).toString();
    const QDir dir(dirPath.isEmpty() ? QDir::currentPath() : dirPath);
    if (!dir.exists() && !dir.mkpath(QStringLiteral(".")))
        return false;

    int exported = 0;
    for (const QString &tableName : ds->tableNames())
    {
        const dataengine::Table *table = ds->table(tableName);
        if (!table)
            continue;
        const QString safe = safeFileName(tableName);
        QFile file(dir.filePath(QStringLiteral("%1_%2.csv").arg(dsId).arg(safe)));
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
            continue;
        QTextStream out(&file);
        // 表头：time + 各列（name[unit]）。
        out << QStringLiteral("time");
        for (const auto &col : table->columns)
            out << ',' << col.name << (col.unit.isEmpty() ? QString() : QStringLiteral("[%1]").arg(col.unit));
        out << '\n';

        const int rows = table->rows;
        for (int r = 0; r < rows; ++r)
        {
            QVector<double> timeSec;
            ds->readTimeRows(tableName, r, 1, timeSec);
            out << (timeSec.isEmpty() ? QString() : QString::number(timeSec.first(), 'g', 12));
            for (const auto &col : table->columns)
            {
                if (dataengine::valueTypeIsNumeric(col.type))
                {
                    QVector<double> vals;
                    ds->readColumnRows(tableName, col.name, r, 1, vals);
                    out << ',' << (vals.isEmpty() ? QString() : QString::number(vals.first(), 'g', 12));
                }
                else
                {
                    QString text;
                    ds->textAt(tableName, col.name, r, &text);
                    out << ',' << text;
                }
            }
            out << '\n';
        }
        file.close();
        ++exported;
    }
    return exported;
}

// data.exportSnapshot：整源快照导出（老面板「导出全部表」的 1:1 迁移）。
// format=xlsx → 每表一个 sheet；format=csv → 每表一个文件落到目录。
QVariant executeExportSnapshot(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    const auto failExport = [](const QString &why) {
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), why}};
    };
    if (!service || !models)
        return failExport(QStringLiteral("数据服务未初始化"));

    const QVariantList dsIds = args.value(QStringLiteral("datasets")).toList();
    const QString format = args.value(QStringLiteral("format"), QStringLiteral("csv")).toString();
    const QString path = args.value(QStringLiteral("path")).toString();
    if (dsIds.isEmpty())
        return failExport(QStringLiteral("没有可导出的数据集"));
    if (path.isEmpty())
        return failExport(QStringLiteral("导出路径为空"));

    QVector<::nextpilot::plotscope::data::XlsxSheet> sheets;
    QSet<QString> usedNames;
    qlonglong totalRows = 0;
    for (const QVariant &idVar : dsIds)
    {
        const int dsId = idVar.toInt();
        const dataengine::Dataset *ds = models->getModel(dsId);
        if (!ds)
            continue;
        for (const QString &tableName : ds->tableNames())
        {
            const dataengine::Table *table = ds->table(tableName);
            if (!table)
                continue;
            QString sheetName = tableName.isEmpty() ? QStringLiteral("table") : tableName;
            QString unique = sheetName;
            int dup = 2;
            while (usedNames.contains(unique))
                unique = QStringLiteral("%1_%2").arg(sheetName).arg(dup++);
            usedNames.insert(unique);

            ::nextpilot::plotscope::data::XlsxSheet sheet;
            sheet.name = unique;
            QStringList header;
            header << QStringLiteral("time");
            for (const auto &col : table->columns)
                header << col.name + (col.unit.isEmpty() ? QString() : QStringLiteral("[%1]").arg(col.unit));
            sheet.rows.append(header);

            for (int r = 0; r < table->rows; ++r)
            {
                QStringList row;
                QVector<double> times;
                ds->readTimeRows(tableName, r, 1, times);
                row << (times.isEmpty() ? QString() : QString::number(times.first(), 'g', 12));
                for (const auto &col : table->columns)
                {
                    if (dataengine::valueTypeIsNumeric(col.type))
                    {
                        QVector<double> vals;
                        ds->readColumnRows(tableName, col.name, r, 1, vals);
                        row << (vals.isEmpty() ? QString() : QString::number(vals.first(), 'g', 12));
                    }
                    else
                    {
                        QString text;
                        ds->textAt(tableName, col.name, r, &text);
                        row << text;
                    }
                }
                sheet.rows.append(row);
            }
            totalRows += table->rows;
            sheets.append(std::move(sheet));
        }
    }
    if (sheets.isEmpty())
        return failExport(QStringLiteral("数据源还没有解析出可导出的表"));

    QString err;
    bool ok = false;
    if (format == QLatin1String("xlsx"))
    {
        ok = ::nextpilot::plotscope::data::writeXlsx(path, sheets, &err);
    }
    else
    {
        QDir dir(path);
        if (!dir.exists() && !dir.mkpath(QStringLiteral(".")))
            return failExport(QStringLiteral("无法创建导出目录: %1").arg(path));
        for (const auto &sheet : sheets)
        {
            const QString safe = safeFileName(sheet.name);
            QFile file(dir.filePath(QStringLiteral("%1.csv").arg(safe)));
            if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
                continue;
            QTextStream out(&file);
            for (const QStringList &row : sheet.rows)
            {
                for (int i = 0; i < row.size(); ++i)
                {
                    if (i)
                        out << ',';
                    // CSV 引号转义：含逗号/引号/换行的单元格包双引号。
                    const QString &cell = row.at(i);
                    if (cell.contains(QLatin1Char(',')) || cell.contains(QLatin1Char('"')) ||
                        cell.contains(QLatin1Char('\n')))
                        out << '"' << QString(cell).replace(QLatin1Char('"'), QStringLiteral("\"\"")) << '"';
                    else
                        out << cell;
                }
                out << '\n';
            }
            file.close();
            ok = true;
        }
    }
    if (!ok && err.isEmpty())
        err = QStringLiteral("写出失败");

    QVariantMap out;
    out.insert(QStringLiteral("ok"), ok);
    out.insert(QStringLiteral("error"), err);
    out.insert(QStringLiteral("table_count"), sheets.size());
    out.insert(QStringLiteral("rows"), totalRows);
    out.insert(QStringLiteral("path"), path);
    return out;
}

// data.clearCache：重置解析缓存命中统计（老面板"清除全部解析缓存"）。
QVariant executeClearCache(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (service)
        service->orchestrator().resetCacheCounters();
    return true;
}

// data.cache.stats：返回解析缓存命中/未命中/写出统计。
QVariant executeCacheStats(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return QVariantMap{};
    const auto &c = service->orchestrator().cacheCounters();
    QVariantMap out;
    out.insert(QStringLiteral("hits"), c.hits);
    out.insert(QStringLiteral("misses"), c.misses);
    out.insert(QStringLiteral("writes"), c.writes);
    return out;
}

// data.reload：重栽数据源——按原 origin/parsers 重新 openFile，产出新源。
// 老机制先移除旧源再重载；这里保持旧源直到新源成功，避免失败时数据全丢。
QVariant executeReloadSource(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service || !models)
        return false;
    const int id = args.value(QStringLiteral("id"), -1).toInt();
    const DataSourceInfo *info = service->orchestrator().sourceInfo(id);
    if (!info || info->origin.isEmpty())
        return false;
    QStringList parserIds;
    for (const auto &binding : info->parsers)
        if (binding.active && !binding.parserId.isEmpty())
            parserIds.append(binding.parserId);
    // reload 语义是"强制重新解析"：必须绕开内容去重，
    // 否则会复用旧源的数据集，随后旧源移除时把它一起删掉（悬空/数据丢失）。
    nextpilot::plotscope::context::IngestOptions reloadOpts;
    reloadOpts.bypassContentDedup = true;
    const auto result = service->orchestrator().openFile(info->origin, parserIds, QString(), reloadOpts);
    if (!result.ok())
        return false;
    // 新源成功后移除旧源（连带其旧数据集），避免重复。
    QVector<int> oldDatasets;
    service->orchestrator().removeSource(id, &oldDatasets);
    for (int dsId : oldDatasets)
        models->destroyModel(dsId);
    return QVariant(result.value());
}

// data.recent：无参返回最近文件列表；带 path 时先记录再返回（加载贡献经命令面追加）。
QVariant executeRecentFiles(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    const QString path = args.value(QStringLiteral("path")).toString();
    auto &storage = workspaceStorage(accessor);
    if (!path.isEmpty())
        pushRecentFile(storage, path);
    return readRecentFiles(storage);
}

// data.removeAll：清空全部数据源（clear 发 sourceRemoved）。
QVariant executeRemoveAllSources(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return false;
    service->orchestrator().clearSources();
    return true;
}

// ---------------------------------------------------------------------------
// 派生 / 过滤 / 状态视图：1:1 复刻老 DataManagerPanel 的分析能力。
// 内核全部在 dataload 包内（Dataset::readTimeRows/readColumnRows/applyFilter、
// DerivedSeriesTable），只把老 intent 入口换成 VSCode 命令面。派生结果不写回
// 原始 dataset，登记到 DataEngineService 的会话期派生表，画布/数据树经派生名穿透读取。
// ---------------------------------------------------------------------------

// 从 dataset 读一条通道的 (t, v)，两者行数对齐，返回实际点数。
int readChannel(const dataengine::Dataset *ds, const QString &table, const QString &column, QVector<double> &t,
                QVector<double> &v)
{
    if (!ds)
        return 0;
    const int n = ds->readColumnRows(table, column, 0, kDeriveCap, v);
    if (n <= 0)
        return 0;
    t.resize(n);
    ds->readTimeRows(table, 0, n, t);
    if (t.size() > n)
        t.resize(n);
    return n;
}

// 执行派生配方：结果在 Rust 派生区计算并缓存（绝不写回原 dataset），
// C++ 侧登记配方 + 会话期 t/v 结果（普通运行时结构），门面按派生名穿透读取。
QString applyDerive(const instantiation::ServicesAccessor &accessor, int dsId, const QString &table,
                    const QString &column, const QString &filterId, const QJsonObject &params, const QString &nameHint,
                    QString *err)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service || !models)
    {
        if (err)
            *err = QStringLiteral("数据服务未初始化");
        return QString();
    }
    const dataengine::Dataset *ds = models->getModel(dsId);
    if (!ds)
    {
        if (err)
            *err = QStringLiteral("数据集不存在: %1").arg(dsId);
        return QString();
    }
    // 对外访问名保持既有契约格式 `table.column[filter]`（命令 id/名字不变）。
    const QString fullName = nameHint.isEmpty() ? QStringLiteral("%1.%2[%3]").arg(table, column, filterId) : nameHint;
    // Rust 派生区按 (table, 裸名) 存；裸名 = 去掉表前缀后的部分。
    const QString bareName =
        fullName.startsWith(table + QStringLiteral(".")) ? fullName.mid(table.size() + 1) : fullName;
    const int rc = ds->derive(table, column, filterId, params, bareName, err);
    if (rc != 0)
    {
        if (err && err->isEmpty())
            *err = QStringLiteral("算子「%1」执行失败（%2）").arg(filterId).arg(rc);
        return QString();
    }
    // 只登记配方（无结果缓存）；结果/缓存全在 Rust 派生区。
    ::nextpilot::plotscope::dataengine::DerivedSeries entry;
    entry.name = fullName;
    entry.datasetId = dsId;
    entry.table = table;
    entry.column = column;
    entry.filterId = filterId;
    entry.paramsJson = params;
    service->derived().registerSeries(entry);
    return fullName;
}

// data.derive：列右键「添加变换…」/派生配方的命令入口。
// 参数：dataset/table/column/filter/params(对象)/name(可选)。
QVariant executeDerive(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    const int dsId = args.value(QStringLiteral("dataset"), -1).toInt();
    const QString table = args.value(QStringLiteral("table")).toString();
    const QString column = args.value(QStringLiteral("column")).toString();
    const QString filterId = args.value(QStringLiteral("filter")).toString();
    const QJsonObject params = QJsonObject::fromVariantMap(args.value(QStringLiteral("params")).toMap());
    QString name = args.value(QStringLiteral("name")).toString();
    if (name.isEmpty())
        name = QStringLiteral("%1.%2[%3]").arg(table, column, filterId);

    QString err;
    const QString result = applyDerive(accessor, dsId, table, column, filterId, params, name, &err);
    if (result.isEmpty())
    {
        if (auto *notify = notifierFrom(accessor))
            notify->warn(err, QStringLiteral("data.derive"));
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), err}};
    }
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    const int count = service && service->derived().get(result) ? service->derived().get(result)->v.size() : 0;
    QVariantMap out;
    out.insert(QStringLiteral("ok"), true);
    out.insert(QStringLiteral("name"), result);
    out.insert(QStringLiteral("count"), count);
    return out;
}

// data.filter：有状态过滤器编辑器入口（复用同一派生内核，结果只读叠加）。
// 无 filter 参数时弹重建的 FilterEditorDialog（算子选择 + 参数编辑）。
QVariant executeFilter(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    QVariantMap useArgs = args;
    if (args.value(QStringLiteral("filter")).toString().isEmpty())
    {
        const QString table = args.value(QStringLiteral("table")).toString();
        const QString column = args.value(QStringLiteral("column")).toString();
        QStringList ids;
        for (const DeriveRecipe &r : kDeriveRecipes)
            ids.append(QString::fromUtf8(r.id));
        const auto picked = runFilterEditorDialog(QStringLiteral("%1.%2").arg(table, column), ids, nullptr);
        if (!picked.accepted)
            return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("cancelled"), true}};
        useArgs.insert(QStringLiteral("filter"), picked.filterId);
        useArgs.insert(QStringLiteral("params"), picked.params);
        if (!picked.name.isEmpty())
            useArgs.insert(QStringLiteral("name"), picked.name);
    }
    return executeDerive(accessor, useArgs);
}

// data.state：整条通道游程编码成状态段（老面板「状态视图」）。状态值以派生序列
// 承载（v 存离散状态码），画布可作顶部色带消费；同样不写回原始数据集。
QVariant executeState(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    const int dsId = args.value(QStringLiteral("dataset"), -1).toInt();
    const QString table = args.value(QStringLiteral("table")).toString();
    const QString column = args.value(QStringLiteral("column")).toString();
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service || !models)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("数据服务未初始化")}};
    const dataengine::Dataset *ds = models->getModel(dsId);
    QVector<double> t, v;
    if (readChannel(ds, table, column, t, v) <= 0)
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("通道无数据")}};

    // 游程编码：状态变化处保留点，形成阶梯色带的端点序列。
    QVector<double> st, sv;
    st.reserve(v.size());
    sv.reserve(v.size());
    for (int i = 0; i < v.size(); ++i)
    {
        if (i == 0 || v[i] != v[i - 1] || i == v.size() - 1)
        {
            st.append(t[i]);
            sv.append(v[i]);
        }
    }
    const QString name = QStringLiteral("%1.%2[state]").arg(table, column);
    ::nextpilot::plotscope::dataengine::DerivedSeries entry;
    entry.name = name;
    entry.datasetId = dsId;
    entry.table = table;
    entry.column = column;
    entry.filterId = QStringLiteral("state");
    entry.t = st;
    entry.v = sv;
    service->derived().registerSeries(entry);
    return QVariantMap{
        {QStringLiteral("ok"), true}, {QStringLiteral("name"), name}, {QStringLiteral("count"), sv.size()}};
}

// data.derive.list：枚举派生序列（老面板派生通道清单 / 删除派生的数据源）。
QVariant executeDeriveList(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return QVariantList{};
    const int dsId = args.value(QStringLiteral("dataset"), -1).toInt();
    QVariantList list;
    for (const auto &e : service->derived().all())
    {
        if (dsId >= 0 && e.datasetId != dsId)
            continue;
        list.append(QVariantMap{{QStringLiteral("name"), e.name},
                                {QStringLiteral("dataset"), e.datasetId},
                                {QStringLiteral("table"), e.table},
                                {QStringLiteral("column"), e.column},
                                {QStringLiteral("filter"), e.filterId},
                                {QStringLiteral("points"), e.v.size()}});
    }
    return list;
}

// data.derive.remove：删除一条派生序列（老面板「删除派生通道」）。
QVariant executeDeriveRemove(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return false;
    const QString name = args.value(QStringLiteral("name")).toString();
    if (!name.isEmpty())
        return service->derived().remove(name);
    return service->derived().removeAllForDataset(args.value(QStringLiteral("dataset"), -1).toInt()) > 0;
}

// ---------------------------------------------------------------------------
// 实时连接：重建老 LiveConnectDialog，走命令面 + LiveConnections。
// ---------------------------------------------------------------------------

// data.live.connect：连接实时源（UDP/TCP/串口）。参数 url/parser/templatePath，
// 或 host/port/format/parser。无端点参数时弹重建的 LiveConnectDialog 收集。
QVariant executeLiveConnect(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("数据服务未初始化")}};

    QString url = args.value(QStringLiteral("url")).toString();
    QStringList parsers = args.value(QStringLiteral("parser")).toStringList();
    if (!parsers.isEmpty() && args.contains(QStringLiteral("parser")) &&
        args.value(QStringLiteral("parser")).typeId() == QMetaType::QString)
        parsers = QStringList{args.value(QStringLiteral("parser")).toString()};
    QString templatePath = args.value(QStringLiteral("templatePath")).toString();

    // 无 url 但有 host/port → 组 UDP/TCP url（脚本/命令面板路径）。
    if (url.isEmpty() && args.contains(QStringLiteral("host")))
    {
        const QString transport = args.value(QStringLiteral("transport"), QStringLiteral("udp")).toString();
        url = QStringLiteral("%1://%2:%3")
                  .arg(transport, args.value(QStringLiteral("host")).toString())
                  .arg(args.value(QStringLiteral("port"), 14550).toInt());
    }

    // 交互入口：重建的 LiveConnectDialog（UDP/TCP/串口 + 解析器 + 模板）。
    if (url.isEmpty())
    {
        const QStringList parserIds =
            context::ParserCatalog::suffixes().isEmpty() ? QStringList{} : context::ParserCatalog::ids();
        const auto picked = runLiveConnectDialog(parserIds, nullptr, fileDialogsFrom(accessor));
        if (!picked.accepted)
            return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("cancelled"), true}};
        url = picked.url;
        parsers = QStringList{picked.parser};
        templatePath = picked.templatePath;
    }

    // 按 scheme 分发到对应后端。
    const int scheme = url.indexOf(QStringLiteral("://"));
    const QString transport = scheme > 0 ? url.left(scheme).toLower() : QStringLiteral("udp");
    const QString rest = scheme > 0 ? url.mid(scheme + 3) : url;
    QString err;
    int sourceId = -1;
    if (transport == QStringLiteral("udp"))
    {
        const int colon = rest.lastIndexOf(QLatin1Char(':'));
        const QString host = colon > 0 ? rest.left(colon) : rest;
        const quint16 port = static_cast<quint16>(colon > 0 ? rest.mid(colon + 1).toInt() : 14550);
        const QString format = args.value(QStringLiteral("format"), QStringLiteral("csv")).toString();
        sourceId = service->orchestrator().connectUdp(host, port, parsers, format, &err);
    }
    else if (transport == QStringLiteral("tcp"))
    {
        const int colon = rest.lastIndexOf(QLatin1Char(':'));
        const QString host = colon > 0 ? rest.left(colon) : rest;
        const quint16 port = static_cast<quint16>(colon > 0 ? rest.mid(colon + 1).toInt() : 0);
        QString mode;
        sourceId = service->orchestrator().connectTcp(host, port, parsers, templatePath, &err, &mode);
    }
    else if (transport == QStringLiteral("serial"))
    {
        const int colon = rest.lastIndexOf(QLatin1Char(':'));
        const QString dev = colon > 0 ? rest.left(colon) : rest;
        const int baud = colon > 0 ? rest.mid(colon + 1).toInt() : 115200;
        sourceId = service->orchestrator().connectSerial(dev, baud, parsers, templatePath, &err);
    }
    else
        err = QStringLiteral("不支持的传输协议: %1").arg(transport);

    if (sourceId < 0)
    {
        if (auto *notify = notifierFrom(accessor))
            notify->warn(err, QStringLiteral("data.live.connect"));
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), err}};
    }
    return QVariantMap{
        {QStringLiteral("ok"), true}, {QStringLiteral("sourceId"), sourceId}, {QStringLiteral("url"), url}};
}

// data.live.stats：实时连接快照（老面板 updateLiveStatus）。
QVariant executeLiveStats(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    return service ? service->orchestrator().stats() : QVariantList{};
}

// data.live.pause：暂停/恢复接收。args: sourceId/paused。
QVariant executeLivePause(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return false;
    return service->orchestrator().pause(args.value(QStringLiteral("sourceId"), -1).toInt(),
                                         args.value(QStringLiteral("paused"), true).toBool());
}

// data.live.disconnect：断开连接。args: sourceId。
QVariant executeLiveDisconnect(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return false;
    return service->orchestrator().disconnect(args.value(QStringLiteral("sourceId"), -1).toInt());
}

// ---------------------------------------------------------------------------
// sink 层：录制命令面（data.record.*）。
// 1:1 迁移老 DataManagerPanel 的 data.record.list 语义，但走 VSCode 命令面。
// 一路录制 = 格式(raw/mcap) × 后端(file/udp) × 端点。
// ---------------------------------------------------------------------------

// data.record.start：开一路录制。参数 format/backend/endpoint/topic 可选；
// 缺少时弹对话框收集（老面板录制配置 GUI，minimal 同样可建对话框）。
QVariant executeRecordStart(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *recorders = accessor.get(rec::kRecordersService);
    using namespace nextpilot::plotscope::rec;
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("数据服务未初始化")}};

    QString format = args.value(QStringLiteral("format")).toString();
    QString backend = args.value(QStringLiteral("backend")).toString();
    QString endpoint = args.value(QStringLiteral("endpoint")).toString();
    const QString topic = args.value(QStringLiteral("topic"), QStringLiteral("/data")).toString();
    // 录制源关联：-1=所有源；>=0=只录该源（老面板「录制随连接配置」）。
    int sourceId = args.value(QStringLiteral("sourceId"), -1).toInt();

    if (format.isEmpty() || backend.isEmpty() || endpoint.isEmpty())
    {
        QDialog dlg;
        dlg.setWindowTitle(QStringLiteral("开始录制（sink）"));
        auto *lay = new QFormLayout(&dlg);
        auto *formatCombo = new QComboBox(&dlg);
        for (const QVariant &v : recorders->formatOptions())
        {
            const QVariantMap opt = v.toMap();
            formatCombo->addItem(opt.value(QStringLiteral("displayName")).toString(),
                                 opt.value(QStringLiteral("id")).toString());
        }
        auto *backendCombo = new QComboBox(&dlg);
        for (const QVariant &v : recorders->backendOptions())
        {
            const QVariantMap opt = v.toMap();
            backendCombo->addItem(opt.value(QStringLiteral("displayName")).toString(),
                                  opt.value(QStringLiteral("id")).toString());
        }
        auto *endpointEdit = new QLineEdit(endpoint, &dlg);
        endpointEdit->setPlaceholderText(QStringLiteral("file: 路径  /  udp: host:port"));
        auto *topicEdit = new QLineEdit(topic, &dlg);
        // 绑定源：录制随连接配置——选具体源则只抄送该源字节，否则录所有源。
        auto *sourceCombo = new QComboBox(&dlg);
        sourceCombo->addItem(QStringLiteral("所有数据源"), -1);
        for (int sid : service->orchestrator().sourceIds())
        {
            const auto *si = service->orchestrator().sourceInfo(sid);
            sourceCombo->addItem(si ? QStringLiteral("#%1 %2").arg(sid).arg(si->name) : QString::number(sid), sid);
        }
        const int srcIdx = sourceCombo->findData(sourceId);
        if (srcIdx >= 0)
            sourceCombo->setCurrentIndex(srcIdx);
        lay->addRow(QStringLiteral("格式"), formatCombo);
        lay->addRow(QStringLiteral("后端"), backendCombo);
        lay->addRow(QStringLiteral("端点"), endpointEdit);
        lay->addRow(QStringLiteral("通道名"), topicEdit);
        lay->addRow(QStringLiteral("绑定源"), sourceCombo);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        lay->addRow(buttons);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted)
            return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("cancelled"), true}};
        format = formatCombo->currentData().toString();
        backend = backendCombo->currentData().toString();
        endpoint = endpointEdit->text().trimmed();
        sourceId = sourceCombo->currentData().toInt();
    }

    QString err;
    const int id = recorders->start(format, backend, endpoint, topic, &err, sourceId);
    if (id < 0)
    {
        if (auto *notify = notifierFrom(accessor))
            notify->warn(err, QStringLiteral("data.record.start"));
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), err}};
    }
    return QVariantMap{{QStringLiteral("ok"), true}, {QStringLiteral("id"), id}};
}

// data.record.write：向一路录制写数据。args: id/payload/base64 或 bytes/timeNs。
// 数据旁路入口——source/dataset 侧解析出字节后经此送入 sink。
QVariant executeRecordWrite(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *recorders = accessor.get(rec::kRecordersService);
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return false;
    const int id = args.value(QStringLiteral("id"), -1).toInt();
    const quint64 timeNs = static_cast<quint64>(args.value(QStringLiteral("timeNs"), 0).toLongLong());
    QByteArray payload;
    if (args.contains(QStringLiteral("payload")))
        payload = QByteArray::fromBase64(args.value(QStringLiteral("payload")).toByteArray());
    else if (args.contains(QStringLiteral("bytes")))
        payload = args.value(QStringLiteral("bytes")).toByteArray();
    QString err;
    const bool ok = args.contains(QStringLiteral("timeNs")) ? recorders->writeMessage(id, payload, timeNs, &err)
                                                            : recorders->writeBytes(id, payload, &err);
    if (!ok && !err.isEmpty())
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), err}};
    return ok;
}

// data.record.stop：停止一路录制。args: id（缺省停全部）。
QVariant executeRecordStop(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *recorders = accessor.get(rec::kRecordersService);
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return false;
    if (!args.contains(QStringLiteral("id")))
    {
        recorders->stopAll();
        return true;
    }
    return recorders->stop(args.value(QStringLiteral("id"), -1).toInt());
}

// data.record.list：录制路快照（老面板 updateLiveStatus 的录制段显示源）。
QVariant executeRecordList(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    return service ? accessor.get(rec::kRecordersService)->list() : QVariantList{};
}

// data.channel.activate：激活通道——对位老面板"画到当前画布"。新架构没有独立
// 通道激活态，降级为打开该通道所属表的数据表格编辑器（真实可用，不是 no-op）。
QVariant executeActivateChannel(const instantiation::ServicesAccessor &accessor, const QVariantMap &args,
                                workbench::IEditorService *editors)
{
    const int dsId = args.value(QStringLiteral("dataset"), -1).toInt();
    const QString table = args.value(QStringLiteral("table")).toString();
    return openDatasetTable(accessor, dsId, table, editors) >= 0;
}

// ---------------------------------------------------------------------------
// 老 DataCommandsHandler 剩余命令面（全量核对补齐）。1:1 语义，走 commandsRegistry。
// ---------------------------------------------------------------------------

// data.params：读数据集里的键值参数表（ULog params/facts）。对位老 params()。
// Text 列取值走 Dataset::readTextRows，不写回、不 pollution 原始 dataset。
QVariant executeParams(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service || !models)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("数据服务未初始化")}};
    int dsId = args.value(QStringLiteral("dataset"), -1).toInt();
    if (dsId < 0 && models->getModels().size() == 1)
        dsId = models->getModels().first();
    const Dataset *ds = models->getModel(dsId);
    if (!ds)
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("数据集不存在")}};

    const QString onlyTable = args.value(QStringLiteral("table")).toString();
    const int cap = qBound(1, args.value(QStringLiteral("cap"), 200).toInt(), 2000);
    QVariantList tables, items;
    int total = 0;
    for (int ti = 0; ti < ds->tableCount(); ++ti)
    {
        const Table *t = ds->table(ti);
        if (!t || t->rows <= 0 || t->columns.isEmpty())
            continue;
        if (!onlyTable.isEmpty() && t->name != onlyTable)
            continue;
        QStringList textCols;
        for (const auto &c : t->columns)
            if (c.type == dataengine::ValueType::Text)
                textCols << c.name;
        if (textCols.isEmpty())
            continue;
        const QString keyCol = textCols.first();
        const QString valCol = textCols.size() > 1 ? textCols.at(1) : QString();
        QStringList keys, vals;
        const int nKeys = ds->readTextRows(t->name, keyCol, 0, t->rows, keys);
        if (!valCol.isEmpty())
            ds->readTextRows(t->name, valCol, 0, t->rows, vals);
        tables.append(QVariantMap{{QStringLiteral("name"), t->name},
                                  {QStringLiteral("count"), t->rows},
                                  {QStringLiteral("key_column"), keyCol},
                                  {QStringLiteral("value_column"), valCol}});
        total += t->rows;
        for (int i = 0; i < nKeys && items.size() < cap; ++i)
            items.append(QVariantMap{{QStringLiteral("table"), t->name},
                                     {QStringLiteral("name"), keys.at(i)},
                                     {QStringLiteral("value"), i < vals.size() ? vals.at(i) : QString()}});
    }
    return QVariantMap{{QStringLiteral("ok"), !tables.isEmpty()}, {QStringLiteral("dataset"), dsId},
                       {QStringLiteral("count"), total},          {QStringLiteral("tables"), tables},
                       {QStringLiteral("items"), items},          {QStringLiteral("truncated"), items.size() < total}};
}

// data.source.list：源清单（含 live 连接 hz/kb_s）。对位老 sourceList()。
QVariant executeSourceList(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return QVariantList{};
    const auto liveStats = service->orchestrator().stats();
    QHash<int, QVariantMap> liveById;
    for (const QVariant &v : liveStats)
    {
        const auto m = v.toMap();
        liveById.insert(m.value(QStringLiteral("id")).toInt(), m);
    }
    QVariantList rows;
    for (int id : service->orchestrator().sourceIds())
    {
        const DataSourceInfo *info = service->orchestrator().sourceInfo(id);
        if (!info)
            continue;
        QVariantMap m{{QStringLiteral("id"), id},
                      {QStringLiteral("name"), info->name},
                      {QStringLiteral("origin"), info->origin},
                      {QStringLiteral("kind"), static_cast<int>(info->kind)},
                      {QStringLiteral("state"), static_cast<int>(info->state)},
                      {QStringLiteral("datasets"), info->datasetIds.size()},
                      {QStringLiteral("parsers"), info->parsers.size()},
                      {QStringLiteral("bytes_read"), QVariant::fromValue(info->bytesRead)},
                      {QStringLiteral("error"), info->error}};
        if (auto it = liveById.constFind(id); it != liveById.constEnd())
        {
            const auto &ls = it.value();
            m.insert(QStringLiteral("live"), true);
            m.insert(QStringLiteral("packets"), ls.value(QStringLiteral("packets")));
            m.insert(QStringLiteral("bytes"), ls.value(QStringLiteral("bytes")));
        }
        rows.append(m);
    }
    return rows;
}

// data.config：实时连接单源环参数。对位老 sourceConfig()——bufferBytes/pumpBudget。
// bufferBytes/pumpBudget 是历史空壳配置：写后无任何读取消费点（审计实证），
// 新侧连接无动态 buffer 字段。故改为只读回显 + 范围校验，不再假持久化
// （对应审计"空壳配置直接删除"裁定）；值取当前设计默认值，不含存储语义。
QVariant executeConfig(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    const int only = args.value(QStringLiteral("source"), -1).toInt();
    const QString key = args.value(QStringLiteral("key")).toString();
    const qint64 value = args.value(QStringLiteral("value"), -1).toLongLong();
    if (!key.isEmpty() && value < 0)
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("缺少 value")}};
    if (!key.isEmpty() && key != QStringLiteral("bufferBytes") && key != QStringLiteral("pumpBudget"))
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("未知配置项: %1").arg(key)}};
    if (!key.isEmpty() && value > 0)
    {
        const qint64 bounded =
            key == QStringLiteral("bufferBytes") ? qMax<qint64>(qint64(64) * 1024, value) : qMax<qint64>(1024, value);
        if (bounded < 0)
            return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("value 越界")}};
    }
    QVariantList rows;
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (service)
    {
        for (int id : service->orchestrator().sourceIds())
        {
            if (only >= 0 && id != only)
                continue;
            const auto *src = service->orchestrator().sourceInfo(id);
            if (!src || src->kind != SourceKind::Stream)
                continue;
            rows.append(QVariantMap{{QStringLiteral("source"), id},
                                    {QStringLiteral("url"), src->origin},
                                    {QStringLiteral("bufferBytes"), 1048576},
                                    {QStringLiteral("pumpBudget"), 65536}});
        }
    }
    if (only >= 0 && rows.isEmpty())
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("没有这个 live 连接: %1").arg(only)}};
    return QVariantMap{{QStringLiteral("ok"), true}, {QStringLiteral("sources"), rows}};
}

// data.rate.set：live 泵频率节流（1..200Hz）。对位老 setRate()。
// pumpHz 亦是空壳配置（s_pumpHz 从不参与节流，仅 set 后回显），改为范围校验 + 即时回显，
// 不再写入持久化。
QVariant executeRateSet(const instantiation::ServicesAccessor &, const QVariantMap &args)
{
    const int hz = args.value(QStringLiteral("hz"), -1).toInt();
    if (hz < 1 || hz > 200)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("hz 取值范围 1..200，收到 %1").arg(hz)}};
    return QVariantMap{
        {QStringLiteral("ok"), true}, {QStringLiteral("hz"), hz}, {QStringLiteral("interval_ms"), 1000 / hz}};
}

// data.derive.refresh：对该数据集的全部派生序列按配方重算（对位老 refreshDerives）。
// SISO 配方用 paramsJson 重放；无配方（state/手工）的按原列与 filterId 重放。
QVariant executeDeriveRefresh(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service || !models)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("数据服务未初始化")}};
    int dsId = args.value(QStringLiteral("dataset"), -1).toInt();
    if (dsId < 0 && models->getModels().size() == 1)
        dsId = models->getModels().first();
    const Dataset *ds = models->getModel(dsId);
    if (!ds)
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("数据集不存在")}};

    // 快照：避免在遍历中 registerSeries 改容器。
    const auto entries = service->derived().all();
    int refreshed = 0, failed = 0;
    for (const auto &e : entries)
    {
        if (e.datasetId != dsId)
            continue;
        if (e.filterId.isEmpty() || e.table.isEmpty() || e.column.isEmpty())
            continue;
        QVector<double> t, v;
        if (readChannel(ds, e.table, e.column, t, v) <= 0)
        {
            ++failed;
            continue;
        }
        QVector<double> outT, outV;
        QString err;
        if (ds->applyFilter(e.filterId, e.paramsJson, t, v, outT, outV, &err) != 0 || outT.isEmpty())
        {
            ++failed;
            continue;
        }
        ::nextpilot::plotscope::dataengine::DerivedSeries updated = e;
        updated.t = outT;
        updated.v = outV;
        service->derived().registerSeries(updated); // 同名覆盖 = 刷新缓存
        ++refreshed;
    }
    return QVariantMap{{QStringLiteral("ok"), true},
                       {QStringLiteral("dataset"), dsId},
                       {QStringLiteral("refreshed"), refreshed},
                       {QStringLiteral("failed"), failed}};
}

// data.transform.set / clear：dataset 级通道变换配方（非破坏视图，全后端生效）。
// 定位键 origin+table+column（datasetId 调用间会变），经 IStorageService 持久化。
namespace {
struct ChannelTransformSpec
{
    QString origin;
    QString table;
    QString column;
    QJsonObject transform;
    QJsonObject toJson() const
    {
        return QJsonObject{{QStringLiteral("origin"), origin},
                           {QStringLiteral("table"), table},
                           {QStringLiteral("column"), column},
                           {QStringLiteral("transform"), transform}};
    }
    static ChannelTransformSpec fromJson(const QJsonObject &o)
    {
        return ChannelTransformSpec{
            o.value(QStringLiteral("origin")).toString(), o.value(QStringLiteral("table")).toString(),
            o.value(QStringLiteral("column")).toString(), o.value(QStringLiteral("transform")).toObject()};
    }
};
QString resolveOrigin(const QVariantMap &args, ::nextpilot::plotscope::dataengine::IDataEngineService *service,
                      ::nextpilot::plotscope::dataengine::IModelService *models)
{
    QString origin = args.value(QStringLiteral("origin")).toString();
    if (!origin.isEmpty())
        return origin;
    if (!models)
        return {};
    int dsId = args.value(QStringLiteral("dataset"), -1).toInt();
    if (dsId < 0 && models->getModels().size() == 1)
        dsId = models->getModels().first();
    const int srcId = service->orchestrator().sourceOfDataset(dsId);
    const auto *info = service->orchestrator().sourceInfo(srcId);
    return info ? info->origin : QString();
}
constexpr const char *kTransformsKey = "data/transforms";
QVariantList loadTransforms(IStorageService &storage)
{
    const QJsonArray arr = storage.getObject(QString::fromLatin1(kTransformsKey), StorageScope::Application)
                               .value(QStringLiteral("items"))
                               .toArray();
    QVariantList out;
    for (const QJsonValue &v : arr)
        out.append(v.toVariant());
    return out;
}
void saveTransforms(IStorageService &storage, const QVariantList &list)
{
    QJsonArray arr;
    for (const QVariant &v : list)
        arr.append(QJsonValue::fromVariant(v));
    storage.store(QString::fromLatin1(kTransformsKey), QJsonObject{{QStringLiteral("items"), arr}},
                  StorageScope::Application);
}
} // namespace

QVariant executeTransformSet(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("数据服务未初始化")}};
    const QString table = args.value(QStringLiteral("table")).toString();
    const QString column = args.value(QStringLiteral("column")).toString();
    if (table.isEmpty() || column.isEmpty())
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("需要 table/column")}};
    const QString origin = resolveOrigin(args, service, models);
    if (origin.isEmpty())
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("无法定位数据源")}};

    const QVariant tv = args.value(QStringLiteral("transform"));
    QJsonObject req;
    if (tv.typeId() == QMetaType::QString || tv.typeId() == QMetaType::QByteArray)
    {
        const QByteArray raw = tv.typeId() == QMetaType::QByteArray ? tv.toByteArray() : tv.toString().toUtf8();
        QJsonParseError perr;
        req = QJsonDocument::fromJson(raw, &perr).object();
        if (req.isEmpty())
            return QVariantMap{
                {QStringLiteral("ok"), false},
                {QStringLiteral("error"), QStringLiteral("transform JSON 解析失败: %1").arg(perr.errorString())}};
    }
    else if (tv.isValid())
        req = QJsonObject::fromVariantMap(tv.toMap());
    if (!req.contains(QStringLiteral("descriptorId")))
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("transform 缺少 descriptorId")}};

    auto &storage = workspaceStorage(accessor);
    auto list = loadTransforms(storage);
    ChannelTransformSpec spec{origin, table, column, req};
    bool replaced = false;
    for (int i = 0; i < list.size(); ++i)
    {
        const auto s = ChannelTransformSpec::fromJson(QJsonObject::fromVariantMap(list.at(i).toMap()));
        if (s.origin == origin && s.table == table && s.column == column)
        {
            list[i] = spec.toJson();
            replaced = true;
            break;
        }
    }
    if (!replaced)
        list.append(spec.toJson());
    saveTransforms(storage, list);
    return QVariantMap{{QStringLiteral("ok"), true},
                       {QStringLiteral("origin"), origin},
                       {QStringLiteral("table"), table},
                       {QStringLiteral("column"), column},
                       {QStringLiteral("descriptorId"), req.value(QStringLiteral("descriptorId")).toString()}};
}

QVariant executeTransformClear(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("数据服务未初始化")}};
    const QString table = args.value(QStringLiteral("table")).toString();
    const QString column = args.value(QStringLiteral("column")).toString();
    if (table.isEmpty() || column.isEmpty())
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("需要 table/column")}};
    const QString origin = resolveOrigin(args, service, models);
    auto &storage = workspaceStorage(accessor);
    auto list = loadTransforms(storage);
    bool removed = false;
    for (int i = list.size() - 1; i >= 0; --i)
    {
        const auto s = ChannelTransformSpec::fromJson(QJsonObject::fromVariantMap(list.at(i).toMap()));
        if (s.origin == origin && s.table == table && s.column == column)
        {
            list.removeAt(i);
            removed = true;
        }
    }
    saveTransforms(storage, list);
    return QVariantMap{{QStringLiteral("ok"), true},
                       {QStringLiteral("removed"), removed},
                       {QStringLiteral("origin"), origin},
                       {QStringLiteral("table"), table},
                       {QStringLiteral("column"), column}};
}

// data.workspace.list / save / restore：对位老 workspaceList/Save/Restore。
// 工作区现场走 IStorageService 的 Workspace 作用域；源清单以 QJsonArray 直接存
// （经 QJsonObject 包一层 items，对位仓内 getObject/store 范式）。
constexpr const char *kWorkspaceSourcesKey = "data/workspace/sources";
QJsonArray loadWorkspaceSources(IStorageService &storage)
{
    return storage.getObject(QString::fromLatin1(kWorkspaceSourcesKey), StorageScope::Workspace)
        .value(QStringLiteral("items"))
        .toArray();
}

QVariant executeWorkspaceList(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    auto &storage = workspaceStorage(accessor);
    const QJsonArray arr = loadWorkspaceSources(storage);
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QVariant executeWorkspaceSave(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    const QJsonArray arr = snapshotWorkspaceSources(service);
    auto &storage = workspaceStorage(accessor);
    storage.store(QString::fromLatin1(kWorkspaceSourcesKey), QJsonObject{{QStringLiteral("items"), arr}},
                  StorageScope::Workspace);
    storage.flush();
    return QVariantMap{{QStringLiteral("ok"), true}, {QStringLiteral("sources"), arr.size()}};
}

QVariant executeWorkspaceRestore(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    const bool includeLive = args.value(QStringLiteral("includeLive"), false).toBool();
    auto &storage = workspaceStorage(accessor);
    const QJsonArray arr = loadWorkspaceSources(storage);
    int loadedSources = 0, skippedLive = 0, replayedDerives = 0;
    for (const QJsonValue &v : arr)
    {
        const QJsonObject s = v.toObject();
        const QString origin = s.value(QStringLiteral("origin")).toString();
        const int kind = s.value(QStringLiteral("kind")).toInt(0);
        if (origin.isEmpty())
            continue;
        if (!includeLive &&
            (kind == static_cast<int>(SourceKind::Stream) || kind == static_cast<int>(SourceKind::Live)))
        {
            ++skippedLive;
            continue;
        }
        QVariantMap loadArgs;
        loadArgs.insert(QStringLiteral("path"), origin);
        loadArgs.insert(QStringLiteral("record"), false);
        const QJsonArray parsers = s.value(QStringLiteral("parserIds")).toArray();
        if (!parsers.isEmpty())
            loadArgs.insert(QStringLiteral("format"), parsers.first().toString());
        // 工作区重放带回导入对话框收集的解析参数，避免恢复后退回解析器默认。
        const QString parserOptions = s.value(QStringLiteral("parserOptions")).toString();
        if (!parserOptions.isEmpty())
            loadArgs.insert(QStringLiteral("options"), parserOptions.toUtf8());
        const QVariant r = executeCommandValue(QStringLiteral("data.load"), loadArgs);
        const qlonglong dsId = r.toLongLong();
        if (dsId < 0)
            continue;
        ++loadedSources;
        const QJsonArray recipes = s.value(QStringLiteral("deriveRecipes")).toArray();
        for (const QJsonValue &rv : recipes)
        {
            const QJsonObject recipe = rv.toObject();
            QVariantMap dargs;
            dargs.insert(QStringLiteral("dataset"), static_cast<qlonglong>(dsId));
            dargs.insert(QStringLiteral("table"), recipe.value(QStringLiteral("table")).toString());
            dargs.insert(QStringLiteral("column"), recipe.value(QStringLiteral("column")).toString());
            dargs.insert(QStringLiteral("filter"), recipe.value(QStringLiteral("filter")).toString());
            dargs.insert(QStringLiteral("params"), recipe.value(QStringLiteral("params")).toObject().toVariantMap());
            if (executeCommandValue(QStringLiteral("data.derive"), dargs).toMap().value(QStringLiteral("ok")).toBool())
                ++replayedDerives;
        }
    }
    return QVariantMap{{QStringLiteral("ok"), true},
                       {QStringLiteral("sources"), loadedSources},
                       {QStringLiteral("derives"), replayedDerives},
                       {QStringLiteral("skippedLive"), skippedLive}};
}

// data.connect / disconnect / reconnect：老连接意图的别名，统一走 live 命令面。
QVariant executeConnect(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    // 老 connect 接 url/parser/templatePath；新侧 connectUdp 接 host/port/format。
    // url 形如 udp://host:port / tcp://... / serial://dev:baud。
    const QString url = args.value(QStringLiteral("url")).toString();
    QVariantMap liveArgs = args;
    if (!url.isEmpty())
    {
        const int scheme = url.indexOf(QStringLiteral("://"));
        if (scheme > 0)
        {
            const QString transport = url.left(scheme).toLower();
            const QString rest = url.mid(scheme + 3);
            if (transport == QStringLiteral("udp") || transport == QStringLiteral("tcp"))
            {
                const int colon = rest.lastIndexOf(QLatin1Char(':'));
                if (colon > 0)
                {
                    liveArgs.insert(QStringLiteral("host"), rest.left(colon));
                    liveArgs.insert(QStringLiteral("port"), rest.mid(colon + 1).toInt());
                }
            }
        }
    }
    const QString parser = args.value(QStringLiteral("parser")).toString();
    if (!parser.isEmpty() && !liveArgs.contains(QStringLiteral("parser")))
        liveArgs.insert(QStringLiteral("parser"), QStringList{parser});
    return executeCommandValue(QStringLiteral("data.live.connect"), liveArgs);
}

QVariant executeDisconnect(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    return executeCommandValue(QStringLiteral("data.live.disconnect"), args);
}

QVariant executeReconnect(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    const int sourceId = args.value(QStringLiteral("sourceId"), args.value(QStringLiteral("id"), -1)).toInt();
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service)
        return false;
    const auto *conn = service->orchestrator().connection(sourceId);
    if (!conn)
        return false;
    QVariantMap args2 = args;
    args2.insert(QStringLiteral("host"),
                 conn->endpoint.split(QLatin1Char('/')).last().split(QLatin1Char(':')).value(0));
    const int colon = conn->endpoint.lastIndexOf(QLatin1Char(':'));
    if (colon > 0)
        args2.insert(QStringLiteral("port"), conn->endpoint.mid(colon + 1).toInt());
    args2.insert(QStringLiteral("parser"), conn->parsers);
    service->orchestrator().disconnect(sourceId);
    return executeCommandValue(QStringLiteral("data.live.connect"), args2);
}

// data.source.properties：数据树节点属性详情。1:1 复刻老 DataManagerPanel 的
// registerPropertyProviders（Source/Dataset/Table/Column/Param/Message），但走命令面 +
// 自包含 QDialog，不依赖老 AppContext.interactions()（VSCode 贡献拿不到该服务）。
// 参数：nodeKind(source/dataset/table/column/param/msg) + source/table/column/dataset。
// 交互：interactive=true 时弹对话框；否则只返回 schema（测试/脚本可用）。
QVariant executeSourceProperties(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service || !models)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("数据服务未初始化")}};

    const QString kind = args.value(QStringLiteral("nodeKind"), QStringLiteral("source")).toString();
    const int sourceId = args.value(QStringLiteral("source"), args.value(QStringLiteral("sourceId"), -1)).toInt();
    int dsId = args.value(QStringLiteral("dataset"), -1).toInt();
    const QString tableName = args.value(QStringLiteral("table")).toString();
    const QString columnName = args.value(QStringLiteral("column")).toString();

    auto row = [](const QString &key, const QString &label, const QString &value) {
        return QJsonObject{
            {QStringLiteral("key"), key}, {QStringLiteral("label"), label}, {QStringLiteral("value"), value}};
    };

    QJsonObject schema;
    QJsonArray objects;
    QJsonObject obj;
    QJsonArray rows;

    if (kind == QStringLiteral("source") || sourceId >= 0)
    {
        const DataSourceInfo *info = sourceId >= 0 ? service->orchestrator().sourceInfo(sourceId) : nullptr;
        schema.insert(QStringLiteral("title"), info ? info->name : QStringLiteral("数据源"));
        obj.insert(QStringLiteral("label"), QStringLiteral("数据源"));
        rows.append(row(QStringLiteral("name"), QStringLiteral("名称"), info ? info->name : QString()));
        rows.append(row(QStringLiteral("origin"), QStringLiteral("来源路径"), info ? info->origin : QString()));
        rows.append(row(QStringLiteral("format"), QStringLiteral("格式"), info ? info->formatHint : QString()));
        rows.append(row(QStringLiteral("state"), QStringLiteral("状态"), info ? stateText(info->state) : QString()));
        rows.append(row(QStringLiteral("datasets"), QStringLiteral("数据集数"),
                        QString::number(info ? info->datasetIds.size() : 0)));
        rows.append(row(QStringLiteral("parsers"), QStringLiteral("解析器数"),
                        QString::number(info ? info->parsers.size() : 0)));
        rows.append(
            row(QStringLiteral("bytes_read"), QStringLiteral("已读字节"), QString::number(info ? info->bytesRead : 0)));
        if (info && !info->error.isEmpty())
            rows.append(row(QStringLiteral("error"), QStringLiteral("错误"), info->error));
    }
    else if (dsId >= 0)
    {
        const Dataset *ds = models->getModel(dsId);
        schema.insert(QStringLiteral("title"), ds ? ds->name() : QString::number(dsId));
        obj.insert(QStringLiteral("label"), QStringLiteral("数据集"));
        rows.append(row(QStringLiteral("id"), QStringLiteral("ID"), QString::number(dsId)));
        rows.append(row(QStringLiteral("name"), QStringLiteral("名称"), ds ? ds->name() : QString()));
        rows.append(row(QStringLiteral("tables"), QStringLiteral("表数"), QString::number(ds ? ds->tableCount() : 0)));
    }

    if (!tableName.isEmpty())
    {
        const Dataset *ds = dsId >= 0 ? models->getModel(dsId) : nullptr;
        const Table *t = ds ? ds->table(tableName) : nullptr;
        obj.insert(QStringLiteral("label"), QStringLiteral("表"));
        rows.append(row(QStringLiteral("name"), QStringLiteral("表名"), tableName));
        if (t)
        {
            rows.append(row(QStringLiteral("rows"), QStringLiteral("行数"), QString::number(t->rows)));
            rows.append(row(QStringLiteral("columns"), QStringLiteral("列数"), QString::number(t->columns.size())));
            const double span = t->lastTimeNs > t->firstTimeNs ? (t->lastTimeNs - t->firstTimeNs) / 1000000000.0 : 0.0;
            rows.append(row(QStringLiteral("span"), QStringLiteral("时间跨度(s)"), QString::number(span, 'f', 3)));
        }
        if (!columnName.isEmpty())
        {
            const dataengine::Column *col = t ? t->column(columnName) : nullptr;
            obj.insert(QStringLiteral("label"), QStringLiteral("字段"));
            rows.append(row(QStringLiteral("name"), QStringLiteral("列名"), columnName));
            rows.append(row(QStringLiteral("table"), QStringLiteral("所属表"), tableName));
            if (col)
            {
                rows.append(row(QStringLiteral("unit"), QStringLiteral("单位"), col->unit));
                rows.append(row(QStringLiteral("type"), QStringLiteral("类型"), dataengine::valueTypeName(col->type)));
                rows.append(row(QStringLiteral("rows"), QStringLiteral("行数"), QString::number(col->rowCount)));
            }
        }
    }

    obj.insert(QStringLiteral("rows"), rows);
    objects.append(obj);
    schema.insert(QStringLiteral("objects"), objects);

    if (args.value(QStringLiteral("interactive"), false).toBool())
        runPropertiesDialog(schema, nullptr);
    return QVariantMap{{QStringLiteral("ok"), true}, {QStringLiteral("schema"), schema}};
}

// data.series：脚本/CLI/MCP 的标准数据出口（对位老 series()）。派生名穿透 →
// 有界读通道 → dataset 级 transform 配方（非破坏视图）→ t/v 数组。
QVariant executeSeries(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service || !models)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("数据服务未初始化")}};
    int dsId = args.value(QStringLiteral("dataset"), -1).toInt();
    if (dsId < 0 && models->getModels().size() == 1)
        dsId = models->getModels().first();
    const Dataset *ds = models->getModel(dsId);
    if (!ds)
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("数据集不存在")}};

    const QString column = args.value(QStringLiteral("column")).toString();
    if (column.isEmpty())
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("需要 column 参数")}};

    // 派生名穿透：column 命中会话期派生表且数据集匹配 → 直接回缓存。
    if (const auto *entry = service->derived().get(column))
    {
        if (entry->datasetId == dsId)
        {
            const int n = qMin(entry->t.size(), entry->v.size());
            if (n <= 0)
                return QVariantMap{{QStringLiteral("ok"), false},
                                   {QStringLiteral("error"), QStringLiteral("派生序列无样本")}};
            QVariantList ts, vs;
            for (int i = 0; i < n; ++i)
            {
                ts.append(entry->t.at(i));
                vs.append(entry->v.at(i));
            }
            return QVariantMap{{QStringLiteral("ok"), true},
                               {QStringLiteral("dataset"), dsId},
                               {QStringLiteral("table"), entry->table},
                               {QStringLiteral("column"), column},
                               {QStringLiteral("derived"), true},
                               {QStringLiteral("filter"), entry->filterId},
                               {QStringLiteral("count"), n},
                               {QStringLiteral("t"), ts},
                               {QStringLiteral("v"), vs}};
        }
    }

    // 表的缺省：唯一表兜底（与 data.export 同口径）。
    QString table = args.value(QStringLiteral("table")).toString();
    if (table.isEmpty() && ds->tableCount() == 1)
        table = ds->tableNames().first();
    int limit = qBound(1, args.value(QStringLiteral("limit"), 4096).toInt(), 200000);
    const auto channel = ds->channel(table, column, limit);
    if (!channel || channel->empty())
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("通道无样本: %1.%2").arg(table, column)}};

    // dataset 级 transform 配方（非破坏视图）：命中 origin+table+column 时经命令总线
    // 请求 scripting 的 Lua 变换求值（script.transform.eval）。命令未注册（工作台最小
    // 闭包）或求值失败时优雅降级：原样返回，transformApplied=false，配方只作标识回报。
    QJsonObject transformReq;
    const int srcId = service->orchestrator().sourceOfDataset(dsId);
    if (const auto *src = srcId >= 0 ? service->orchestrator().sourceInfo(srcId) : nullptr)
    {
        auto &storage = workspaceStorage(accessor);
        const QVariantList list = loadTransforms(storage);
        for (const QVariant &entry : list)
        {
            const auto spec = ChannelTransformSpec::fromJson(QJsonObject::fromVariantMap(entry.toMap()));
            if (spec.origin == src->origin && spec.table == table && spec.column == column)
            {
                transformReq = spec.transform;
                break;
            }
        }
    }

    QVariantList ts, vs;
    for (int i = 0; i < channel->size(); ++i)
    {
        ts.append(channel->time.at(i));
        vs.append(channel->value.at(i));
    }

    bool transformApplied = false;
    if (!transformReq.isEmpty())
    {
        // 按 kind 分派执行方：Lua 归 scripting（命令总线，模块间零实现头依赖）；
        // builtin/expression 走 Rust 内核 ps_filter_apply_series（dataset 地基在本包，
        // 与 ds->derive 同一通道），不跨包。
        const QString kind = transformReq.value(QStringLiteral("kind")).toString();
        const QString descriptorId = transformReq.value(QStringLiteral("descriptorId")).toString();
        const QJsonObject params = transformReq.value(QStringLiteral("params")).toObject();
        if (kind == QStringLiteral("lua"))
        {
            const QVariantMap margs{{QStringLiteral("request"), transformReq.toVariantMap()},
                                    {QStringLiteral("t"), ts},
                                    {QStringLiteral("v"), vs}};
            const QVariant r = executeCommandValue(QStringLiteral("script.transform.eval"), margs);
            const QVariantMap rm = r.toMap();
            const QVariantList out = rm.value(QStringLiteral("v")).toList();
            if (!r.isNull() && rm.value(QStringLiteral("ok"), false).toBool() && out.size() == vs.size())
            {
                vs = out;
                transformApplied = true;
            }
        }
        else
        {
            // builtin.X → Rust 算子 id X；expression → params.expr 携带表达式文本。
            QString fid = descriptorId.startsWith(QStringLiteral("builtin.")) && kind != QStringLiteral("expression")
                              ? descriptorId.mid(QStringLiteral("builtin.").size())
                              : descriptorId;
            QJsonObject useParams = params;
            if (kind == QStringLiteral("expression") || descriptorId == QStringLiteral("expression"))
            {
                fid = QStringLiteral("expression");
                const QString expr = transformReq.value(QStringLiteral("expression")).toString();
                if (!expr.isEmpty())
                    useParams.insert(QStringLiteral("expr"), expr);
            }
            if (!fid.isEmpty())
            {
                const QByteArray fidUtf8 = fid.toUtf8();
                const QByteArray paramsJson = QJsonDocument(useParams).toJson(QJsonDocument::Compact);
                const int n = ts.size();
                QVector<double> tArr, vArr;
                tArr.reserve(n);
                vArr.reserve(n);
                for (const QVariant &x : ts)
                    tArr.append(x.toDouble());
                for (const QVariant &x : vs)
                    vArr.append(x.toDouble());
                QVector<double> outT(n), outV(n);
                quint32 outN = 0;
                char errBuf[512] = {0};
                // 两段式（与 Dataset::derive 同款）：cap=n 首试，rc=6 缓冲不足按实际长度重试。
                int rc = ps_filter_apply_series(fidUtf8.constData(), paramsJson.constData(), tArr.constData(),
                                                vArr.constData(), static_cast<quint32>(n), outT.data(), outV.data(),
                                                static_cast<quint32>(n), &outN, errBuf, sizeof(errBuf));
                if (rc == 6 && outN > 0)
                {
                    outT.resize(int(outN));
                    outV.resize(int(outN));
                    rc = ps_filter_apply_series(fidUtf8.constData(), paramsJson.constData(), tArr.constData(),
                                                vArr.constData(), static_cast<quint32>(n), outT.data(), outV.data(),
                                                outN, &outN, errBuf, sizeof(errBuf));
                }
                if (rc == 0 && outN > 0)
                {
                    outV.resize(qMin<quint32>(outN, static_cast<quint32>(outV.size())));
                    // 变换作用于值列：输出的 v 配原始 t（时间列不变）。
                    QVariantList newVs;
                    newVs.reserve(outV.size());
                    for (const double x : outV)
                        newVs.append(x);
                    vs = newVs;
                    transformApplied = true;
                }
            }
        }
    }

    const QString transformId = transformReq.value(QStringLiteral("descriptorId")).toString();
    QVariantMap out{{QStringLiteral("ok"), true},
                    {QStringLiteral("dataset"), dsId},
                    {QStringLiteral("table"), table},
                    {QStringLiteral("column"), column},
                    {QStringLiteral("count"), channel->size()},
                    {QStringLiteral("t"), ts},
                    {QStringLiteral("v"), vs}};
    if (!transformId.isEmpty())
    {
        out.insert(QStringLiteral("transform"), transformId);
        out.insert(QStringLiteral("transformApplied"), transformApplied);
    }
    return out;
}

// data.export：老 data.export 是 CSV 导出的通用入口，新侧统一到 data.export.csv（别名）。
QVariant executeExport(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    return executeCommandValue(QStringLiteral("data.export.csv"), args);
}

// data.marker：老 Luau Marker 规则引擎在 scripting 包（dataset 不能跨包链接）。
// 本命令把已登记的派生序列作为标记序列消费：code 参数指定派生名，产出 t/v 给画布标记层。
// args 带 rule（Luau 规则源码）时走 Luau 引擎：打包派生序列转发 plot.markers.set
// （scripting 经命令面提供 MarkerEngine，模块间零实现头依赖）；命令未注册或规则
// 失败时走下方降级路径。
QVariant executeMarker(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!service || !models)
        return QVariantMap{{QStringLiteral("ok"), false},
                           {QStringLiteral("error"), QStringLiteral("数据服务未初始化")}};
    const QString code = args.value(QStringLiteral("code")).toString();
    const QString name = args.value(QStringLiteral("name"), code).toString();
    const QString rule = args.value(QStringLiteral("rule")).toString();
    if (!rule.isEmpty())
    {
        if (const auto *entry = service->derived().get(name))
        {
            const int n = qMin(entry->t.size(), entry->v.size());
            QVariantList ts, vs;
            for (int i = 0; i < n; ++i)
            {
                ts.append(entry->t.at(i));
                vs.append(entry->v.at(i));
            }
            const QVariantMap margs{
                {QStringLiteral("code"), rule},
                {QStringLiteral("series"),
                 QVariantMap{{name, QVariantMap{{QStringLiteral("t"), ts}, {QStringLiteral("v"), vs}}}}}};
            const QVariant r = executeCommandValue(QStringLiteral("plot.markers.set"), margs);
            const QVariantMap rm = r.toMap();
            if (!r.isNull() && rm.value(QStringLiteral("ok"), false).toBool())
                return QVariantMap{{QStringLiteral("ok"), true},
                                   {QStringLiteral("engine"), QStringLiteral("luau")},
                                   {QStringLiteral("name"), name},
                                   {QStringLiteral("count"), rm.value(QStringLiteral("count"))},
                                   {QStringLiteral("markers"), rm.value(QStringLiteral("markers"))}};
        }
    }
    // 降级：从派生序列取标记值（dataset 内可实现，非 Luau 规则）。
    if (const auto *entry = service->derived().get(name))
    {
        const int n = qMin(entry->t.size(), entry->v.size());
        QVariantList ts, vs;
        for (int i = 0; i < n; ++i)
        {
            ts.append(entry->t.at(i));
            vs.append(entry->v.at(i));
        }
        return QVariantMap{{QStringLiteral("ok"), true},   {QStringLiteral("engine"), QStringLiteral("derived")},
                           {QStringLiteral("name"), name}, {QStringLiteral("count"), n},
                           {QStringLiteral("t"), ts},      {QStringLiteral("v"), vs}};
    }
    return QVariantMap{
        {QStringLiteral("ok"), false},
        {QStringLiteral("error"), QStringLiteral("没有可用的标记源（Luau 规则引擎未加载或派生名不存在）")}};
}

} // namespace

// 命令注册入口：把 38 个数据命令挂进 commandsRegistry，token 归调用方（贡献 dispose 时精确撤销）。
// editors 供打开表格/激活通道的 lambda 值捕获（widget 生命周期可能长于贡献，不捕 this）。
QVector<std::shared_ptr<nextpilot::plotscope::base::IDisposable>>
registerDataExplorerCommands(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor,
                             nextpilot::plotscope::workbench::IEditorService *editors)
{
    using namespace nextpilot::plotscope;
    QVector<std::shared_ptr<base::IDisposable>> tokens;
    auto regCmd = [&tokens](const char *id, commands::ICommandHandler handler) {
        auto token = commands::commandsRegistry().registerCommand(QString::fromLatin1(id), std::move(handler));
        if (token)
            tokens.append(std::shared_ptr<base::IDisposable>(std::move(token)));
    };
    regCmd(kCmdOpenTable,
           [editors](const instantiation::ServicesAccessor &accessor, const QVariantMap &args) -> QVariant {
               const int id = args.value(QStringLiteral("id")).toInt();
               const QString table = args.value(QStringLiteral("table")).toString();
               auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
               auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
               if (!service || !models || !models->getModel(id))
                   return QVariant(false);
               const QString useTable = table.isEmpty() ? models->getModel(id)->tableNames().value(0) : table;
               return QVariant(openDatasetTable(accessor, id, useTable, editors) >= 0);
           });
    // 数据源操作命令：widget 右键菜单/行内按钮按 id 调用，真实现落在进程级数据中枢。
    regCmd(kCmdRemoveSource, &executeRemoveSource);
    regCmd(kCmdPauseSource, &executePauseSource);
    regCmd(kCmdResumeSource, &executeResumeSource);
    regCmd(kCmdRenameSource, &executeRenameSource);
    regCmd(kCmdSourceInfo, &executeSourceInfo);
    regCmd(kCmdTimeAlign, &executeTimeAlign);
    regCmd(kCmdRemoveAll, &executeRemoveAllSources);
    regCmd(kCmdExportCsv, &executeExportCsv);
    regCmd(kCmdExportSnapshot, &executeExportSnapshot);
    regCmd(kCmdClearCache, &executeClearCache);
    regCmd(kCmdCacheStats, &executeCacheStats);
    regCmd(kCmdReload, &executeReloadSource);
    regCmd(kCmdRecent, &executeRecentFiles);
    regCmd(kCmdDerive, &executeDerive);
    regCmd(kCmdFilter, &executeFilter);
    regCmd(kCmdState, &executeState);
    regCmd(kCmdDeriveList, &executeDeriveList);
    regCmd(kCmdDeriveRemove, &executeDeriveRemove);
    regCmd(kCmdLiveConnect, &executeLiveConnect);
    regCmd(kCmdLiveStats, &executeLiveStats);
    regCmd(kCmdLivePause, &executeLivePause);
    regCmd(kCmdLiveDisconnect, &executeLiveDisconnect);
    regCmd(kCmdRecordStart, &executeRecordStart);
    regCmd(kCmdRecordStop, &executeRecordStop);
    regCmd(kCmdRecordList, &executeRecordList);
    regCmd(kCmdRecordWrite, &executeRecordWrite);
    regCmd(kCmdActivateChannel,
           [editors](const instantiation::ServicesAccessor &accessor, const QVariantMap &args) -> QVariant {
               return executeActivateChannel(accessor, args, editors);
           });
    // 老 DataCommandsHandler 剩余命令面（全量核对补齐）。
    regCmd(kCmdParams, &executeParams);
    regCmd(kCmdSourceList, &executeSourceList);
    regCmd(kCmdConfig, &executeConfig);
    regCmd(kCmdRateSet, &executeRateSet);
    regCmd(kCmdDeriveRefresh, &executeDeriveRefresh);
    regCmd(kCmdTransformSet, &executeTransformSet);
    regCmd(kCmdTransformClear, &executeTransformClear);
    regCmd(kCmdWorkspaceList, &executeWorkspaceList);
    regCmd(kCmdWorkspaceSave, &executeWorkspaceSave);
    regCmd(kCmdWorkspaceRestore, &executeWorkspaceRestore);
    regCmd(kCmdConnect, &executeConnect);
    regCmd(kCmdDisconnect, &executeDisconnect);
    regCmd(kCmdReconnect, &executeReconnect);
    regCmd(kCmdSourceProperties, &executeSourceProperties);
    regCmd(kCmdSeries, &executeSeries);
    regCmd(kCmdExport, &executeExport);
    regCmd(kCmdMarker, &executeMarker);
    return tokens;
}

} // namespace nextpilot::plotscope::contrib::data
