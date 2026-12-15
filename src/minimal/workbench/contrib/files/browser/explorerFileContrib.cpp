#include "explorerFileContrib.h"

#include "explorerViewlet.h"
#include "files.contribution.h" // files.exclude 默认表（E3 schema 默认值同源）

#include "platform/commands/common/commands.h"
#include "platform/configuration/common/configurationService.h"
#include "workbench/common/contributions.h"
#include "workbench/services/lifecycle/common/lifecycle.h"
#include "workbench/common/views.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "platform/instantiation/common/instantiationService.h"
#include "platform/workspace/common/workspace.h"

#include <QDebug>
#include <QWidget>
#include <QJsonObject>
#include <memory>

namespace nextpilot::plotscope::workbench::files {

using nextpilot::plotscope::commands::ICommandService;

namespace {

constexpr const char *kOwner = "core.workbench.files";

IViewContainer activityContainer()
{
    IViewContainer activity;
    activity.id = fileExplorerActivityId();
    activity.title = QStringLiteral("资源管理器");
    activity.area = QStringLiteral("activitybar");
    activity.icon = QStringLiteral("file_open");
    activity.order = 0;
    activity.panelTypes << fileExplorerViewId();
    return activity;
}

IViewContainer sidebarContainer()
{
    IViewContainer sidebar;
    sidebar.id = fileExplorerContainerId();
    sidebar.title = QStringLiteral("资源管理器");
    sidebar.area = QStringLiteral("sidebar");
    sidebar.icon = QStringLiteral("file_open");
    sidebar.order = 0;
    return sidebar;
}

IView fileView()
{
    IView view;
    view.id = fileExplorerViewId();
    view.name = QStringLiteral("资源管理器");
    view.container = fileExplorerContainerId();
    view.icon = QStringLiteral("file_open");
    view.order = 0;
    return view;
}

} // namespace

QString fileExplorerViewId() { return QStringLiteral("workbench.explorer.fileView"); }
QString fileExplorerActivityId() { return QStringLiteral("workbench.view.explorer"); }
QString fileExplorerContainerId() { return QStringLiteral("workbench.explorer"); }
QString fileExplorerOwner() { return QString::fromLatin1(kOwner); }

IExtensionContributions fileExplorerContributes()
{
    IExtensionContributions doc;
    doc.owner = fileExplorerOwner();
    doc.viewContainers << activityContainer() << sidebarContainer();
    doc.views << fileView();

    // ---- E3 配置注册（对位基准 files.contribution.ts:448-684 的 explorer 节点 +
    // :161-171 的 files.exclude；键名/枚举值/默认值/description 逐字）----
    // 消费面说明（验收口径：默认值与基准一致且真实影响行为；未消费项如实标注）：
    //   消费：explorer.autoReveal（打开文件后 reveal/选中）、explorer.confirmDelete、
    //         explorer.incrementalNaming（simple/disabled；smart 走 simple 并登记 follow-up）、
    //         explorer.enableDragAndDrop、explorer.openEditors.visible、
    //         explorer.openEditors.sortOrder、files.exclude（视图层隐藏，叠加默认表）。
    //   注册未消费（能力缺口如实标注，follow-up 挂 [E0]）：
    //         explorer.sortOrder / sortOrderLexicographicOptions / sortOrderReverse
    //         —— QFileSystemModel 无自定义排序谓词通道，自研排序模型已被 E2-R1 裁决否决；
    //         explorer.compactFolders —— 单子目录压缩需模型/视图双端配合，同上；
    //         explorer.autoRevealExclude —— reveal 排除路径，随 reveal 深化；
    //         explorer.openEditors.minVisible —— 列表预分配 UI 细节。
    auto addBool = [](const QString &key, bool def, const QString &description) {
        IConfigurationPropertySchema s;
        s.key = key;
        s.type = QStringLiteral("boolean");
        s.defaultValue = def;
        s.description = description;
        return s;
    };
    auto addEnum = [](const QString &key, const QStringList &values, const QString &def, const QString &description) {
        IConfigurationPropertySchema s;
        s.key = key;
        s.type = QStringLiteral("string");
        s.enumValues = values;
        s.defaultValue = def;
        s.description = description;
        return s;
    };

    IConfigurationNode explorer;
    explorer.id = QStringLiteral("explorer");
    explorer.title = QStringLiteral("File Explorer"); // 基准 explorerConfigurationTitle
    explorer.order = 10;                              // 基准 'order': 10
    // 基准 'explorer.openEditors.visible'（default 9, minimum 1）。
    {
        IConfigurationPropertySchema s =
            addEnum(QStringLiteral("explorer.openEditors.visible"), {}, QStringLiteral("9"),
                    QStringLiteral("The initial maximum number of editors shown in the Open Editors pane. Exceeding "
                                   "this limit will show a scroll bar and allow resizing the pane to display more "
                                   "items."));
        s.type = QStringLiteral("number");
        s.defaultValue = 9;
        s.minimum = 1.0;
        s.hasMinimum = true;
        explorer.properties.append(s);
    }
    // 基准 'explorer.openEditors.minVisible'（default 0, minimum 0；注册未消费）。
    {
        IConfigurationPropertySchema s =
            addEnum(QStringLiteral("explorer.openEditors.minVisible"), {}, QStringLiteral("0"),
                    QStringLiteral("The minimum number of editor slots pre-allocated in the Open Editors pane. If set "
                                   "to 0 the Open Editors pane will dynamically resize based on the number of "
                                   "editors."));
        s.type = QStringLiteral("number");
        s.defaultValue = 0;
        s.minimum = 0.0;
        s.hasMinimum = true;
        explorer.properties.append(s);
    }
    // 基准 'explorer.openEditors.sortOrder'（3 枚举，default editorOrder）。
    explorer.properties.append(
        addEnum(QStringLiteral("explorer.openEditors.sortOrder"),
                {QStringLiteral("editorOrder"), QStringLiteral("alphabetical"), QStringLiteral("fullPath")},
                QStringLiteral("editorOrder"),
                QStringLiteral("Controls the sorting order of editors in the Open Editors pane.")));
    // 基准 'explorer.autoReveal'（default true）。基准 schema 是 ['boolean','string'] 枚举
    // [true,false,'focusNoScroll']；本仓 schema type 为单值（C++ 承载差异登记），
    // 设置页呈现 boolean，消费层仍接受字符串值 focusNoScroll。
    explorer.properties.append(
        addBool(QStringLiteral("explorer.autoReveal"), true,
                QStringLiteral("Controls whether the Explorer should automatically reveal and select files when "
                               "opening them.")));
    // 基准 'explorer.enableDragAndDrop'（default true）。
    explorer.properties.append(
        addBool(QStringLiteral("explorer.enableDragAndDrop"), true,
                QStringLiteral("Controls whether the Explorer should allow to move files and folders via drag and "
                               "drop. This setting only effects drag and drop from inside the Explorer.")));
    // 基准 'explorer.confirmDelete'（default true）。
    explorer.properties.append(
        addBool(QStringLiteral("explorer.confirmDelete"), true,
                QStringLiteral("Controls whether the Explorer should ask for confirmation when deleting files and "
                               "folders.")));
    // 基准 'explorer.incrementalNaming'（simple/smart/disabled，default simple）。
    explorer.properties.append(addEnum(QStringLiteral("explorer.incrementalNaming"),
                                       {QStringLiteral("simple"), QStringLiteral("smart"), QStringLiteral("disabled")},
                                       QStringLiteral("simple"),
                                       QStringLiteral("Controls which naming strategy to use when giving a new name "
                                                      "to a duplicated Explorer item on paste.")));
    // 基准 'explorer.compactFolders'（default true；注册未消费）。
    explorer.properties.append(
        addBool(QStringLiteral("explorer.compactFolders"), true,
                QStringLiteral("Controls whether the Explorer should render folders in a compact form. In such a "
                               "form, single child folders will be compressed in a combined tree element. Useful for "
                               "Java package structures, for example.")));
    // 基准 'explorer.sortOrder'（6 枚举，default default；注册未消费）。
    explorer.properties.append(
        addEnum(QStringLiteral("explorer.sortOrder"),
                {QStringLiteral("default"), QStringLiteral("mixed"), QStringLiteral("filesFirst"),
                 QStringLiteral("type"), QStringLiteral("modified"), QStringLiteral("foldersNestsFiles")},
                QStringLiteral("default"),
                QStringLiteral("Controls the property-based sorting of files and folders in the Explorer. When "
                               "`#explorer.fileNesting.enabled#` is enabled, also controls sorting of nested files.")));
    // 基准 'explorer.sortOrderLexicographicOptions'（4 枚举，default default；注册未消费）。
    explorer.properties.append(addEnum(
        QStringLiteral("explorer.sortOrderLexicographicOptions"),
        {QStringLiteral("default"), QStringLiteral("upper"), QStringLiteral("lower"), QStringLiteral("unicode")},
        QStringLiteral("default"),
        QStringLiteral("Controls the lexicographic sorting of file and folder names in the Explorer.")));
    // 基准 'explorer.sortOrderReverse'（default false；注册未消费）。
    explorer.properties.append(
        addBool(QStringLiteral("explorer.sortOrderReverse"), false,
                QStringLiteral("Controls whether the file and folder sort order, should be reversed.")));
    // 基准 'explorer.autoRevealExclude'（object；注册未消费）。
    {
        IConfigurationPropertySchema s;
        s.key = QStringLiteral("explorer.autoRevealExclude");
        s.type = QStringLiteral("object");
        QJsonObject def;
        def.insert(QStringLiteral("**/node_modules"), true);
        def.insert(QStringLiteral("**/bower_components"), true);
        s.defaultValue = def;
        s.description = QStringLiteral("Configure paths or glob patterns for excluding files and folders from being "
                                       "revealed and selected in the Explorer when they are opened.");
        explorer.properties.append(s);
    }
    doc.configurations.append(explorer);

    // 基准 'files' 节点的 'files.exclude'（files.contribution.ts:161-171；object，
    // 默认表 6 项逐字；消费 = 视图层隐藏叠加默认表）。
    IConfigurationNode filesNode;
    filesNode.id = QStringLiteral("files");
    filesNode.title = QStringLiteral("Files");
    {
        IConfigurationPropertySchema s;
        s.key = QStringLiteral("files.exclude");
        s.type = QStringLiteral("object");
        QJsonObject def;
        for (const QString &pattern : defaultFilesExcludePatterns())
            def.insert(pattern, true);
        s.defaultValue = def;
        s.description = QStringLiteral("Configure glob patterns for excluding files and folders from the explorer.");
        filesNode.properties.append(s);
    }
    doc.configurations.append(filesNode);

    // 声明面只留 views：文件由 Scintilla（priority=Default, scheme=file）唯一承载，
    // 内置文本编辑器已退役，不再有 builtin 兜底编辑器参与候选。
    return doc;
}

namespace {

// 对位基准 files.contribution.ts:108 的 `registerWorkbenchContribution2(ExplorerViewletViewsContribution.ID, ExplorerViewletViewsContribution, BlockStartup)`：
// 进程级注册一次；workspaceFolder 从容器里的 workspace 服务取，不在这里塞外部参数。
struct FileExplorerContributionRegistration
{
    // noexcept：registerWorkbenchContribution2 只往 registry 塞 descriptor 不抛异常；
    // 同时满足 clang-tidy 23 的 bugprone-throwing-static-initialization（修法对位
    // PlotPageContributionRegistrar）。
    FileExplorerContributionRegistration() noexcept
    {
        registerWorkbenchContribution2(
            fileExplorerOwner(),
            [](const nextpilot::plotscope::instantiation::ServicesAccessor &a) {
                return std::make_unique<ExplorerViewletViewsContribution>(a).release();
            },
            WorkbenchPhase::BlockStartup);
    }
};
const FileExplorerContributionRegistration g_fileExplorerContributionRegistration;

} // namespace

ExplorerViewletViewsContribution::ExplorerViewletViewsContribution(
    const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    // 对位 VSCode ExplorerViewletViewsContribution：ctor 经 ServicesAccessor 取依赖并
    // 完成装配（原 initialize 逻辑并入构造）。声明面（views/customEditors）与运行层
    // provider 由 contribution 自包含地挂进各注册表。这些表在组合根早期就绪，早于
    // build——因此 contribution 走 BlockStartup(Starting) 阶段即可。
    m_declarations = &viewsRegistry();
    m_providers = accessor.get(Extensions::ViewProviderService);
    m_editorResolver = accessor.get(Extensions::EditorResolverService);
    if (!m_declarations || !m_providers || !m_editorResolver)
    {
        qWarning() << "files: 视图注册表未就绪，File Explorer 不注册";
        return;
    }

    // 工作区根从 IWorkspaceContextService 取——与 workspace 服务共享同一份事实。
    QString root;
    if (auto *workspace = accessor.get(Extensions::WorkspaceService))
    {
        const QStringList folders = workspace->workspaceFolders();
        if (!folders.isEmpty())
            root = folders.first();
    }
    const QString owner = fileExplorerOwner();
    // 声明先于 provider：registerEditor 要求 viewType 已声明。
    // 两块先各自 validate 再写（整份登记或整份拒绝），失败即早退，不留半挂载。
    const IExtensionContributions doc = fileExplorerContributes();
    if (!m_declarations->validate(doc, owner) || !m_editorResolver->validate(doc, owner))
    {
        m_declarations = nullptr;
        m_providers = nullptr;
        m_editorResolver = nullptr;
        qWarning() << "files: 视图声明未登记（全局 id 冲突），File Explorer 不注册";
        return;
    }
    m_declarations->declare(doc, owner);
    m_editorResolver->declare(doc, owner);
    // E3：explorer.* / files.exclude 设置 schema 归 ConfigSpecs（对位基准
    // files.contribution.ts 的 registerConfiguration 顶层自注册；设置页可编辑）。
    if (auto *configurations = accessor.get(workbench::Extensions::ConfigSpecs))
    {
        m_configSpecs = configurations;
        m_configSpecs->declare(owner, doc.configurations);
    }

    m_viewRegistration = m_providers->registerProvider(
        fileExplorerViewId(),
        [root](Workbench &workbench, ICommandService &, QWidget *parent) {
            return new ExplorerViewPaneContainer(workbench, root, parent);
        },
        owner);
    if (!m_viewRegistration)
    {
        rollback(owner);
        qWarning() << "files: File Explorer view provider 注册失败，已回滚声明";
        return;
    }

    // 本贡献只负责资源管理器视图：内置文本编辑器已退役，文件由 Scintilla
    // （priority=Default, scheme=file）唯一承载，装配期不再有"让位"裁决。
}

void ExplorerViewletViewsContribution::rollback(const QString &owner)
{
    if (m_declarations)
        m_declarations->undeclare(owner);
    if (m_editorResolver)
        m_editorResolver->undeclare(owner);
    if (m_configSpecs)
        m_configSpecs->undeclare(owner);
    m_configSpecs = nullptr;
    if (m_providers)
        m_providers->unregisterOwner(owner);
    m_declarations = nullptr;
    m_providers = nullptr;
    m_editorResolver = nullptr;
}

void ExplorerViewletViewsContribution::dispose()
{
    // 对位基准 register 返回的 IDisposable：显式 dispose() 触发撤销 lambda 再 reset()。
    if (m_viewRegistration)
        m_viewRegistration->dispose();
    m_viewRegistration.reset();
    rollback(fileExplorerOwner());
}

} // namespace nextpilot::plotscope::workbench::files
