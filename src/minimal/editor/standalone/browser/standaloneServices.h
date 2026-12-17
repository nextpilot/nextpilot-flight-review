// 本文件对位 VSCode 1.148.0 src/vs/editor/common/browser/standaloneServices.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::browser_standaloneServices {

class StandaloneEditorProgressService;
class StandaloneProgressService;
class StandaloneEnvironmentService;
class StandaloneDialogService;
class StandaloneNotificationService;
class StandaloneCommandService;
struct IKeybindingRule;
class StandaloneKeybindingService;
class DomNodeListeners;
class StandaloneConfigurationService;
class StandaloneResourceConfigurationService;
class StandaloneResourcePropertiesService;
class StandaloneTelemetryService;
class StandaloneWorkspaceContextService;
class StandaloneBulkEditService;
class StandaloneUriLabelService;
class StandaloneContextViewService;
class StandaloneWorkspaceTrustManagementService;
class StandaloneLanguageService;
class StandaloneLogService;
class StandaloneContextMenuService;
class StandaloneAccessbilitySignalService;
class StandaloneDefaultAccountService;
struct IEditorOverrideServices;

// 对位 browser/standaloneServices.ts :110 class StandaloneEditorProgressService
class StandaloneEditorProgressService
{
public:
    std::function<void()> done;
    std::function<void()> total;
    std::function<void()> worked;
};

// 对位 browser/standaloneServices.ts :130 class StandaloneProgressService
class StandaloneProgressService
{
public:
    std::function<void()> report;
};

// 对位 browser/standaloneServices.ts :141 class StandaloneEnvironmentService
class StandaloneEnvironmentService
{
public:
    std::any stateResource;
    std::any userRoamingDataHome;
    std::any keyboardLayoutResource;
    std::any argvResource;
    std::any untitledWorkspacesHome;
    std::any workspaceStorageHome;
    std::any appSharedDataHome;
    std::any localHistoryHome;
    std::any cacheHome;
    std::any userDataSyncHome;
    std::any sync;
    std::optional<std::any> continueOn;
    std::optional<std::any> editSessionId;
    std::any debugExtensionHost;
    std::any isExtensionDevelopment;
    std::any disableExtensions;
    std::any disableExperiments;
    std::optional<std::any> enableExtensions;
    std::optional<std::any> extensionDevelopmentLocationURI;
    std::optional<std::any> extensionDevelopmentKind;
    std::optional<std::any> extensionTestsLocationURI;
    std::any logsHome;
    std::optional<std::any> logLevel;
    std::optional<std::any> extensionLogLevel;
    std::any verbose;
    std::any isBuilt;
    std::any disableTelemetry;
    std::any serviceMachineIdResource;
    std::any agentSessionsWorkspace;
    std::optional<std::any> policyFile;
};

// 对位 browser/standaloneServices.ts :177 class StandaloneDialogService
class StandaloneDialogService
{
public:
    std::any serviceBrand;
    std::any checkboxChecked;
    std::any onDidChangeFilter;
    std::any instantiationService;
    std::any onWillExecuteCommand;
    std::any onDidExecuteCommand;
    double keybinding;
    std::optional<std::any> command;
    std::optional<std::any> commandArgs;
    std::optional<std::any> when;
    std::any cachedResolver;
    std::vector<std::any> dynamicKeybindings;
    std::vector<std::any> domNodeListeners;
    std::any weight1;
    std::any weight2;
    std::any extensionId;
    std::any isBuiltinExtension;
    std::any domNode;
    std::any disposables;
    std::any onDidChangeConfiguration;
    std::any configuration;
    std::any contents;
    std::any keys;
    std::vector<std::any> overrides;
    std::any defaults;
    std::any policy;
    std::any application;
    std::any userLocal;
    std::any userRemote;
    std::any workspace;
    std::vector<std::any> folders;
    std::any overrideIdentifier;
    std::any onDidChangeWorkspaceName;
    std::any onWillChangeWorkspaceFolders;
    std::any onDidChangeWorkspaceFolders;
    std::any onDidChangeWorkbenchState;
    std::any ariaSummary;
    std::any isApplied;
    std::any onDidChangeFormatters;
    std::any onDidChangeTrust;
    std::any onDidChangeTrustedFolders;
    std::any onDidChangeDefaultAccount;
    std::any onDidChangePolicyData;
    std::any policyData;
    std::any currentDefaultAccount;
    std::any onDidChangeCopilotTokenInfo;
    std::any managedSettingsFetchStatus;
    std::any managedSettingsFetchedAt;
    std::any managedSettingsRawResponse;
};

