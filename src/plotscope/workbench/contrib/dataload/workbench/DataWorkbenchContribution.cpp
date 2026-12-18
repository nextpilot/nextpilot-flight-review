#include "DataWorkbenchContribution.h"

#include "IDataEngineService.h"
#include "recording/Recorders.h"
#include "DataSource.h"
#include "Dataset.h"
#include "DatasetTable.h"
#include "platform/actions/common/actions.h"
#include "platform/commands/common/commands.h"
#include "platform/instantiation/common/extensions.h"
#include "workbench/common/contributions.h"
#include "workbench/services/statusbar/browser/statusbar.h"

#include <QDebug>
#include <QFileInfo>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

#include <algorithm>
#include <memory>

namespace nextpilot::plotscope::contrib::data {

namespace {

constexpr const char *kOwner = "core.data";
constexpr const char *kRibbonPage = "ribbon.page.data";
constexpr const char *kRibbonGroup = "ribbon.group.data.common";

// 数据命令 id：沿用数据模块的领域语义，处理器只作用于进程级数据中枢（DatasetTable）。
constexpr const char *kDatasetAdd = "data.dataset.add";
constexpr const char *kDatasetClear = "data.dataset.clear";
constexpr const char *kDatasetList = "data.dataset.list";
// 数据集 → 绘图：数据侧唯一出口，handler 经命令 id 交给绘图贡献执行。
constexpr const char *kDatasetPlot = "data.dataset.plot";

using namespace nextpilot::plotscope;

// 存活贡献持有中枢的栈：后构造者持有全局访问器，销毁时回退到上一个存活者。
// rec::Recorders 服务登记：实现归 ps_recording，登记在数据域装配点（ps_recording
// 不反向依赖骨架装配面）。对位 VSCode 中领域服务由宿主装配段注册的形态。
struct RecordersServiceRegistrar
{
    RecordersServiceRegistrar() noexcept
    {
        instantiation::registerSingleton(
            rec::kRecordersService,
            instantiation::SyncDescriptor<rec::Recorders>([](const instantiation::ServicesAccessor &) {
                // 不用裸 new，满足 clang-tidy 23 的 bugprone-unhandled-exception-at-new；
                // 与 DataEngineService.cpp 的注册工厂同一范式（容器借出、不 delete）。
                return std::make_unique<rec::Recorders>().release();
            }));
    }
};
[[maybe_unused]] const RecordersServiceRegistrar g_recordersServiceRegistered;

// 瞬时反馈走 IStatusbarService.flash，与绘图命令（PlotCommands.cpp 的 hintOf/guardReasonOf）
// 同一套机制；headless 场景未注册 statusbar 时静默跳过，不影响命令返回值。
void flashStatus(const instantiation::ServicesAccessor &accessor, const QString &text)
{
    if (auto *statusbar = accessor.get(workbench::Extensions::StatusbarService))
        statusbar->flash(text);
}

QVariant executeDatasetAdd(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!models)
        return QVariant(false);
    const QString name = args.value(QStringLiteral("name")).toString();
    const QString label = name.isEmpty() ? QStringLiteral("dataset") : name;
    dataengine::Dataset ds(label);
    const dataengine::DatasetId id = models->createModel(std::move(ds));
    flashStatus(accessor, QStringLiteral("已新建数据集「%1」").arg(label));
    return QVariant(static_cast<qlonglong>(id));
}

QVariant executeDatasetClear(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!models)
        return QVariant(false);
    for (dataengine::DatasetId id : models->getModels())
        models->destroyModel(id);
    flashStatus(accessor, QStringLiteral("已清空全部数据集"));
    return QVariant(true);
}

QVariant executeDatasetList(const instantiation::ServicesAccessor &accessor, const QVariantMap &)
{
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    if (!models)
        return QStringList();
    QStringList lines;
    for (dataengine::DatasetId id : models->getModels())
    {
        const dataengine::Dataset *ds = models->getModel(id);
        lines.append(QStringLiteral("#%1 %2").arg(id).arg(ds ? ds->name() : QStringLiteral("?")));
    }
    flashStatus(accessor, QStringLiteral("数据集共 %1 个").arg(lines.size()));
    return lines;
}

