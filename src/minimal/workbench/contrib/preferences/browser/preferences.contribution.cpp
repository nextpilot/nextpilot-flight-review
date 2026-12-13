#include "platform/configuration/common/configurationService.h"
#include "workbench/services/editor/common/editorService.h"
#include "workbench/contrib/preferences/browser/preferences.contribution.h"

#include "platform/configuration/common/configurationService.h"
#include "workbench/contrib/preferences/browser/settingsEditor2.h"
#include "workbench/contrib/preferences/browser/settingsWidgets.h"
#include "base/common/errors.h"
#include "workbench/common/contributions.h"
#include "workbench/services/lifecycle/common/lifecycle.h"
#include "workbench/common/views.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "platform/commands/common/commands.h"
#include "platform/actions/common/actions.h"

#include <QDebug>

namespace nextpilot::plotscope::workbench::settings {

using nextpilot::plotscope::commands::ICommandService;
using nextpilot::plotscope::instantiation::InstantiationService;

namespace {

constexpr const char *kOwner = "core.settings";
constexpr const char *kOpenSettingsCommand = "workbench.action.openSettings";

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
    editor.priority = EditorPriority::Builtin;
    ContributedEditorSelector selector;
    selector.scheme = QStringLiteral("settings");
    editor.selector.append(selector);
    doc.customEditors.append(editor);

    // files.associations：文件 glob → 语言 id 的用户关联（对位基准
    // files.contribution.ts:205-211 的 FILES_ASSOCIATIONS_CONFIG）。
    // 与 workbench.editorAssociations 同层声明，由 ILanguageService.updateMime() 消费：
    // 显式关联优先于 contributes.languages 的后缀声明（语言判定第一级）。
    {
        IConfigurationPropertySchema schema;
        schema.key = QStringLiteral("files.associations");
        schema.type = QStringLiteral("object");
        schema.scope = QStringLiteral("resource");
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
    // 消费方为 workbench 的 AutoSaveController（F13），经 IConfigurationService 实时读取。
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
        autoSave.scope = QStringLiteral("resource");
        autoSave.description = QStringLiteral("控制有未保存更改的编辑器如何自动保存。");
        node.properties.append(autoSave);

        IConfigurationPropertySchema delay;
        delay.key = QStringLiteral("files.autoSaveDelay");
        delay.type = QStringLiteral("number");
        delay.defaultValue = 1000;
        delay.scope = QStringLiteral("resource");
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
        enabled.scope = QStringLiteral("window");
        enabled.description = QStringLiteral("控制是否渲染编辑器右侧的小地图。");
        node.properties.append(enabled);

        IConfigurationPropertySchema renderChars;
        renderChars.key = QStringLiteral("editor.minimap.renderCharacters");
        renderChars.type = QStringLiteral("boolean");
        renderChars.defaultValue = true;
        renderChars.scope = QStringLiteral("window");
        renderChars.description = QStringLiteral("在小地图中渲染实际文字，而非纯色块。");
        node.properties.append(renderChars);

        IConfigurationPropertySchema slider;
        slider.key = QStringLiteral("editor.minimap.showSlider");
        slider.type = QStringLiteral("string");
        slider.defaultValue = QStringLiteral("mouseover");
        slider.scope = QStringLiteral("window");
        slider.enumValues = {QStringLiteral("always"), QStringLiteral("mouseover")};
        slider.description = QStringLiteral("控制小地图视口框的显示时机。");
        node.properties.append(slider);

        // 对位基准 IEditorMinimapOptions.size：'proportional' | 'fill' | 'fit'（默认 proportional）。
        IConfigurationPropertySchema size;
        size.key = QStringLiteral("editor.minimap.size");
        size.type = QStringLiteral("string");
        size.defaultValue = QStringLiteral("proportional");
        size.scope = QStringLiteral("window");
        size.enumValues = {QStringLiteral("proportional"), QStringLiteral("fill"), QStringLiteral("fit")};
        size.description = QStringLiteral("小地图的缩放方式：proportional 固定行高、fill 填满、fit 适配。");
        node.properties.append(size);

        IConfigurationPropertySchema maxColumn;
        maxColumn.key = QStringLiteral("editor.minimap.maxColumn");
        maxColumn.type = QStringLiteral("number");
        maxColumn.defaultValue = 120;
        maxColumn.scope = QStringLiteral("window");
        maxColumn.description = QStringLiteral("限制小地图每行渲染的列数（默认 120）。");
        node.properties.append(maxColumn);

        doc.configurations.append(node);
    }