// 对位 browser/standaloneServices.ts :242 class StandaloneNotificationService
class StandaloneNotificationService
{
public:
    std::any onDidChangeFilter;
    std::any serviceBrand;
};

// 对位 browser/standaloneServices.ts :299 class StandaloneCommandService
class StandaloneCommandService
{
public:
    std::any instantiationService;
    std::any onWillExecuteCommand;
    std::any onDidExecuteCommand;
};

// 对位 browser/standaloneServices.ts :333 interface IKeybindingRule
struct IKeybindingRule
{
    double keybinding;
    std::optional<std::any> command;
    std::optional<std::any> commandArgs;
    std::optional<std::any> when;
};

// 对位 browser/standaloneServices.ts :340 class StandaloneKeybindingService
class StandaloneKeybindingService
{
public:
    std::any cachedResolver;
    std::vector<std::any> dynamicKeybindings;
    std::vector<std::any> domNodeListeners;
    std::any command;
    std::any commandArgs;
    std::any when;
    std::any weight1;
    std::any weight2;
    std::any extensionId;
    std::any isBuiltinExtension;
    std::any domNode;
    std::any disposables;
    std::any onDidChangeConfiguration;
    std::any configuration;
    std::any contents;
    std::any keys;
    std::vector<std::any> overrides;
    std::any defaults;
    std::any policy;
    std::any application;
    std::any userLocal;
    std::any userRemote;
    std::any workspace;
    std::vector<std::any> folders;
    std::any overrideIdentifier;
    std::any serviceBrand;
    std::any onDidChangeWorkspaceName;
    std::any onWillChangeWorkspaceFolders;
    std::any onDidChangeWorkspaceFolders;
    std::any onDidChangeWorkbenchState;
    std::any ariaSummary;
    std::any isApplied;
    std::any onDidChangeFormatters;
    std::any onDidChangeTrust;
    std::any onDidChangeTrustedFolders;
    std::any onDidChangeDefaultAccount;
    std::any onDidChangePolicyData;
    std::any policyData;
    std::any currentDefaultAccount;
    std::any onDidChangeCopilotTokenInfo;
    std::any managedSettingsFetchStatus;
    std::any managedSettingsFetchedAt;
    std::any managedSettingsRawResponse;
};

// 对位 browser/standaloneServices.ts :539 class DomNodeListeners
class DomNodeListeners
{
public:
    std::any domNode;
    std::any disposables;
};

// 对位 browser/standaloneServices.ts :556 class StandaloneConfigurationService
class StandaloneConfigurationService
{
public:
    std::any onDidChangeConfiguration;
    std::any configuration;
    std::any contents;
    std::any keys;
    std::vector<std::any> overrides;
    std::any defaults;
    std::any policy;
    std::any application;
    std::any userLocal;
    std::any userRemote;
    std::any workspace;
    std::vector<std::any> folders;
};

// 对位 browser/standaloneServices.ts :651 class StandaloneResourceConfigurationService
class StandaloneResourceConfigurationService
{
public:
    std::any overrideIdentifier;
};

// 对位 browser/standaloneServices.ts :705 class StandaloneResourcePropertiesService
class StandaloneResourcePropertiesService
{
public:
    // 行为由对位基准承载
};

// 对位 browser/standaloneServices.ts :723 class StandaloneTelemetryService
class StandaloneTelemetryService
{
public:
    // 行为由对位基准承载
};