QVariant executeDatasetPlot(const instantiation::ServicesAccessor &accessor, const QVariantMap &args)
{
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    if (!service || !models)
        return QVariant(false);

    // 目标数据集：显式 datasetId 优先；否则取最近一个（getModels() 升序，末位最新）。
    const QVector<dataengine::DatasetId> ids = models->getModels();
    if (ids.isEmpty())
    {
        flashStatus(accessor, QStringLiteral("没有可绘图的数据集，请先导入数据"));
        return QVariant(false);
    }
    dataengine::DatasetId id = args.value(QStringLiteral("datasetId")).toInt();
    if (!models->getModel(id))
        id = ids.last();
    const dataengine::Dataset *ds = models->getModel(id);
    if (!ds)
        return QVariant(false);

    // 来源标识：必须能被 DatasetTextModelProvider::resolveDataset 还原成同一个数据集。
    // 规则与那边一致——纯数字 = datasetId；file:/绝对路径 = 按文件名去扩展匹配数据集名。
    // 两者对不上时用数字 id（同进程内一定命中），宁可牺牲 .psplot 跨进程可读性，
    // 也不让"点开绘图却是 demo 曲线"这种静默失败发生。
    QString origin = QString::number(id);
    const int sourceId = service->orchestrator().sourceOfDataset(id);
    if (const dataengine::DataSourceInfo *info = service->orchestrator().sourceInfo(sourceId))
        if (!info->origin.isEmpty() &&
            ds->name().compare(QFileInfo(info->origin).completeBaseName(), Qt::CaseInsensitive) == 0)
            origin = QStringLiteral("file:%1").arg(info->origin);

    // 通道：第一张有数值列的表，全部数值列各一条曲线（table.column）。
    QStringList channels;
    for (const QString &tableName : ds->tableNames())
    {
        const dataengine::Table *table = ds->table(tableName);
        if (!table)
            continue;
        QStringList numeric;
        for (const dataengine::Column &column : table->columns)
            if (dataengine::valueTypeIsNumeric(column.type) && column.rowCount > 0)
                numeric.append(QStringLiteral("%1.%2").arg(tableName, column.name));
        if (!numeric.isEmpty())
        {
            channels = numeric;
            break;
        }
    }
    if (channels.isEmpty())
    {
        flashStatus(accessor, QStringLiteral("数据集「%1」没有可绘制的数值列").arg(ds->name()));
        return QVariant(false);
    }

    // 跨模块只经命令 id + QVariantMap：绘图侧不认识 dataset 门面（见 plotting/CMakeLists.txt）。
    QVariantMap request;
    request.insert(QStringLiteral("datasetOrigin"), origin);
    request.insert(QStringLiteral("channels"), channels);
    request.insert(QStringLiteral("title"), ds->name());
    QString error;
    const QVariant opened =
        commands::commandsRegistry().executeById(QStringLiteral("plot.document.fromData"), request, &error);
    if (!opened.toBool())
    {
        flashStatus(accessor, error.isEmpty() ? QStringLiteral("绘图侧未接管本次请求") : error);
        return QVariant(false);
    }
    flashStatus(accessor, QStringLiteral("已由数据集「%1」打开绘图（%2 条曲线）").arg(ds->name()).arg(channels.size()));
    return QVariant(true);
}

} // namespace

DataWorkbenchContribution::DataWorkbenchContribution(const instantiation::ServicesAccessor &accessor)
{
    using namespace nextpilot::plotscope;
    m_accessor = accessor;
    m_commands = accessor.get(workbench::Extensions::CommandService);
    m_statusbar = accessor.get(workbench::Extensions::StatusbarService);

    // 数据中枢由 DI 容器持有（registerSingleton SyncDescriptor），命令经
    // serviceFrom(accessor)=accessor.get(kDataEngineServiceId) 取用，无进程级全局指针。
    m_registered = true;

    // 注册失败时构造抛异常，析构不会执行；回滚注册避免残留。
    try
    {
        registerCommands();
        registerRibbon();
        registerStatusbar();
    }
    catch (...)
    {
        unregister();
        throw;
    }
}

DataWorkbenchContribution::~DataWorkbenchContribution() { unregister(); }

void DataWorkbenchContribution::dispose() { unregister(); }

void DataWorkbenchContribution::unregister()
{
    if (!m_registered)
        return;
    for (auto &d : m_disposables)
        if (d)
            d->dispose();
    m_disposables.clear();
    if (m_datasetCountEntry)
    {
        m_datasetCountEntry->dispose();
        m_datasetCountEntry = nullptr;
    }
    commands::commandsRegistry().removeCommandPresentations(QString::fromLatin1(kOwner));
    workbench::menuRegistry().removeMenuMetadata(QString::fromLatin1(kOwner));
    m_registered = false;
}

void DataWorkbenchContribution::registerCommands()
{
    using namespace nextpilot::plotscope;
    auto reg = [this](const char *id, commands::ICommandHandler handler) {
        auto token = commands::commandsRegistry().registerCommand(QString::fromLatin1(id), std::move(handler));
        if (token)
            m_disposables.append(std::shared_ptr<base::IDisposable>(std::move(token)));
    };
    reg(kDatasetAdd, &executeDatasetAdd);
    reg(kDatasetClear, &executeDatasetClear);
    reg(kDatasetList, &executeDatasetList);
    reg(kDatasetPlot, &executeDatasetPlot);
}

