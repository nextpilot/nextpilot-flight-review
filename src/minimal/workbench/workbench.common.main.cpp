#include "workbench/services/extensions/common/extensions.h"
#include "workbench/browser/workbench.h"
#include "workbench/browser/workbench.contribution.h"
#include "workbench/browser/parts/views/viewsViewlet.h"
#include "workbench/services/extensions/common/extensionDescriptionRegistry.h"
#include "workbench/contrib/files/browser/explorerFileContrib.h"
#include "workbench/contrib/preferences/browser/preferences.contribution.h"

#include <QDebug>
#include "workbench.common.main.h"

#include "platform/instantiation/common/extensions.h"
#include "platform/instantiation/common/instantiationService.h"
#include "platform/commands/common/commands.h"

#include "platform/configuration/common/configuration.h"
#include "workbench/services/commands/common/commandService.h"
#include "platform/commands/common/commands.h"
#include "platform/dialogs/common/dialogs.h"
#include "workbench/services/dialogs/common/dialogService.h"
#include "workbench/services/dialogs/browser/fileDialogService.h"
#include "platform/environment/common/environment.h"
#include "platform/log/common/logService.h"
#include "platform/files/common/files.h"
#include "platform/files/common/fileService.h"
// 对位基准 registerSingleton(IClipboardService, ClipboardService)（clipboardService.ts）：
// 编辑区 Cut/Copy/Paste 命令经此契约取剪贴板，不直接摸 QApplication::clipboard。
#include "platform/clipboard/browser/clipboardService.h"
#include "platform/uriIdentity/common/uriIdentity.h"
#include "workbench/services/textmodelResolver/common/textModelResolverService.h"
#include "editor/common/services/languageService.h"
#include "workbench/services/output/common/output.h"
// OutputService 实现类按基准归位 contrib/output/browser/outputServices.ts。
#include "workbench/contrib/output/browser/outputServices.h"
#include "platform/notification/common/notification.h"
#include "workbench/services/notification/common/notificationService.h"
// VSCode platform/accessibility：IAccessibilityService 注册（供 accessibilityStatus 状态栏项取用）。
#include "platform/accessibility/common/accessibility.h"
#include "platform/accessibility/browser/accessibilityService.h"
// QuickInputService 装配（overlay 宿主 + createQuickPick 委托）。
#include "platform/quickinput/browser/quickInputController.h"
#include "platform/quickinput/browser/quickInputService.h"
// MenuService / ContextMenuService 的 DI 单例注册。
#include "platform/contextview/browser/contextMenuService.h"
#include "platform/contextkey/browser/contextKeyService.h" // ContextMenuService 注入的 contextKeyService
#include "platform/progress/common/progress.h"
#include "workbench/services/lifecycle/common/lifecycle.h"
#include "platform/storage/common/storage.h"
#include "platform/storage/node/storageService.h"
#include "platform/telemetry/common/telemetry.h"
#include "platform/telemetry/common/telemetryUtils.h"
#include "platform/workspace/common/workspace.h"
#include "workbench/services/configuration/browser/configurationService.h"
#include "platform/actions/common/actions.h"
#include "platform/actions/common/menuService.h" // actions::MenuService（基准 home）
#include "workbench/common/views.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "workbench/common/contributions.h"
#include "platform/configuration/common/configurationService.h"
#include "workbench/services/extensions/browser/extensionService.h"
#include "workbench/browser/parts/statusbar/statusbarPart.h"
#include "workbench/services/themes/browser/workbenchThemeService.h"

#include <QString>