// 对位 browser/standaloneServices.ts :741 class StandaloneWorkspaceContextService
class StandaloneWorkspaceContextService
{
public:
    std::any serviceBrand;
    std::any onDidChangeWorkspaceName;
    std::any onWillChangeWorkspaceFolders;
    std::any onDidChangeWorkspaceFolders;
    std::any onDidChangeWorkbenchState;
    std::any workspace;
};

// 对位 browser/standaloneServices.ts :801 function updateConfigurationService
inline std::any updateConfigurationService() { return {}; }

// 对位 browser/standaloneServices.ts :822 class StandaloneBulkEditService
class StandaloneBulkEditService
{
public:
    std::any ariaSummary;
    std::any isApplied;
    std::any onDidChangeFormatters;
    std::any serviceBrand;
    std::any onDidChangeTrust;
    std::any onDidChangeTrustedFolders;
    std::any onDidChangeDefaultAccount;
    std::any onDidChangePolicyData;
    std::any policyData;
    std::any currentDefaultAccount;
    std::any onDidChangeCopilotTokenInfo;
    std::any managedSettingsFetchStatus;
    std::any managedSettingsFetchedAt;
    std::any managedSettingsRawResponse;
};

// 对位 browser/standaloneServices.ts :880 class StandaloneUriLabelService
class StandaloneUriLabelService
{
public:
    std::any onDidChangeFormatters;
};

// 对位 browser/standaloneServices.ts :935 class StandaloneContextViewService
class StandaloneContextViewService
{
public:
    // 行为由对位基准承载
};

// 对位 browser/standaloneServices.ts :955 class StandaloneWorkspaceTrustManagementService
class StandaloneWorkspaceTrustManagementService
{
public:
    std::any serviceBrand;
    std::any onDidChangeTrust;
    std::any onDidChangeTrustedFolders;
    std::any onDidChangeDefaultAccount;
    std::any onDidChangePolicyData;
    std::any policyData;
    std::any currentDefaultAccount;
    std::any onDidChangeCopilotTokenInfo;
    std::any managedSettingsFetchStatus;
    std::any managedSettingsFetchedAt;
    std::any managedSettingsRawResponse;
};

// 对位 browser/standaloneServices.ts :1009 class StandaloneLanguageService
class StandaloneLanguageService
{
public:
    // 行为由对位基准承载
};

// 对位 browser/standaloneServices.ts :1015 class StandaloneLogService
class StandaloneLogService
{
public:
    // 行为由对位基准承载
};

// 对位 browser/standaloneServices.ts :1021 class StandaloneContextMenuService
class StandaloneContextMenuService
{
public:
    std::any serviceBrand;
    std::any onDidChangeDefaultAccount;
    std::any onDidChangePolicyData;
    std::any policyData;
    std::any currentDefaultAccount;
    std::any onDidChangeCopilotTokenInfo;
    std::any managedSettingsFetchStatus;
    std::any managedSettingsFetchedAt;
    std::any managedSettingsRawResponse;
};

// 对位 browser/standaloneServices.ts :1035 class StandaloneAccessbilitySignalService
class StandaloneAccessbilitySignalService
{
public:
    std::any serviceBrand;
};

// 对位 browser/standaloneServices.ts :1070 class StandaloneDefaultAccountService
class StandaloneDefaultAccountService
{
public:
    std::any onDidChangeDefaultAccount;
    std::any onDidChangePolicyData;
    std::any policyData;
    std::any currentDefaultAccount;
    std::any onDidChangeCopilotTokenInfo;
    std::any managedSettingsFetchStatus;
    std::any managedSettingsFetchedAt;
    std::any managedSettingsRawResponse;
};

// 对位 browser/standaloneServices.ts :1116 interface IEditorOverrideServices
struct IEditorOverrideServices
{
    // 类型别名式/标记接口
};

// 对位 browser/standaloneServices.ts :1166 namespace StandaloneServices
struct StandaloneServices
{ // 对位 namespace StandaloneServices
};

} // namespace nextpilot::plotscope::editor::browser_standaloneServices
