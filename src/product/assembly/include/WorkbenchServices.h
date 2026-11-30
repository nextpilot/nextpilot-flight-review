#pragma once

// 装配层组合：持有 InstantiationService，构造各 adapter，注册工作台需要的 VSCode 服务面。
// 组合根（App）拥有本对象；模块经服务容器按 VSCode 名字取服务。
//
// 核心服务：vscode.workspace / vscode.window / vscode.commands；其余 readback 服务按工作台需要注册。
// 5 个 access 是 IWorkspace 成员，不单独注册（§1.3）。

#include "InstantiationService.h"
#include "WorkbenchAdapters.h"
#include "ExtensionService.h" // ContributionsInstaller（裁定 52442006 Step 3）
#include "base/common/lifecycle/IDisposable.h"
#include "NullWindow.h"

#include <QPointer>
#include <memory>

namespace nextpilot::plotscope::assembly {
namespace inst = nextpilot::plotscope::instantiation;
namespace wb = nextpilot::plotscope::workbench;
namespace commands = nextpilot::plotscope::commands;
namespace registry = nextpilot::plotscope::workbench;

// 工作台内置命令执行体：VSCode registerCommand 的普通 Handler（不再实现意图处理基类）。
// 认领 workbench.* 保留前缀的内置命令（§3.0.9 内置命令最小集，本笔交付 openSettings）。
class WorkbenchCommandHandler final : public QObject
{
public:
    explicit WorkbenchCommandHandler(nextpilot::plotscope::instantiation::InstantiationService &services,
                                     QObject *parent = nullptr);

    // 注册为 workbench.action.openSettings 的命令 Handler。
    foundation::Result<QVariant> openSettings(const QVariantMap &args);

    // 命令执行后创建的编辑器页（e2e 断言"页签能回答 ResourceRef"用）。
    QWidget *lastOpenedEditor() const { return m_lastOpened.data(); }
    // 最近一次 openSettings 的分组聚焦诊断（section 参数映射结果，空 = 未传 section）。
    const QString &sectionFocusDiagnostic() const { return m_sectionFocusDiagnostic; }

private:
    nextpilot::plotscope::instantiation::InstantiationService &m_services;
    QPointer<QWidget> m_lastOpened;
    QString m_sectionFocusDiagnostic;
};

// 一次性把整套服务装配好：构造 adapter → registerSingleton → 暴露 services 给宿主。
class WorkbenchServices : public QObject
{
    Q_OBJECT
public:
    // 只收被引用的注册表/服务本体（全部由组合根 App 持有），不引入中间宿主对象。
    WorkbenchServices(nextpilot::plotscope::context::AppContext &appCtx,
                      nextpilot::plotscope::intent::JobRecorder &recorder, commands::CommandService &commands,
                      nextpilot::plotscope::context::IngestPipeline &ingest, QObject *parent = nullptr);

    inst::InstantiationService &services() { return m_services; }

    // 模块声明灌回入口：扩展激活收集 contributes 后调它——工作台不再灌回。
    ContributionsInstaller *contributionsInstaller() { return &m_contribInstaller; }

    // VSCode MenuRegistry 的读取入口（RibbonPart 等按 MenuId 取条目）。
    workbench::MenuRegistry &menuRegistry() { return m_menuRegistry; }

private:
    inst::InstantiationService m_services;

    DatasetAccessAdapter m_datasetAccess;
    SourceAccessAdapter m_sourceAccess;
    IngestAdapter m_ingestAccess;
    RecorderAdapter m_recorderAccess;
    PlaybackAdapter m_playbackAccess;
    WorkspaceAdapter m_workspace;
    commands::CommandService &m_commands;
    ScriptCapabilitiesAdapter m_scriptCaps;
    // 主题 token 读回：工作台经 IThemeTokensService 只读，不直连 ExtensionRegistry。
    ThemeTokensServiceAdapter m_themeTokensService;
    // 视图注册表（Step 5）：模块 contributes.views 与扩展包 manifest 汇同一张表，
    // 工作台经 IViewsService 读回/打开。
    workbench::ViewRegistry m_viewRegistry;
    // 编辑器读回：工作台经 IEditorService 读回/打开，不见 workbench::。
    // 配置合并/复位/诊断：工作台经 IConfigurationService 读写设置，
    // 持久化只落 SettingsStore（app 唯一出口）。
    ConfigurationServiceAdapter m_configurationService;
    // 工作台内置 Settings editor（零扩展也能开设置）。
    BuiltinSettingsEditorProvider m_settingsEditor;
    std::unique_ptr<base::IDisposable> m_settingsEditorDisposable; // 与成员同生命周期
    // 工作台内置命令执行体：workbench.action.openSettings。
    WorkbenchCommandHandler *m_workbenchHandler = nullptr; // 父归 WorkbenchServices（QObject）
    // 工作台内置 text 最小编辑器（零扩展也能打开/编辑/保存）。
    BuiltinTextEditorProvider m_textEditor;
    std::unique_ptr<base::IDisposable> m_textEditorDisposable; // 与成员同生命周期，析构先于 registry
    // VSCode MenuRegistry：装配期静态登记菜单项，工作台经 getMenuItems 读。
    workbench::MenuRegistry m_menuRegistry;
    ContributionsInstaller m_contribInstaller;
    wb::NullWindow m_window;
};

} // namespace nextpilot::plotscope::assembly