namespace nextpilot::plotscope::workbench {

// 依赖注入照基准：工厂拿容器 accessor 取依赖，不再由组合根 new 好再传引用。
void registerWorkbenchServices()
{
    using instantiation::registerSingleton;
    using instantiation::ServicesAccessor;
    using instantiation::SyncDescriptor;

    registerSingleton(
        Extensions::StorageService, SyncDescriptor<storage::IStorageService>([](const ServicesAccessor &a) {
            const auto *env = a.get(Extensions::EnvironmentService);
            const QString dir = env ? env->userDataDir() : QString();
            // 对位基准默认装配：默认 profile（User/globalStorage/）+ 空窗口工作区
            // （workspace.ts:156 的 empty-window）。打开文件夹时按 node/workspaces.ts 的
            // md5 规则换 workspace.id，不改 StorageService。
            storage::IUserDataProfile profile;
            profile.id = QString::fromLatin1(storage::DEFAULT_PROFILE_ID);
            profile.globalStorageHome = dir.isEmpty() ? QString() : dir + QStringLiteral("/User/globalStorage/");
            storage::IAnyWorkspaceIdentifier workspace;
            workspace.id = QString::fromLatin1(storage::EMPTY_WINDOW_WORKSPACE_ID);
            return new storage::StorageService(dir, profile, workspace);
        }));

    registerSingleton(
        Extensions::ConfigurationService,
        SyncDescriptor<nextpilot::plotscope::configuration::ConfigurationService>([](const ServicesAccessor &a) {
            const auto *env = a.get(Extensions::EnvironmentService);
            const QString dir = env ? env->userDataDir() : QString();
            return new nextpilot::plotscope::configuration::ConfigurationService(
                dir.isEmpty() ? QString() : dir + QStringLiteral("/settings.json"));
        }));

    registerSingleton(clipboard::Extensions::ClipboardService,
                      SyncDescriptor<clipboard::IClipboardService>(
                          [](const ServicesAccessor &) { return new clipboard::BrowserClipboardService(); }));

    registerSingleton(Extensions::NotificationService,
                      SyncDescriptor<notification::INotificationService>(
                          [](const ServicesAccessor &) { return new notification::NotificationService(); }));

    // 对位基准 `registerSingleton(IAccessibilityService, AccessibilityService)`（accessibilityService.ts）：
    // 配置驱动四开关（editor.accessibilitySupport / workbench.reduceMotion /
    // workbench.reduceTransparency / accessibility.underlineLinks），供 accessibilityStatus 取用。
    registerSingleton(Extensions::AccessibilityService,
                      SyncDescriptor<accessibility::IAccessibilityService>([](const ServicesAccessor &a) {
                          // 取 ConfigSpecs（settings::ConfigurationService，实现 workbench::IConfigurationService），
                          // 而非 ConfigurationService（platform 磁盘服务，不实现该接口）。
                          return new accessibility::AccessibilityService(a.get(Extensions::ConfigSpecs));
                      }));

    // 对位基准 `registerSingleton(IQuickInputService, QuickInputService)`（quickInputService.ts）：
    // QuickInputService 内部 createController() 造 QuickInputController（overlay 为独立 Qt::Tool
    // 窗口，无需父窗），createQuickPick/pick 委托 controller——service 只做薄委托。
    registerSingleton(
        nextpilot::plotscope::quickinput::Extensions::QuickInputService,
        SyncDescriptor<nextpilot::plotscope::quickinput::IQuickInputService>([](const ServicesAccessor &) {
            auto *controller = new nextpilot::plotscope::quickinput::QuickInputController();
            return new nextpilot::plotscope::quickinput::QuickInputService(controller);
        }));

    // 对位基准 registerSingleton(IMenuService, MenuService) / (IContextMenuService, ContextMenuService)。
    // 类型取 actions 子命名空间（对位 platform/actions 模块，与 extensions 侧 IMenu 隔离）。
    registerSingleton(Extensions::MenuService, SyncDescriptor<actions::IMenuService>([](const ServicesAccessor &) {
                          return new actions::MenuService();
                      }));
    // ContextMenuService 构造注入 menu / contextKey / command 三服务（对位 contextMenuService.ts:39）。
    registerSingleton(Extensions::ContextMenuService,
                      SyncDescriptor<IContextMenuService>([](const ServicesAccessor &a) {
                          return new ContextMenuService(a.get(Extensions::MenuService), &commands::contextKeyService(),
                                                        a.get(Extensions::CommandService));
                      }));

    // 对位基准 `registerSingleton(IFileService, FileService)`（fileService.ts）：
    // platform 级服务，实现与注册都归 minimal——contrib 只有使用权，不得自注册。
    // 全限定命名空间：workbench::files（contrib/files/browser）会遮蔽 platform 的 files。
    registerSingleton(nextpilot::plotscope::files::kFileService,
                      SyncDescriptor<nextpilot::plotscope::files::IFileService>([](const ServicesAccessor &) {
                          return std::make_unique<nextpilot::plotscope::files::FileService>().release();
                      }));

    // 对位基准 `registerSingleton(IUriIdentityService, UriIdentityService)`（uriIdentityService.ts）。
    registerSingleton(
        nextpilot::plotscope::uriIdentity::kUriIdentityService,
        SyncDescriptor<nextpilot::plotscope::uriIdentity::IUriIdentityService>([](const ServicesAccessor &accessor) {
            return std::make_unique<nextpilot::plotscope::uriIdentity::UriIdentityService>(
                       accessor.get(nextpilot::plotscope::files::kFileService))
                .release();
        }));

    registerSingleton(Extensions::DialogService, SyncDescriptor<dialogs::IDialogService>([](const ServicesAccessor &) {
                          return new dialogs::DialogService();
                      }));

    // 文件/文件夹选择对话框；原生弹窗由 Workbench 注入，headless 走安全默认。
    registerSingleton(Extensions::FileDialogService,
                      SyncDescriptor<dialogs::IFileDialogService>(
                          [](const ServicesAccessor &) { return new dialogs::FileDialogService(); }));

    // 对位基准 `registerSingleton(ITextModelService, TextModelResolverService, Delayed)`
    // （textModelResolverService.ts:275）：通用 resolver 归 minimal；领域 contrib 只经
    // registerTextModelContentProvider(scheme, provider) 贡献内容来源，不自注册本服务。
    registerSingleton(nextpilot::plotscope::editor::kTextModelService,
                      SyncDescriptor<nextpilot::plotscope::editor::ITextModelService>(
                          [](const ServicesAccessor &a) {
                              return new nextpilot::plotscope::editor::TextModelResolverService(
                                  a.get(nextpilot::plotscope::files::kFileService),
                                  a.get(nextpilot::plotscope::uriIdentity::kUriIdentityService));
                          },
                          true));

    registerSingleton(Extensions::TelemetryService,
                      SyncDescriptor<telemetry::ITelemetryService>(
                          [](const ServicesAccessor &) { return new telemetry::NullTelemetryServiceShape(); }));

    // 对位基准 `registerSingleton(IProgressService, ProgressService)`（progress.ts）：
    // 进度服务作为 platform DI 服务注册，data.load 经 accessor.get(kProgressService) 取用。
    registerSingleton(instantiation::kProgressService,
                      SyncDescriptor<progress::IProgressService>(
                          [](const ServicesAccessor &) { return new progress::ProgressService(); }));

    // 对位基准 `registerSingleton(ILifecycleService, LifecycleService)`（lifecycleService.ts）：
    // 关闭生命周期服务；workbench closeEvent 经它触发 onWillShutdown（落盘订阅者）。
    registerSingleton(instantiation::kLifecycleService, SyncDescriptor<ILifecycleService>([](const ServicesAccessor &) {
                          return new LifecycleService();
                      }));

    // 视图注册三块各自独立登记（对位基准三个独立 registry/service，无聚合 facade）：
    //   ViewsRegistry        → 进程级单例 viewsRegistry()（`Registry.as<IViewsRegistry>`，不进 DI）
    //   ViewProviderService → IWebviewViewService / ITreeViewService 的 provider 面
    //   EditorResolverService→ editorResolverService
    // MenuRegistry / ViewsRegistry / WorkbenchContributionsRegistry 均为模块级/进程级单例，
    // 直接经访问器取用，不进 DI 容器（对位 VSCode `export const MenuRegistry` / `Registry.as`
    // / `WorkbenchContributionsRegistry.INSTANCE`）。
    registerSingleton(
        Extensions::ViewProviderService,
        SyncDescriptor<ViewProviderService>([](const ServicesAccessor &) { return new ViewProviderService(); }));
    registerSingleton(
        Extensions::EditorResolverService,
        SyncDescriptor<EditorResolverService>([](const ServicesAccessor &) { return new EditorResolverService(); }));

    // 对位基准 `registerSingleton(ILanguageService, WorkbenchLanguageService, InstantiationType.Eager)`
    // （languageService.ts:34）：语言注册 + 路径/首行 → languageId + files.associations 覆盖。
    registerSingleton(Extensions::LanguageService, SyncDescriptor<LanguageService>([](const ServicesAccessor &a) {
                          return new LanguageService(a.get(Extensions::ConfigSpecs));
                      }));

    registerSingleton(Extensions::LogService,
                      SyncDescriptor<log::LogService>([](const ServicesAccessor &) { return new log::LogService(); }));

    // 对位基准 workbench.common.main.ts 注册 IOutputService；默认 main 通道承载全局消息流。
    registerSingleton(Extensions::OutputService, SyncDescriptor<IOutputService>([](const ServicesAccessor &) {
                          auto *service = new OutputService();
                          IOutputChannelDescriptor main;
                          main.id = QStringLiteral("main");
                          main.label = QStringLiteral("输出");
                          service->registry().registerChannel(main);
                          // 基准：输出面板存在时默认展示 main 通道（对位 OutputService 构造后
                          // 首个 descriptor 注册即 showChannel）。
                          service->showChannel(main.id);
                          return service;
                      }));

    registerSingleton(Extensions::CommandService,
                      SyncDescriptor<commands::ICommandService>([](const ServicesAccessor &accessor) {
                          auto *service = new commands::CommandService(commands::commandsRegistry());
                          // registerAction2 的命令 handler 首参需要 ServicesAccessor（对位 VSCode
                          // 命令执行时从 InstantiationService 现取）。捕获 accessor 的 lookup 闭包：
                          // 它绑定同一份 ServiceCollection，后续注册的服务也能查到。
                          service->setAccessorProvider([accessor]() { return accessor; });
                          return service;
                      }));

    registerSingleton(Extensions::StatusbarSpecs,
                      SyncDescriptor<nextpilot::plotscope::statusbar::StatusbarService>([](const ServicesAccessor &) {
                          return new nextpilot::plotscope::statusbar::StatusbarService();
                      }));

    registerSingleton(Extensions::ThemeManager, SyncDescriptor<WorkbenchThemeService>([](const ServicesAccessor &a) {
                          return new WorkbenchThemeService(*a.get(Extensions::ConfigurationService), nullptr);
                      }));

    registerSingleton(Extensions::ConfigSpecs,
                      SyncDescriptor<settings::ConfigurationService>([](const ServicesAccessor &a) {
                          return new settings::ConfigurationService(*a.get(Extensions::ConfigurationService));
                      }));

    registerSingleton(Extensions::ExtensionService, SyncDescriptor<IExtensionService>([](const ServicesAccessor &a) {
                          return new ExtensionService(static_cast<instantiation::InstantiationService &>(
                              *a.get(instantiation::kInstantiationServiceId)));
                      }));

    registerSingleton(Extensions::WorkspaceService,
                      SyncDescriptor<workspace::IWorkspaceContextService>(
                          [](const ServicesAccessor &) { return new workspace::WorkspaceService(); }));
}

} // namespace nextpilot::plotscope::workbench