void DataWorkbenchContribution::registerRibbon()
{
    using namespace nextpilot::plotscope;
    auto &menus = workbench::menuRegistry();
    auto &cmds = commands::commandsRegistry();
    const QString owner = QString::fromLatin1(kOwner);
    const QString page = QString::fromLatin1(kRibbonPage);
    const QString group = QString::fromLatin1(kRibbonGroup);

    menus.registerMenu(page, QStringLiteral("数据"), 2, owner);
    menus.registerMenuGroup(page, group, QStringLiteral("常用"), 0, owner);

    struct Action
    {
        const char *id;
        const char *label;
        const char *icon;
        int order;
        bool large;
    };
    static const Action kActions[] = {
        {kDatasetAdd, "新建数据集", "dataset_add", 0, true},
        {kDatasetPlot, "绘图打开", "chart_timeseries", 1, true},
        {kDatasetList, "数据集列表", "dataset_list", 2, false},
        {kDatasetClear, "清空数据集", "trash", 3, false},
    };
    for (const Action &a : kActions)
    {
        const QString id = QString::fromLatin1(a.id);
        commands::CommandPresentation meta;
        meta.id = id;
        meta.title = QString::fromUtf8(a.label);
        meta.category = QStringLiteral("数据");
        meta.icon = QString::fromLatin1(a.icon);
        meta.provider = owner;
        meta.large = a.large;
        cmds.addCommandPresentation(meta);
        auto item = menus.appendMenuItem(
            workbench::MenuId::menubar(page),
            workbench::RibbonMenuItem(id, group, QString(), QVariant(), a.order, owner, QString::fromUtf8(a.label),
                                      QString::fromLatin1(a.icon), id, false, a.large, QString()));
        if (item)
            m_disposables.append(std::shared_ptr<base::IDisposable>(std::move(item)));
        // 命令面板贡献：与绘图命令 registerOne 同一套机制（对位 VSCode registerAction2
        // 的 f1=true）。命令面板可搜到数据命令。
        if (auto paletteItem = menus.appendMenuItem(workbench::MenuId::commandPalette(),
                                                    workbench::RibbonMenuItem(id, QString(), QString(), QVariant(), 0,
                                                                              owner, QString::fromUtf8(a.label),
                                                                              QString::fromLatin1(a.icon), id)))
            m_disposables.append(std::shared_ptr<base::IDisposable>(std::move(paletteItem)));
    }
}

void DataWorkbenchContribution::registerStatusbar()
{
    using namespace nextpilot::plotscope;
    if (!m_statusbar)
        return;
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(m_accessor);
    if (!models)
        return;

    workbench::IStatusbarEntry entry;
    entry.name = QStringLiteral("Dataset Count");
    entry.text = QStringLiteral("数据集: 0");
    entry.ariaLabel = QStringLiteral("数据集数量");
    entry.tooltip = QStringLiteral("已载入数据集数量");
    entry.extensionId = QStringLiteral("data");
    m_datasetCountEntry =
        m_statusbar->addEntry(entry, QStringLiteral("data.dataset.count"), workbench::StatusbarAlignment::LEFT, 10);

    // 订阅模型增删事件更新计数（订约撤销句柄随本贡献 dispose 释放）。
    m_disposables.append(std::shared_ptr<base::IDisposable>(
        models->onModelAdded()([this](dataengine::DatasetId) { updateDatasetCount(); })));
    m_disposables.append(std::shared_ptr<base::IDisposable>(
        models->onModelRemoved()([this](dataengine::DatasetId) { updateDatasetCount(); })));
}

void DataWorkbenchContribution::updateDatasetCount()
{
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(m_accessor);
    if (!m_datasetCountEntry || !models)
        return;
    workbench::IStatusbarEntry entry;
    entry.text = QStringLiteral("数据集: %1").arg(models->getModels().size());
    entry.name = QStringLiteral("Dataset Count");
    m_datasetCountEntry->update(entry);
}

} // namespace nextpilot::plotscope::contrib::data

namespace {

// 静态自注册 TU：对位 VSCode 模块副作用导入。构造函数 noexcept + factory 用
// make_unique(...).release()——满足 LLVM 23 两条静态初始化检查。
struct DataContributionRegistrar
{
    DataContributionRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.data"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<contrib::data::DataWorkbenchContribution>(a).release();
            },
            workbench::WorkbenchPhase::BlockStartup);
    }
};
[[maybe_unused]] const DataContributionRegistrar g_dataContributionRegistered;

} // namespace
