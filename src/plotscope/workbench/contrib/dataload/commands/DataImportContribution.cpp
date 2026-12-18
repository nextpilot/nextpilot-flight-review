#include "DataImportContribution.h"

#include "DataDialogs.h"
#include "IDataEngineService.h"
#include "Dataset.h"
#include "ParserCatalog.h"
#include "platform/actions/common/actions.h"
#include "platform/commands/common/commands.h"
#include "platform/dialogs/common/dialogs.h"
#include "workbench/common/contributions.h"
#include "workbench/services/editor/common/editorService.h"
#include "workbench/services/statusbar/browser/statusbar.h"

#include <QApplication>
#include <QCoreApplication>
#include <QUrl>
#include <QVariant>
#include <QVariantMap>

#include <memory>

namespace nextpilot::plotscope::contrib::data {

using nextpilot::plotscope::contrib::Result;
using nextpilot::plotscope::dataengine::IDataEngineService;
using nextpilot::plotscope::dataengine::IModelService;
using nextpilot::plotscope::dataengine::modelsFrom;
using nextpilot::plotscope::dataengine::serviceFrom;
namespace progress = nextpilot::plotscope::progress;

namespace {

constexpr const char *kOwner = "core.dataLoad";
constexpr const char *kRibbonPage = "ribbon.page.data";
constexpr const char *kGroupSources = "ribbon.group.data.sources";
constexpr const char *kCmdLoad = "data.load";
constexpr const char *kCmdPick = "data.load.pick";
constexpr const char *kCmdRecent = "data.recent";
constexpr const char *kDataTableViewType = "workbench.editor.dataTable";

// dataset:/<id>/<table>：数据表格 customEditor 的资源形态。
// 表名按 URI 段编码，避免 #/? 被 QUrl 当 fragment/query 截断；解析端对应解码。
QString dataTableRef(int datasetId, const QString &table)
{
    return QStringLiteral("dataset:/%1/%2").arg(datasetId).arg(QString::fromLatin1(QUrl::toPercentEncoding(table)));
}

// 载入主数据集并打开数据表格页。返回 dataset id（失败返回 kInvalidDataset）。
// optionsJson：导入对话框收集的解析参数（JSON），经 IngestOptions.parserOptions 透传给
// 每个解析器实例的 configure(ctx, json)；空 = 解析器内置默认（老调用不变）。
int loadAndOpen(IDataEngineService *service, IModelService *models,
                nextpilot::plotscope::workbench::IEditorService *editors, const QString &path, const QString &format,
                const QByteArray &optionsJson = {})
{
    if (!service || path.isEmpty())
        return nextpilot::plotscope::dataengine::kInvalidDataset;

    QStringList parsers;
    if (!format.isEmpty())
        parsers << format;
    nextpilot::plotscope::context::IngestOptions options;
    options.parserOptions = optionsJson;
    const Result<int> loaded = service->orchestrator().openFile(path, parsers, QString(), options);
    if (!loaded.ok())
        return nextpilot::plotscope::dataengine::kInvalidDataset;

    const int id = loaded.value();
    if (!editors)
        return id;

    const auto *ds = models ? models->getModel(id) : nullptr;
    if (ds && !ds->tableNames().isEmpty())
    {
        nextpilot::plotscope::workbench::IResourceEditorInput ref;
        ref.resource = dataTableRef(id, ds->tableNames().first());
        ref.mime = QStringLiteral("application/x-dataset-table");
        ref.label = ds->name();
        editors->openEditor(QString::fromLatin1(kDataTableViewType), ref);
    }
    return id;
}

} // namespace

DataImportContribution::DataImportContribution(const ServicesAccessor &accessor) : m_accessor(accessor)
{
    using namespace nextpilot::plotscope;
    m_commands = accessor.get(workbench::Extensions::CommandService);
    m_editors = accessor.get(workbench::Extensions::EditorService);
    m_statusbar = accessor.get(workbench::Extensions::StatusbarService);
    m_progress = accessor.get(instantiation::kProgressService);

    m_registered = true;
    registerCommands();
    registerSourceGallery();
    registerProgressStatusbar();
}

DataImportContribution::~DataImportContribution() { unregister(); }

void DataImportContribution::dispose() { unregister(); }

void DataImportContribution::unregister()
{
    if (!m_registered)
        return;
    for (auto &d : m_disposables)
        if (d)
            d->dispose();
    m_disposables.clear();
    commands::commandsRegistry().removeCommandPresentations(QString::fromLatin1(kOwner));
    workbench::menuRegistry().removeMenuMetadata(QString::fromLatin1(kOwner));
    m_registered = false;
}

void DataImportContribution::registerCommands()
{
    using namespace nextpilot::plotscope;

    // data.load：按 path(+format) 摄取并打开表格；供命令面板/脚本/画廊直接调用。
    auto loadHandler = [this](const QVariantMap &args) -> QVariant {
        const QString path = args.value(QStringLiteral("path")).toString();
        // 数据源画廊项（CSV 等）绑定 data.load 并带 format，但没有 path——画廊点击本身
        // 无从知道要导入哪个文件。转调无参的 data.load.pick
        // 弹导入对话框，与命令面板同一入口。pickHandler 收齐 path/format/options 后再走
        // data.load（此时 path 非空），不会递归。headless 无对话框时 picked.accepted=false 直接返回。
        if (path.isEmpty() && m_commands)
            return m_commands->executeCommand(QString::fromLatin1(kCmdPick), {});
        // 画廊入口经 dispatcher 把格式放进 data；命令面板/脚本走 format。两者都收。
        const QString format = args.value(QStringLiteral("format")).toString().isEmpty()
                                   ? args.value(QStringLiteral("data")).toString()
                                   : args.value(QStringLiteral("format")).toString();
        // 解析参数：data.load.pick 从导入对话框收集的 JSON；脚本/CLI 可直接传。
        const QByteArray optionsJson = args.value(QStringLiteral("options")).toByteArray();
        if (m_statusbar)
        {
            m_statusbar->updateEntry(QStringLiteral("data.load.progress"), QStringLiteral("加载中…"));
            QCoreApplication::processEvents(); // 让阻塞摄取前的"加载中"有机会绘制
        }
        // 对位 VSCode：长任务经 IProgressService.withProgress 承载进度语义
        // （progress.ts:21/25）。task 内 report 两步：摄取开始、表格打开完成。
        // 返回 R 与基准 withProgress<R> 一致；statusbar 文案是其可见投影。
        progress::IProgressOptions progressOpts;
        progressOpts.location = progress::ProgressLocation::Notification;
        progressOpts.title = QStringLiteral("加载数据").toStdString();
        progressOpts.total = 2;
        auto task = [&](progress::IProgress<> &p) -> int {
            p.report(progress::IProgressStep{1, 2});
            const int loaded =
                loadAndOpen(serviceFrom(m_accessor), modelsFrom(m_accessor), m_editors, path, format, optionsJson);
            p.report(progress::IProgressStep{1, 2});
            return loaded;
        };
        // m_progress 由 accessor.get(kProgressService) 注入；headless 场景未注册时用
        // 本地实现兜底，保证 data.load 仍可执行（对位基准服务的可选注入语义）。
        progress::ProgressService fallback;
        progress::IProgressService *progressService = m_progress ? m_progress : &fallback;
        const int id = progressService->withProgress<int>(progressOpts, task);
        if (id != dataengine::kInvalidDataset && m_commands)
        {
            // 加载成功记入最近文件（data.recent 命令读写同一处，不复制 storage key）。
            QVariantMap recentArgs;
            recentArgs.insert(QStringLiteral("path"), path);
            m_commands->executeCommand(QString::fromLatin1(kCmdRecent), recentArgs);
        }
        // 成功后清空条目（空闲不占位）；失败留提示，下次载入时覆盖。
        if (m_statusbar)
            m_statusbar->updateEntry(QStringLiteral("data.load.progress"),
                                     id == dataengine::kInvalidDataset ? QStringLiteral("加载失败") : QString());
        return QVariant(static_cast<qlonglong>(id));
    };
    auto loadToken =
        commands::commandsRegistry().registerCommand(QString::fromLatin1(kCmdLoad), std::move(loadHandler));
    if (loadToken)
        m_disposables.append(std::shared_ptr<base::IDisposable>(std::move(loadToken)));

    // data.load.pick：1:1 重建老 ImportDialog（格式选择/后缀嗅探/解析选项/文件预览），
    // 收集 path/format/options 后走 data.load（与 CLI/脚本同路径，headless 不会触发）。
    auto pickHandler = [this](const QVariantMap &) -> QVariant {
        QWidget *parent = QApplication::activeWindow();
        const QStringList parserIds = context::ParserCatalog::ids();
        const auto picked = contrib::data::runImportDialog(parserIds, QString(), parent,
                                                           m_accessor.get(workbench::Extensions::FileDialogService));
        if (!picked.accepted)
            return QVariant(false);
        QVariantMap args;
        args.insert(QStringLiteral("path"), picked.path);
        if (!picked.format.isEmpty())
            args.insert(QStringLiteral("format"), picked.format);
        if (!picked.optionsJson.isEmpty())
            args.insert(QStringLiteral("options"), picked.optionsJson);
        return m_commands ? m_commands->executeCommand(QString::fromLatin1(kCmdLoad), args) : QVariant(false);
    };
    auto pickToken =
        commands::commandsRegistry().registerCommand(QString::fromLatin1(kCmdPick), std::move(pickHandler));
    if (pickToken)
        m_disposables.append(std::shared_ptr<base::IDisposable>(std::move(pickToken)));

    auto &cmds = commands::commandsRegistry();
    commands::CommandPresentation pickMeta;
    pickMeta.id = QString::fromLatin1(kCmdPick);
    pickMeta.title = QStringLiteral("打开数据文件…");
    pickMeta.category = QStringLiteral("数据");
    pickMeta.icon = QStringLiteral("folder_open");
    pickMeta.provider = QString::fromLatin1(kOwner);
    cmds.addCommandPresentation(pickMeta);

    // 命令面板贡献（对位基准 registerAction2 的 f1=true → appendMenuItem(MenuId.CommandPalette)）：
    // 命令面板候选只从该贡献点取（workbench.cpp:1683）。data.load.pick 无参、会弹导入对话框，
    // 是从 GUI 把 CSV 导入为可绘图数据集的唯一入口；不贡献则 Ctrl+Shift+P 搜不到，核心链路断裂。
    if (auto paletteItem = workbench::menuRegistry().appendMenuItem(
            workbench::MenuId::commandPalette(),
            workbench::RibbonMenuItem(QString::fromLatin1(kCmdPick), QString(), QString(), QVariant(), 0,
                                      QString::fromLatin1(kOwner), pickMeta.title, pickMeta.icon,
                                      QString::fromLatin1(kCmdPick))))
        m_disposables.append(std::shared_ptr<base::IDisposable>(std::move(paletteItem)));

    // 画廊各条目共享 data.load 这一条呈现（按 id 唯一）：格式差异由菜单项 label/value 承载。
    commands::CommandPresentation loadMeta;
    loadMeta.id = QString::fromLatin1(kCmdLoad);
    loadMeta.title = QStringLiteral("按格式加载数据");
    loadMeta.category = QStringLiteral("数据");
    loadMeta.icon = QStringLiteral("file_open");
    loadMeta.provider = QString::fromLatin1(kOwner);
    cmds.addCommandPresentation(loadMeta);
}

void DataImportContribution::registerSourceGallery()
{
    using namespace nextpilot::plotscope;
    auto &menus = workbench::menuRegistry();
    const QString owner = QString::fromLatin1(kOwner);
    const QString page = QString::fromLatin1(kRibbonPage);

    // order 2：常用(0) 与绘图播放组(1) 之后。图库面板的 sizeHint 远大于其实绘宽度，
    // 布局会把排在它后面的组推到页外，故图库组保持在数据页最后。
    menus.registerMenuGroup(page, QString::fromLatin1(kGroupSources), QStringLiteral("数据源"), 2, owner);

    // 来源画廊：每个已注册解析器一个条目，value=解析器 id（作为 data.load 的 format 参数）。
    // 对位老 DataModule 的 data.source.<id>，但点击行为改走 data.load 命令（无 Intent）。
    const QStringList formatIds = context::ParserCatalog::ids();
    for (int i = 0; i < formatIds.size(); ++i)
    {
        const QString &format = formatIds.at(i);
        auto item = menus.appendMenuItem(
            workbench::MenuId::menubar(page),
            workbench::RibbonMenuItem(QString::fromLatin1(kCmdLoad), QString::fromLatin1(kGroupSources), QString(),
                                      QVariant(format), i, owner, format, QStringLiteral("file_open"),
                                      QString::fromLatin1(kCmdLoad), false, false, QStringLiteral("文件格式")));
        if (item)
            m_disposables.append(std::shared_ptr<base::IDisposable>(std::move(item)));
    }
}

void DataImportContribution::registerProgressStatusbar()
{
    using namespace nextpilot::plotscope;
    if (!m_statusbar)
        return;
    workbench::IStatusbarEntry entry;
    entry.name = QStringLiteral("Data Load Progress");
    // 空闲时不占位：进度条目只在载入过程中出现（VSCode 的状态栏也没有常驻「就绪」，
    // 常驻一条会和启动消息重复显示）。
    entry.text = QString();
    entry.ariaLabel = QStringLiteral("数据加载进度");
    entry.tooltip = QStringLiteral("数据文件载入状态");
    entry.extensionId = QStringLiteral("data");
    // 推模式条目：addEntry 登记后由 updateEntry(id,text) 更新文案。
    auto token =
        m_statusbar->addEntry(entry, QStringLiteral("data.load.progress"), workbench::StatusbarAlignment::LEFT, 20);
    if (token)
        m_disposables.append(std::shared_ptr<base::IDisposable>(std::move(token)));
}

} // namespace nextpilot::plotscope::contrib::data

namespace {

// 静态自注册 TU：对位 VSCode 模块副作用导入（noexcept + make_unique().release()）。
struct DataLoadContributionRegistrar
{
    DataLoadContributionRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.dataLoad"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<contrib::data::DataImportContribution>(a).release();
            },
            // 本贡献的 data.load 命令捕获 EditorService（build() 内才入 collection），
            // 对位基准 UI/editor 贡献的 BlockRestore（Ready，build 之后）。
            workbench::WorkbenchPhase::BlockRestore);
    }
};
[[maybe_unused]] const DataLoadContributionRegistrar g_dataLoadContributionRegistered;

} // namespace