    return doc;
}

namespace {

// 对位基准 preferences.contribution.ts:1519 的 `registerWorkbenchContribution2(PreferencesActionsContribution.ID, PreferencesActionsContribution, BlockStartup)`：
// 进程级注册一次，factory 由容器给 accessor，不在这里塞外部实例。
struct SettingsContributionRegistration
{
    SettingsContributionRegistration()
    {
        registerWorkbenchContribution2(
            QString::fromLatin1(kOwner),
            [](const nextpilot::plotscope::instantiation::ServicesAccessor &a) {
                return new PreferencesActionsContribution(a);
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

    m_provider = std::make_unique<SettingsEditor2>(*m_configuration);
    m_providerRegistration = m_editorResolver->registerEditor(SettingsEditor2::viewType(), m_provider.get(), owner);
    if (!m_providerRegistration)
    {
        // provider 失败不能留下已 declare 的半套状态；回滚声明后不再注册命令。
        m_declarations->undeclare(owner);
        m_editorResolver->undeclare(owner);
        m_configuration->undeclare(owner);
        m_provider.reset();
        m_declarations = nullptr;
        m_editorResolver = nullptr;
        qWarning() << "[PreferencesActionsContribution] 设置 provider 注册失败，已回滚声明";
        return;
    }

    // 显示元数据由 registerWorkbenchActions 在 build 前统一声明；这里只注册 handler。

    // 对位基准 openSettings 是 Action2 f1：显式贡献到 MenuId.CommandPalette，
    // 命令面板按贡献点收集（不再全量遍历命令注册表）。
    (void)menuRegistry().appendMenuItem(MenuId::commandPalette(),
                                        RibbonMenuItem(QString::fromLatin1(kOpenSettingsCommand), QString(), QString(),
                                                       QVariant(), 0, QString::fromLatin1(kOwner)));

    // 命令元数据在 Starting 就挂好（命令面板 build 时可见）；editorService 由 Workbench::build
    // 才注册。对位 VSCode `ICommandHandler`：handler 首参是 ServicesAccessor，执行时现取服务，
    // 不捕获构造期的 InstantiationService 引用（消除悬空）。
    m_commandRegistration = nextpilot::plotscope::commands::commandsRegistry().registerCommand(
        QString::fromLatin1(kOpenSettingsCommand),
        [](const instantiation::ServicesAccessor &accessor, const QVariantMap &args) {
            auto *editors = accessor.get(Extensions::EditorService);
            if (!editors)
                throw std::runtime_error("IEditorService unavailable");
            IResourceEditorInput ref{QStringLiteral("settings:"), QStringLiteral("application/json"),
                                     QStringLiteral("设置")};
            QWidget *page = editors->openEditor(SettingsEditor2::viewType(), ref);
            if (!page)
                throw std::runtime_error("settings editor could not open");

            const QString section = args.value(QStringLiteral("section")).toString();
            if (!section.isEmpty())
            {
                auto *settings = qobject_cast<SettingsEditorWidget *>(page);
                if (!settings || !settings->focusSection(section))
                    throw std::runtime_error("settings section focus failed");
            }
            return QVariant(true);
        });
    if (!m_commandRegistration)
        qWarning() << "[PreferencesActionsContribution] 命令注册失败: workbench.action.openSettings";
}

void PreferencesActionsContribution::dispose()
{
    // registerCommand 返回 disposable：dispose 即撤销本次注册（基准 1:1 撤销机制）。
    if (m_commandRegistration)
        m_commandRegistration->dispose();
    m_commandRegistration.reset();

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