// 标准内置装配清单（从 BuiltinExtensions.cpp 并入；对位 VSCode workbench.common.main.ts）。
namespace nextpilot::plotscope::workbench {
void registerStandardBuiltinExtensions(Workbench &workbench)
{
    IExtensionDescription shellDescription;
    IExtensionContributions shellDoc = shellContributes();
    shellDoc.owner = QStringLiteral("core.workbench.shell");
    shellDescription.identifier = shellDoc.owner;
    shellDescription.name = QStringLiteral("Workbench Shell");
    shellDescription.activationEvents = {QStringLiteral("onStartupFinished")};
    shellDescription.contributes = shellDoc;
    if (!workbench.registerBuiltinExtension(shellDescription, {}))
        qWarning() << "[workbench.common.main] 壳扩展登记失败";

    IExtensionDescription builtinViewsDescription;
    builtinViewsDescription.identifier = QStringLiteral("core.workbench");
    builtinViewsDescription.name = QStringLiteral("Workbench Builtin Views");
    builtinViewsDescription.activationEvents = {QStringLiteral("onStartupFinished")};
    builtinViewsDescription.contributes = builtinWorkbenchViewContributes();
    if (!workbench.registerBuiltinExtension(builtinViewsDescription, {}))
        qWarning() << "[workbench.common.main] 内置视图扩展登记失败";
}
} // namespace nextpilot::plotscope::workbench
