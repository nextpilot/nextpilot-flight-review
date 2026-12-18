#include "platform/configuration/common/configurationService.h"
#include "workbench/services/editor/common/editorService.h"
#include "workbench/contrib/preferences/browser/preferences.contribution.h"

#include "platform/configuration/common/configurationService.h"
#include "workbench/contrib/preferences/browser/settingsEditor2.h"
#include "workbench/services/preferences/common/preferencesEditorInput.h"
#include "workbench/contrib/preferences/browser/settingsWidgets.h"
#include "base/common/errors.h"
#include "workbench/common/contributions.h"
#include "workbench/services/lifecycle/common/lifecycle.h"
#include "workbench/common/views.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "platform/commands/common/commands.h"
#include "platform/actions/common/actions.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <memory>

namespace nextpilot::plotscope::workbench::settings {

using nextpilot::plotscope::commands::ICommandService;
using nextpilot::plotscope::instantiation::InstantiationService;

namespace {

constexpr const char *kOwner = "core.settings";
constexpr const char *kOpenSettingsCommand = "workbench.action.openSettings";

// 对位基准 openRawDefaultSettings：生成"所有声明键的 defaultValue"快照 JSON（真实数据，
// 来自 settingsContributes() 的 schema，非写死），写到临时文件供 file: 编辑器打开。
// 返回空串表示失败（如内存模式无临时目录）。
QString writeRawDefaultSettingsSnapshot(const instantiation::ServicesAccessor &accessor)
{
    Q_UNUSED(accessor);
    QJsonObject snapshot;
    const IExtensionContributions doc = settingsContributes();
    for (const auto &node : doc.configurations)
        for (const auto &prop : node.properties)
            if (!prop.defaultValue.isUndefined())
                snapshot.insert(prop.key, prop.defaultValue);

    const QString path = QDir::tempPath() + QStringLiteral("/plotscope-default-settings.json");
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return {};
    f.write(QJsonDocument(snapshot).toJson(QJsonDocument::Indented));
    f.close();
    return path;
}

} // namespace

IExtensionContributions settingsContributes()
{
    IExtensionContributions doc;
    doc.owner = QString::fromLatin1(kOwner);

    IWebviewEditor editor;
    editor.viewType = SettingsEditor2::viewType();
    editor.displayName = QStringLiteral("设置");
    // 设置页只接 settings: scheme，不按 mime 抢 application/json 文件：
    // 基准的选择器是 scheme 维度，mime 粒度会让普通 json 也被设置页接管。
    editor.priority = QStringLiteral("builtin");
    ContributedEditorSelector selector;
    selector.scheme = QStringLiteral("settings");
    editor.selector.append(selector);
    doc.customEditors.append(editor);

    // files.associations：文件 glob → 语言 id 的用户关联（对位基准
    // files.contribution.ts:205-211 的 FILES_ASSOCIATIONS_CONFIG）。
    // 与 workbench.editorAssociations 同层声明，  ILanguageService.updateMime() 消费：
    // 显式关联优先于 contributes.languages 的后缀声明（语言判定第一级）。
    {
        IConfigurationPropertySchema schema;
        schema.key = QStringLiteral("files.associations");
        schema.type = QStringLiteral("object");
        schema.scope = configuration::parseScope(QStringLiteral("resource"));
        schema.description = QStringLiteral("把文件 glob 模式关联到语言（例如 \"*.py\": \"python\"）。"
                                            "含路径分隔符的模式匹配完整路径，否则只匹配文件名。");
        IConfigurationNode node;
        node.id = QStringLiteral("files");
        node.title = QStringLiteral("文件");
        node.order = 1;
        node.properties.append(schema);
        doc.configurations.append(node);
    }

    // files.autoSave / files.autoSaveDelay：对位基准 files.contribution.ts:283-302。
    // 四值 off/afterDelay/onFocusChange/onWindowChange，默认 off；delay 默认 1000ms。
    // 消费方为 workbench 的 EditorAutoSave（F13），经 IConfigurationService 实时读取。
    {
        IConfigurationNode node;
        node.id = QStringLiteral("files.autoSaveSettings");
        node.title = QStringLiteral("文件自动保存");
        node.order = 1;

        IConfigurationPropertySchema autoSave;
        autoSave.key = QStringLiteral("files.autoSave");
        autoSave.type = QStringLiteral("string");
        autoSave.defaultValue = QStringLiteral("off");
        autoSave.enumValues = {QStringLiteral("off"), QStringLiteral("afterDelay"), QStringLiteral("onFocusChange"),
                               QStringLiteral("onWindowChange")};
        autoSave.scope = configuration::parseScope(QStringLiteral("resource"));
        autoSave.description = QStringLiteral("控制有未保存更改的编辑器如何自动保存。");
        node.properties.append(autoSave);

        IConfigurationPropertySchema delay;
        delay.key = QStringLiteral("files.autoSaveDelay");
        delay.type = QStringLiteral("number");
        delay.defaultValue = 1000;
        delay.scope = configuration::parseScope(QStringLiteral("resource"));
        delay.description = QStringLiteral("自动保存前的延迟（毫秒），仅在 files.autoSave 为 afterDelay 时生效。");
        node.properties.append(delay);

        doc.configurations.append(node);
    }

    // editor.minimap.*：对位基准 editorOptions.ts 的 IEditorMinimapOptions 默认值
    // （enabled=true / size=proportional / showSlider=mouseover / renderCharacters=true /
    // maxColumn=120）。ScintillaEditorWidget 经 IConfigurationService 读取并订阅变更。
    {
        IConfigurationNode node;
        node.id = QStringLiteral("editor");
        node.title = QStringLiteral("编辑器");
        node.order = 2;

        IConfigurationPropertySchema enabled;
        enabled.key = QStringLiteral("editor.minimap.enabled");
        enabled.type = QStringLiteral("boolean");
        enabled.defaultValue = true;
        enabled.scope = configuration::parseScope(QStringLiteral("window"));
        enabled.description = QStringLiteral("控制是否渲染编辑器右侧的小地图。");
        node.properties.append(enabled);

        IConfigurationPropertySchema renderChars;
        renderChars.key = QStringLiteral("editor.minimap.renderCharacters");
        renderChars.type = QStringLiteral("boolean");
        renderChars.defaultValue = true;
        renderChars.scope = configuration::parseScope(QStringLiteral("window"));
        renderChars.description = QStringLiteral("在小地图中渲染实际文字，而非纯色块。");
        node.properties.append(renderChars);

        IConfigurationPropertySchema slider;
        slider.key = QStringLiteral("editor.minimap.showSlider");
        slider.type = QStringLiteral("string");
        slider.defaultValue = QStringLiteral("mouseover");
        slider.scope = configuration::parseScope(QStringLiteral("window"));
        slider.enumValues = {QStringLiteral("always"), QStringLiteral("mouseover")};
        slider.description = QStringLiteral("控制小地图视口框的显示时机。");
        node.properties.append(slider);

        // 对位基准 IEditorMinimapOptions.size：'proportional' | 'fill' | 'fit'（默认 proportional）。
        IConfigurationPropertySchema size;
        size.key = QStringLiteral("editor.minimap.size");
        size.type = QStringLiteral("string");
        size.defaultValue = QStringLiteral("proportional");
        size.scope = configuration::parseScope(QStringLiteral("window"));
        size.enumValues = {QStringLiteral("proportional"), QStringLiteral("fill"), QStringLiteral("fit")};
        size.description = QStringLiteral("小地图的缩放方式：proportional 固定行高、fill 填满、fit 适配。");
        node.properties.append(size);

        IConfigurationPropertySchema maxColumn;
        maxColumn.key = QStringLiteral("editor.minimap.maxColumn");
        maxColumn.type = QStringLiteral("number");
        maxColumn.defaultValue = 120;
        maxColumn.scope = configuration::parseScope(QStringLiteral("window"));
        maxColumn.description = QStringLiteral("限制小地图每行渲染的列数（默认 120）。");
        node.properties.append(maxColumn);

        // 对位基准 editorOptions.ts:4027-4042 的 EditorRenderLineNumbersOption：
        // off/on/relative/interval，默认 on。ScintillaEditorWidget 经 IConfigurationService 读取。
        IConfigurationPropertySchema lineNumbers;
        lineNumbers.key = QStringLiteral("editor.lineNumbers");
        lineNumbers.type = QStringLiteral("string");
        lineNumbers.defaultValue = QStringLiteral("on");
        lineNumbers.scope = configuration::parseScope(QStringLiteral("window"));
        lineNumbers.enumValues = {QStringLiteral("off"), QStringLiteral("on"), QStringLiteral("relative"),
                                  QStringLiteral("interval")};
        lineNumbers.description =
            QStringLiteral("控制行号的显示方式：off 隐藏、on 绝对、relative 相对光标、interval 每隔 10 行。");
        node.properties.append(lineNumbers);

        // 对位基准 editorOptions.ts:6319 EditorOption.codeLens（默认 true）。
        IConfigurationPropertySchema codeLens;
        codeLens.key = QStringLiteral("editor.codeLens");
        codeLens.type = QStringLiteral("boolean");
        codeLens.defaultValue = true;
        codeLens.scope = configuration::parseScope(QStringLiteral("window"));
        codeLens.description = QStringLiteral("控制是否在编辑器中显示代码透镜（Code Lens）。");
        node.properties.append(codeLens);

        // 对位基准 workbench.contribution.ts:846 `workbench.tips.enabled`：空编辑器组的
        // 水印是否显示快捷键提示。关闭后字标仍在、条目清空（基准 EditorGroupWatermark.render
        // 早退，只清 .shortcuts）。基准未声明 scope ⇒ 默认 window。
        IConfigurationPropertySchema tipsEnabled;
        tipsEnabled.key = QStringLiteral("workbench.tips.enabled");
        tipsEnabled.type = QStringLiteral("boolean");
        tipsEnabled.defaultValue = true;
        tipsEnabled.scope = configuration::parseScope(QStringLiteral("window"));
        tipsEnabled.description = QStringLiteral("启用时，没有打开编辑器时会在空组上显示水印快捷键提示。");
        node.properties.append(tipsEnabled);

        // 对位基准 editor.ts:67 / common/editor.ts:1355 的 DoubleClickTabToToggleEditorGroupSizes：
        // maximize/expand/off，默认 expand。双击已固定页签时按此决定切组尺寸；双击未固定页
        // 一律 pin（与配置无关）。本仓 ADS 无组尺寸概念，切组尺寸分支如实裁剪，
        // 说明见 multiEditorTabsControl.h。
        IConfigurationPropertySchema dblClickTab;
        dblClickTab.key = QStringLiteral("workbench.editor.doubleClickTabToToggleEditorGroupSizes");
        dblClickTab.type = QStringLiteral("string");
        dblClickTab.defaultValue = QStringLiteral("expand");
        dblClickTab.scope = configuration::parseScope(QStringLiteral("window"));
        dblClickTab.enumValues = {QStringLiteral("maximize"), QStringLiteral("expand"), QStringLiteral("off")};
        dblClickTab.description = QStringLiteral(
            "双击已固定的编辑器页签时：maximize 最大化编辑器组、expand 扩展组、off 不动作；双击未固定页签始终固定它。");
        node.properties.append(dblClickTab);

        // 对位基准 editorOptions.ts:4916-4934 的 BracketPairColorization。
        IConfigurationPropertySchema bracketColor;
        bracketColor.key = QStringLiteral("editor.bracketPairColorization.enabled");
        bracketColor.type = QStringLiteral("boolean");
        bracketColor.defaultValue = true;
        bracketColor.scope = configuration::parseScope(QStringLiteral("window"));
        bracketColor.description = QStringLiteral("控制是否按嵌套层级为成对的括号着色。");
        node.properties.append(bracketColor);

        IConfigurationPropertySchema bracketIndependent;
        bracketIndependent.key = QStringLiteral("editor.bracketPairColorization.independentColorPoolPerBracketType");
        bracketIndependent.type = QStringLiteral("boolean");
        bracketIndependent.defaultValue = false;
        bracketIndependent.scope = configuration::parseScope(QStringLiteral("window"));
        bracketIndependent.description = QStringLiteral("控制是否为每种括号类型使用独立的颜色池。");
        node.properties.append(bracketIndependent);

        // 对位基准 editorOptions.ts:3265-3334 的 IEditorStickyScrollOptions。
        IConfigurationPropertySchema stickyEnabled;
        stickyEnabled.key = QStringLiteral("editor.stickyScroll.enabled");
        stickyEnabled.type = QStringLiteral("boolean");
        stickyEnabled.defaultValue = true;
        stickyEnabled.scope = configuration::parseScope(QStringLiteral("window"));
        stickyEnabled.description = QStringLiteral("控制是否在编辑器顶部固定显示当前折叠作用域。");
        node.properties.append(stickyEnabled);

        IConfigurationPropertySchema stickyMax;
        stickyMax.key = QStringLiteral("editor.stickyScroll.maxLineCount");
        stickyMax.type = QStringLiteral("number");
        stickyMax.defaultValue = 5;
        stickyMax.scope = configuration::parseScope(QStringLiteral("window"));
        stickyMax.description = QStringLiteral("限制顶部固定的折叠作用域行数（1-20）。");
        node.properties.append(stickyMax);

        // 对位基准 editorOptions.ts:3294 defaultModel，默认 outlineModel。
        // 本仓支持 outlineModel（符号树，默认）与 foldingProviderModel（折叠层级降级）；
        // indentationModel 未实现，如实裁剪（不列入枚举）。
        IConfigurationPropertySchema stickyModel;
        stickyModel.key = QStringLiteral("editor.stickyScroll.defaultModel");
        stickyModel.type = QStringLiteral("string");
        stickyModel.defaultValue = QStringLiteral("outlineModel");
        stickyModel.enumValues = {QStringLiteral("outlineModel"), QStringLiteral("foldingProviderModel")};
        stickyModel.scope = configuration::parseScope(QStringLiteral("window"));
        stickyModel.description = QStringLiteral(
            "控制 sticky scroll 的作用域来源：outlineModel（文档符号，默认）或 foldingProviderModel（折叠层级）。");
        node.properties.append(stickyModel);

        // 对位基准 breadcrumbs.ts:160-238 的 IBreadcrumbsConfig。
        IConfigurationPropertySchema breadcrumbsEnabled;
        breadcrumbsEnabled.key = QStringLiteral("breadcrumbs.enabled");
        breadcrumbsEnabled.type = QStringLiteral("boolean");
        breadcrumbsEnabled.defaultValue = true;
        breadcrumbsEnabled.scope = configuration::parseScope(QStringLiteral("window"));
        breadcrumbsEnabled.description = QStringLiteral("控制是否在编辑器顶部显示文件/符号面包屑。");
        node.properties.append(breadcrumbsEnabled);

        IConfigurationPropertySchema breadcrumbSort;
        breadcrumbSort.key = QStringLiteral("breadcrumbs.symbolSortOrder");
        breadcrumbSort.type = QStringLiteral("string");
        breadcrumbSort.defaultValue = QStringLiteral("position");
        breadcrumbSort.scope = configuration::parseScope(QStringLiteral("window"));
        breadcrumbSort.enumValues = {QStringLiteral("position"), QStringLiteral("name"), QStringLiteral("type")};
        breadcrumbSort.description = QStringLiteral("控制面包屑符号段的排序方式。");
        node.properties.append(breadcrumbSort);

        IConfigurationPropertySchema breadcrumbFilePath;
        breadcrumbFilePath.key = QStringLiteral("breadcrumbs.filePath");
        breadcrumbFilePath.type = QStringLiteral("string");
        breadcrumbFilePath.defaultValue = QStringLiteral("on");
        breadcrumbFilePath.scope = configuration::parseScope(QStringLiteral("window"));
        breadcrumbFilePath.enumValues = {QStringLiteral("on"), QStringLiteral("off"), QStringLiteral("last")};
        breadcrumbFilePath.description = QStringLiteral("控制面包屑是否显示文件路径段。");
        node.properties.append(breadcrumbFilePath);

        IConfigurationPropertySchema breadcrumbSymbolPath;
        breadcrumbSymbolPath.key = QStringLiteral("breadcrumbs.symbolPath");
        breadcrumbSymbolPath.type = QStringLiteral("string");
        breadcrumbSymbolPath.defaultValue = QStringLiteral("on");
        breadcrumbSymbolPath.scope = configuration::parseScope(QStringLiteral("window"));
        breadcrumbSymbolPath.enumValues = {QStringLiteral("on"), QStringLiteral("off"), QStringLiteral("last")};
        breadcrumbSymbolPath.description = QStringLiteral("控制面包屑是否显示符号路径段。");
        node.properties.append(breadcrumbSymbolPath);

        IConfigurationPropertySchema breadcrumbIcons;
        breadcrumbIcons.key = QStringLiteral("breadcrumbs.icons");
        breadcrumbIcons.type = QStringLiteral("boolean");
        breadcrumbIcons.defaultValue = true;
        breadcrumbIcons.scope = configuration::parseScope(QStringLiteral("window"));
        breadcrumbIcons.description = QStringLiteral("控制面包屑各段是否渲染符号图标。");
        node.properties.append(breadcrumbIcons);

        IConfigurationPropertySchema breadcrumbQuickPick;
        breadcrumbQuickPick.key = QStringLiteral("breadcrumbs.useQuickPick");
        breadcrumbQuickPick.type = QStringLiteral("boolean");
        breadcrumbQuickPick.defaultValue = false;
        breadcrumbQuickPick.scope = configuration::parseScope(QStringLiteral("window"));
        breadcrumbQuickPick.description = QStringLiteral("点击面包屑段时改用快速选择面板而非树形选择器。");
        node.properties.append(breadcrumbQuickPick);

        IConfigurationPropertySchema breadcrumbSeparator;
        breadcrumbSeparator.key = QStringLiteral("breadcrumbs.symbolPathSeparator");
        breadcrumbSeparator.type = QStringLiteral("string");
        breadcrumbSeparator.defaultValue = QStringLiteral("/");
        breadcrumbSeparator.scope = configuration::parseScope(QStringLiteral("window"));
        breadcrumbSeparator.description = QStringLiteral("复制面包屑符号路径时使用的分隔符。");
        node.properties.append(breadcrumbSeparator);

        // 对位基准 breadcrumbs.ts:228-384 的 26 项 breadcrumbs.show<Kind>，默认全部开启。
        const QStringList symbolKindConfigs{
            QStringLiteral("showFiles"),       QStringLiteral("showModules"),       QStringLiteral("showNamespaces"),
            QStringLiteral("showPackages"),    QStringLiteral("showClasses"),       QStringLiteral("showMethods"),
            QStringLiteral("showProperties"),  QStringLiteral("showFields"),        QStringLiteral("showConstructors"),
            QStringLiteral("showEnums"),       QStringLiteral("showInterfaces"),    QStringLiteral("showFunctions"),
            QStringLiteral("showVariables"),   QStringLiteral("showConstants"),     QStringLiteral("showStrings"),
            QStringLiteral("showNumbers"),     QStringLiteral("showBooleans"),      QStringLiteral("showArrays"),
            QStringLiteral("showObjects"),     QStringLiteral("showKeys"),          QStringLiteral("showNull"),
            QStringLiteral("showEnumMembers"), QStringLiteral("showStructs"),       QStringLiteral("showEvents"),
            QStringLiteral("showOperators"),   QStringLiteral("showTypeParameters")};
        for (const QString &configName : symbolKindConfigs)
        {
            IConfigurationPropertySchema schema;
            schema.key = QStringLiteral("breadcrumbs.") + configName;
            schema.type = QStringLiteral("boolean");
            schema.defaultValue = true;
            schema.scope = configuration::parseScope(QStringLiteral("window"));
            schema.description = QStringLiteral("控制面包屑与符号选择面板是否显示该类别符号。");
            node.properties.append(schema);
        }

        // showEditorType / showInUntitledFiles：本仓单文件编辑器无多编辑器切换与 untitled 资源，
        // 保留 schema 注册以对位配置面，行为对位为固定不显示下拉。
        IConfigurationPropertySchema showEditorType;
        showEditorType.key = QStringLiteral("breadcrumbs.showEditorType");
        showEditorType.type = QStringLiteral("boolean");
        // 默认值对位基准 breadcrumbs.ts:211（true）；本仓无多编辑器切换，行为仍固定不显示下拉。
        showEditorType.defaultValue = true;
        showEditorType.scope = configuration::parseScope(QStringLiteral("window"));
        showEditorType.description = QStringLiteral("控制是否显示切换打开当前文件的编辑器类型的下拉。");
        node.properties.append(showEditorType);

        IConfigurationPropertySchema showInUntitled;
        showInUntitled.key = QStringLiteral("breadcrumbs.showInUntitledFiles");
        showInUntitled.type = QStringLiteral("boolean");
        showInUntitled.defaultValue = false;
        showInUntitled.scope = configuration::parseScope(QStringLiteral("window"));
        showInUntitled.description = QStringLiteral("控制未保存文件是否显示面包屑。");
        node.properties.append(showInUntitled);

        doc.configurations.append(node);
    }

    // workbench.settings.settingsSearchTocBehavior（对位基准 preferencesContribution.ts:124）：
    // 搜索时 TOC 行为 hide/filter，默认 hide。  SettingsEditorWidget::rebuild 读取。
    {
        IConfigurationNode node;
        node.id = QStringLiteral("settings.search");
        node.title = QStringLiteral("设置搜索");
        node.order = 1;

        IConfigurationPropertySchema tocBehavior;
        tocBehavior.key = QStringLiteral("workbench.settings.settingsSearchTocBehavior");
        tocBehavior.type = QStringLiteral("string");
        tocBehavior.defaultValue = QStringLiteral("hide");
        tocBehavior.scope = configuration::parseScope(QStringLiteral("window"));
        tocBehavior.enumValues = {QStringLiteral("hide"), QStringLiteral("filter")};
        tocBehavior.enumDescriptions = {QStringLiteral("搜索时隐藏目录。"),
                                        QStringLiteral("搜索时只保留含命中设置的目录分类。")};
        tocBehavior.description =
            QStringLiteral("控制搜索时设置页目录的显示行为。在设置页内修改后，下次修改搜索词时生效。");
        node.properties.append(tocBehavior);

        doc.configurations.append(node);
    }

    return doc;
}

namespace {

// 对位基准 preferences.contribution.ts:1519 的 `registerWorkbenchContribution2(PreferencesActionsContribution.ID, PreferencesActionsContribution, BlockStartup)`：
// 进程级注册一次，factory  容器给 accessor，不在这里塞外部实例。
struct SettingsContributionRegistration
{
    SettingsContributionRegistration()
    {
        registerWorkbenchContribution2(
            QString::fromLatin1(kOwner),
            [](const nextpilot::plotscope::instantiation::ServicesAccessor &a) {
                return std::make_unique<PreferencesActionsContribution>(a).release();
            },
            WorkbenchPhase::BlockStartup);
    }
};
const SettingsContributionRegistration g_settingsContributionRegistration;

} // namespace

PreferencesActionsContribution::PreferencesActionsContribution(const instantiation::ServicesAccessor &accessor)
    : m_configuration(accessor.get(Extensions::ConfigSpecs))
{
    // 对位基准：ctor 经 ServicesAccessor 取依赖并完成装配（原 initialize 逻辑并入构造）。
    auto *declarations = &viewsRegistry();
    auto *editorResolver = accessor.get(Extensions::EditorResolverService);
    if (!declarations || !editorResolver)
    {
        qWarning() << "[PreferencesActionsContribution] 壳服务缺失，设置入口不可用";
        return;
    }

    if (!m_configuration)
    {
        qWarning() << "[PreferencesActionsContribution] 配置声明服务缺失，设置页不可用";
        return;
    }

    const QString owner = QString::fromLatin1(kOwner);
    // 声明先于 provider：registerEditor 要求 viewType 已声明；两块先校验再写，失败即早退。
    const IExtensionContributions doc = settingsContributes();
    if (!declarations->validate(doc, owner) || !editorResolver->validate(doc, owner))
    {
        qWarning() << "[PreferencesActionsContribution] 设置声明未登记（全局 id 冲突）";
        return;
    }
    declarations->declare(doc, owner);
    editorResolver->declare(doc, owner);
    // 设置属性归 ConfigSpecs：files.associations 经它进设置页并可被 ILanguageService 读取。
    m_configuration->declare(owner, doc.configurations);
    m_declarations = declarations;
    m_editorResolver = editorResolver;

    // 设置页走 EditorPane 注册面（对位基准 registerEditorPane(EditorPaneDescriptor.create(...))），
    // 不再 registerEditor 到 CustomTextEditorProvider 表——两张表分开（editorPaneIdentity 验收点）。
    m_provider = std::make_unique<SettingsEditor2>(*m_configuration);
    SettingsEditor2 *pane = static_cast<SettingsEditor2 *>(m_provider.get());
    auto descriptor = workbench::EditorPaneDescriptor::create(
        SettingsEditor2::viewType(), QStringLiteral("设置"),
        [pane](QWidget *parent, const workbench::IResourceEditorInput &ref, const workbench::EditorInputPtr &input) {
            return pane->createEditor(ref, parent, input);
        });
    // 对位基准 registerEditorPane(descriptor, [new SyncDescriptor(SettingsEditor2Input)])：
    // 第二参是**输入 typeId 列表**（非 pane viewType），供 editorService 按 typed input 反查 pane。
    m_providerRegistration =
        workbench::EditorPaneRegistry::instance().registerEditorPane(descriptor, {SettingsEditor2Input::ID()});
    if (!m_providerRegistration)
    {
        // 注册失败不能留下已 declare 的半套状态；回滚声明后不再注册命令。
        m_declarations->undeclare(owner);
        m_editorResolver->undeclare(owner);
        m_configuration->undeclare(owner);
        m_provider.reset();
        m_declarations = nullptr;
        m_editorResolver = nullptr;
        qWarning() << "[PreferencesActionsContribution] 设置 EditorPane 注册失败，已回滚声明";
        return;
    }

    // 显示元数据  registerWorkbenchActions 在 build 前统一声明；这里只注册 handler。

    // 对位基准设置命令族：openSettings/openSettings2/openSettingsJson/openApplicationSettingsJson/
    // openGlobalSettings/openWorkspaceSettings/openWorkspaceSettingsFile/openRawDefaultSettings 全部
    // 显式贡献到 MenuId.CommandPalette（基准 preferences.contribution.ts:260-406）。
    // 豁免：remote/folder/accessibility/natural-language/sync 本产品无承载，不注册。
    const QStringList settingCommands = {
        SettingsCommands::openSettings(),
        SettingsCommands::openSettings2(),
        SettingsCommands::openSettingsJson(),
        SettingsCommands::openApplicationSettingsJson(),
        SettingsCommands::openGlobalSettings(),
        SettingsCommands::openWorkspaceSettings(),
        SettingsCommands::openWorkspaceSettingsFile(),
        SettingsCommands::openRawDefaultSettings(),
    };
    for (const QString &cmd : settingCommands)
        (void)menuRegistry().appendMenuItem(
            MenuId::commandPalette(),
            RibbonMenuItem(cmd, QString(), QString(), QVariant(), 0, QString::fromLatin1(kOwner)));

    // 命令元数据在 Starting 就挂好（命令面板 build 时可见）；editorService   Workbench::build
    // 才注册。对位 VSCode `ICommandHandler`：handler 首参是 ServicesAccessor，执行时现取服务，
    // 不捕获构造期的 InstantiationService 引用（消除悬空）。
    auto makeHandler = [](const QString &cmd) {
        return [cmd](const instantiation::ServicesAccessor &accessor, const QVariantMap &args) -> QVariant {
            auto *editors = accessor.get(Extensions::EditorService);
            if (!editors)
                throw std::runtime_error("IEditorService unavailable");

            // 基准 raw default：打开只读默认值快照。本仓以 schema 的 defaultValue 生成临时 JSON 文件，
            // 走 file: 编辑器打开（真实数据，非写死的假快照）。
            if (settingsCommandIsRawDefault(cmd))
            {
                const QString path = writeRawDefaultSettingsSnapshot(accessor);
                if (path.isEmpty())
                    throw std::runtime_error("raw default settings snapshot failed");
                IResourceEditorInput ref{path, QStringLiteral("application/json"), QStringLiteral("默认设置 (JSON)")};
                const QString vt = editors->editorViewTypeFor(ref);
                if (vt.isEmpty() || !editors->openEditor(vt, ref))
                    throw std::runtime_error("raw default settings editor could not open");
                return QVariant(true);
            }

            // 基准 jsonEditor:true：打开真正的 settings.json（可编辑、可保存）。
            // 形态差异如实登记：本仓配置为单一落盘文件（键带 app/ ws/ 分层前缀），user/application/
            // workspace 三 target 共用该文件——故 openSettingsJson/openApplicationSettingsJson/
            // openWorkspaceSettingsFile 打开同一真实文件；不伪造多份不存在的 settings.json。
            if (settingsCommandOpensJson(cmd))
            {
                auto *cfgSvc = accessor.get(Extensions::ConfigurationService);
                if (!cfgSvc || cfgSvc->filePath().isEmpty())
                    throw std::runtime_error("settings.json path unavailable (in-memory configuration)");
                const QString path = cfgSvc->filePath();
                IResourceEditorInput ref{path, QStringLiteral("application/json"), QStringLiteral("settings.json")};
                const QString vt = editors->editorViewTypeFor(ref);
                if (vt.isEmpty() || !editors->openEditor(vt, ref))
                    throw std::runtime_error("settings.json editor could not open");
                // 保存后 reload   EditorProvider 在 editor 层接线（见 provider.cpp）：
                // 打开的路径等于配置 filePath 时注入 savedCallback → reload → 设置页 refresh。
                return QVariant(true);
            }

            // UI 命令（openSettings/openSettings2/openGlobalSettings/openWorkspaceSettings）：
            // 对位基准 preferencesService.openSettings2()：构造独立 SettingsEditor2Input（typed input）
            // 经 IEditorService.openEditor(input) 打开，再按命令设定写入层（openUser/WorkspaceSettings target）。
            // 不再用裸 IResourceEditorInput + viewType 直开（那是被纠正的旧形态差异）。
            // 对位基准 constructor(@IPreferencesService) → createSettings2EditorModel()：
            // 拿设置配置服务（IConfigurationService）构造 typed input，构造即建真实 model。
            auto *configSpecs = accessor.get(Extensions::ConfigSpecs);
            if (!configSpecs)
                throw std::runtime_error("settings configuration service unavailable");
            auto input = std::make_shared<SettingsEditor2Input>(*configSpecs);
            QWidget *page = editors->openEditor(input);
            if (!page)
                throw std::runtime_error("settings editor could not open");
            auto *settingsWidget = qobject_cast<SettingsEditorWidget *>(page);
            if (!settingsWidget)
                throw std::runtime_error("settings editor widget mismatch");
            settingsWidget->setSettingsTarget(settingsCommandTarget(cmd));

            const QString section = args.value(QStringLiteral("section")).toString();
            if (!section.isEmpty() && !settingsWidget->focusSection(section))
                throw std::runtime_error("settings section focus failed");
            return QVariant(true);
        }; // 内层 ICommandHandler
    }; // makeHandler

    for (const QString &cmd : settingCommands)
    {
        auto reg = nextpilot::plotscope::commands::commandsRegistry().registerCommand(cmd, makeHandler(cmd));
        if (!reg)
            qWarning() << "[PreferencesActionsContribution] 命令注册失败:" << cmd;
        else
            m_commandRegistrations.push_back(std::move(reg));
    }
}

void PreferencesActionsContribution::dispose()
{
    // registerCommand 返回 disposable：dispose 即撤销本次注册（基准 1:1 撤销机制）。
    for (auto &reg : m_commandRegistrations)
    {
        if (reg)
            reg->dispose();
    }
    m_commandRegistrations.clear();

    // 显式 dispose() 从 registry 撤销借用引用，再 reset + 销毁 provider，避免裸指针悬空。
    if (m_providerRegistration)
        m_providerRegistration->dispose();
    m_providerRegistration.reset();
    m_provider.reset();
    if (m_declarations)
        m_declarations->undeclare(QString::fromLatin1(kOwner));
    if (m_editorResolver)
        m_editorResolver->undeclare(QString::fromLatin1(kOwner));
    if (m_configuration)
        m_configuration->undeclare(QString::fromLatin1(kOwner));
    m_declarations = nullptr;
    m_editorResolver = nullptr;
}

} // namespace nextpilot::plotscope::workbench::settings
