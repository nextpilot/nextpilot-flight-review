#pragma once

// 对位 VSCode `src/vs/base/common/product.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 product.json 的产品配置契约：`IBuiltInExtension`（:10）、`IProductWalkthrough`（:17）、
// `IProductWalkthroughStep`（:22）、`IFeaturedExtension`（:33）、`IChatSessionRecommendation`（:40）、
// `ConfigurationSyncStore`（:49）、`ExtensionUntrustedWorkspaceSupport`（:57）、
// `ExtensionVirtualWorkspaceSupport`（:62）、`IAgentSdkProductConfig`（:81）、
// `IDictationRuntimeProductConfig`（:94）、`IProductConfiguration`（:99）、
// `IProductOnboardingKeymap`（:314）、`IProductOnboardingTheme`（:321）、`ITunnelApplicationConfig`（:328）、
// `IExtensionRecommendations`（:334）、`ISettingsEditorOpenCondition`（:339）、
// `IExtensionRecommendationCondition`（:344）、`IFileOpenCondition`（:350）、`IFileLanguageCondition`（:352）、
// `IFilePathCondition`（:356）、`IFileContentCondition`（:360）、`IAppCenterConfiguration`（:362）、
// `IConfigBasedExtensionTip`（:371）、`IExeBasedExtensionTip`（:384）、`IRemoteExtensionTip`（:391）、
// `IVirtualWorkspaceExtensionTip`（:403）、`ISurveyData`（:415）、`IAiGeneratedWorkspaceTrust`（:423）、
// `IDefaultChatAgent`（:431）。
//
// 语言映射：
//   - `readonly x?: T` → `std::optional<T> x`；`readonly x: T` → `T x`。
//   - `IStringDictionary<T>` 直接取 `collections.h:40` 的别名（`std::map<QString, T>`）。
//   - 基准的内联匿名对象字面量（如 `tasConfig`、`extensionsGallery`、`provider`）无具名类型，
//     C++ 无结构类型，按仓内既有约定用 `std::tuple` 按字段声明顺序承载，字段序即 first/second/…；
//     单字段匿名对象用 `std::tuple<QString>`。
//   - `boolean | 'limited'`、`string | IStringDictionary<...>` 这类联合落成 `std::variant`；
//     `unknown` 落成 `QVariant`。
//   - 基准属性名里的点（`'configurationSync.store'`、`'editSessions.store'`）、连字符
//     （`'win32-x64'`）与 C++ 关键字（`default`、`override`）无法作标识符：成员名按去符号后的
//     驼峰承载，并以注释保留基准原文。
//   - 基准 `IFileOpenCondition` / `IFileContentCondition` 是联合与交叉类型别名，C++ 用
//     `std::variant` / `std::pair` 承载，不新增具名类型。
//   - 基准 `IProductWalkthroughStep.media` 是三分支判别联合，C++ 用 `path` + `type` + `altText`
//     三个成员按 `type` 判别承载（`image` 分支的 path 本身又是联合，落在 variant 的第二支）。

#include "base/common/collections.h"
#include "base/common/platform.h"
#include "base/common/policy.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <map>
#include <optional>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位 product.ts:10 IBuiltInExtension。
struct IBuiltInExtension
{
    QString name;
    QString version;
    QString repo;
    QVariant metadata;
};

// 对位 product.ts:22 IProductWalkthroughStep。
struct IProductWalkthroughStep
{
    QString id;
    QString title;
    QString when;
    QString description;
    // 基准 product.ts:27-31 的判别键 `type`（'image' / 'svg' / 'markdown'）
    QString type;
    // image 分支的 path：`string | { hc; hcLight?; light; dark }`
    std::variant<QString, std::tuple<QString, std::optional<QString>, QString, QString>> path;
    QString altText;
};

// 对位 product.ts:17 IProductWalkthrough。
struct IProductWalkthrough
{
    QString id;
    std::vector<IProductWalkthroughStep> steps;
};

// 对位 product.ts:33 IFeaturedExtension。
struct IFeaturedExtension
{
    QString id;
    QString title;
    QString description;
    QString imagePath;
};

// 对位 product.ts:40 IChatSessionRecommendation。
struct IChatSessionRecommendation
{
    QString extensionId;
    QString extensionName;
    QString displayName;
    QString name;
    QString description;
    std::optional<QString> postInstallCommand;
};

// 对位 product.ts:49 `ConfigurationSyncStore = { ... }`：基准是对象类型别名，C++ 用具名 struct
// 承载（名字取自基准别名本身）。
struct ConfigurationSyncStore
{
    QString url;
    QString insidersUrl;
    QString stableUrl;
    std::optional<bool> canSwitch;
    // 基准 product.ts:54 `IStringDictionary<{ scopes: string[] }>`，内联对象退化为单字段 tuple。
    IStringDictionary<std::tuple<std::vector<QString>>> authenticationProviders;
};

// 对位 product.ts:57 ExtensionUntrustedWorkspaceSupport。
struct ExtensionUntrustedWorkspaceSupport
{
    // 基准类型 `boolean | 'limited'`
    std::optional<std::variant<bool, QString>> default_;
    std::optional<std::variant<bool, QString>> override_;
};

// 对位 product.ts:62 ExtensionVirtualWorkspaceSupport。
struct ExtensionVirtualWorkspaceSupport
{
    std::optional<bool> default_;
    std::optional<bool> override_;
};

// 对位 product.ts:81 IAgentSdkProductConfig。
struct IAgentSdkProductConfig
{
    QString version;
    QString urlTemplate;
};

// 对位 product.ts:94 IDictationRuntimeProductConfig。
struct IDictationRuntimeProductConfig
{
    QString version;
    QString urlTemplate;
};

// 对位 product.ts:344 IExtensionRecommendationCondition。
struct IExtensionRecommendationCondition
{
    std::optional<bool> important;
    std::optional<std::vector<QString>> whenInstalled;
    std::optional<std::vector<QString>> whenNotInstalled;
};

// 对位 product.ts:352 IFileLanguageCondition extends IExtensionRecommendationCondition。
struct IFileLanguageCondition : IExtensionRecommendationCondition
{
    std::vector<QString> languages;
};

// 对位 product.ts:356 IFilePathCondition extends IExtensionRecommendationCondition。
struct IFilePathCondition : IExtensionRecommendationCondition
{
    QString pathGlob;
};

// 对位 product.ts:360 `IFileContentCondition = (IFileLanguageCondition | IFilePathCondition)
// & { readonly contentPattern: string }`：交叉类型按第一支来源与追加字段承载。
using IFileContentCondition = std::pair<std::variant<IFileLanguageCondition, IFilePathCondition>, QString>;

// 对位 product.ts:350 `IFileOpenCondition = IFileLanguageCondition | IFilePathCondition | IFileContentCondition`。
using IFileOpenCondition = std::variant<IFileLanguageCondition, IFilePathCondition, IFileContentCondition>;

// 对位 product.ts:339 ISettingsEditorOpenCondition。
struct ISettingsEditorOpenCondition
{
    // 基准类型 `boolean | string`
    std::optional<std::variant<bool, QString>> prerelease;
    std::optional<QString> descriptionOverride;
};

// 对位 product.ts:334 IExtensionRecommendations。
struct IExtensionRecommendations
{
    std::vector<IFileOpenCondition> onFileOpen;
    std::optional<ISettingsEditorOpenCondition> onSettingsEditorOpen;
};

// 对位 product.ts:362 IAppCenterConfiguration。
struct IAppCenterConfiguration
{
    QString win32x64;        // 基准属性名 'win32-x64'
    QString win32arm64;      // 基准属性名 'win32-arm64'
    QString linuxx64;        // 基准属性名 'linux-x64'
    QString darwin;          // 基准属性名 'darwin'
    QString darwinuniversal; // 基准属性名 'darwin-universal'
    QString darwinarm64;     // 基准属性名 'darwin-arm64'
};

// 对位 product.ts:371 IConfigBasedExtensionTip。
struct IConfigBasedExtensionTip
{
    QString configPath;
    QString configName;
    std::optional<QString> configScheme;
    // 基准 product.ts:375-381
    // `IStringDictionary<{ name; contentPattern?; important?; isExtensionPack?; whenNotInstalled? }>`
    IStringDictionary<std::tuple<QString, std::optional<QString>, std::optional<bool>, std::optional<bool>,
                                 std::optional<std::vector<QString>>>>
        recommendations;
};

// 对位 product.ts:384 IExeBasedExtensionTip。
struct IExeBasedExtensionTip
{
    QString friendlyName;
    std::optional<QString> windowsPath;
    std::optional<bool> important;
    // 基准 product.ts:388 `IStringDictionary<{ name; important?; isExtensionPack?; whenNotInstalled? }>`
    IStringDictionary<
        std::tuple<QString, std::optional<bool>, std::optional<bool>, std::optional<std::vector<QString>>>>
        recommendations;
};

// 对位 product.ts:391 IRemoteExtensionTip。
struct IRemoteExtensionTip
{
    QString friendlyName;
    QString extensionId;
    std::optional<std::vector<foundation::platform::PlatformName>> supportedPlatforms;
    // 基准 product.ts:395-400 `{ helpLink; startConnectLabel; startCommand; priority }`
    std::optional<std::tuple<QString, QString, QString, int>> startEntry;
};

// 对位 product.ts:403 IVirtualWorkspaceExtensionTip。
struct IVirtualWorkspaceExtensionTip
{
    QString friendlyName;
    QString extensionId;
    std::optional<std::vector<foundation::platform::PlatformName>> supportedPlatforms;
    // 基准 product.ts:407-412 `{ helpLink; startConnectLabel; startCommand; priority }`
    std::tuple<QString, QString, QString, int> startEntry;
};

// 对位 product.ts:415 ISurveyData。
struct ISurveyData
{
    QString surveyId;
    QString surveyUrl;
    QString languageId;
    int editCount = 0;
    double userProbability = 0;
};

// 对位 product.ts:423 IAiGeneratedWorkspaceTrust。
struct IAiGeneratedWorkspaceTrust
{
    QString title;
    QString checkboxText;
    QString trustOption;
    QString dontTrustOption;
    QString startupTrustRequestLearnMore;
};

// 对位 product.ts:314 IProductOnboardingKeymap。
struct IProductOnboardingKeymap
{
    QString id;
    QString label;
    std::optional<QString> extensionId;
    QString description;
};

// 对位 product.ts:321 IProductOnboardingTheme。
struct IProductOnboardingTheme
{
    QString id;
    QString label;
    QString themeId;
    // 基准类型 `'dark' | 'light' | 'hcDark' | 'hcLight'`
    QString type;
};

// 对位 product.ts:328 ITunnelApplicationConfig。
struct ITunnelApplicationConfig
{
    // 基准 product.ts:329 `IStringDictionary<{ scopes: string[] }>`
    IStringDictionary<std::tuple<std::vector<QString>>> authenticationProviders;
    QString editorWebUrl;
    IRemoteExtensionTip extension;
};

// 对位 product.ts:431 IDefaultChatAgent。
struct IDefaultChatAgent
{
    QString extensionId;
    QString chatExtensionId;

    QString chatExtensionOutputId;
    QString chatExtensionOutputExtensionStateCommand;

    QString documentationUrl;
    QString skusDocumentationUrl;
    QString optimizeUsageDocumentationUrl;
    QString publicCodeMatchesUrl;
    QString managePlanUrl;
    QString upgradePlanUrl;
    QString signUpUrl;
    QString termsStatementUrl;
    QString privacyStatementUrl;

    // 基准 product.ts:448-454 的内联对象 `{ default; enterprise; google; apple; microsoft }`，
    // 每项是 `{ id; name }`；按声明顺序承载（`default` 是 C++ 关键字，故按位置而不是字段名）。
    std::tuple<std::tuple<QString, QString>, std::tuple<QString, QString>, std::tuple<QString, QString>,
               std::tuple<QString, QString>, std::tuple<QString, QString>>
        provider;

    QString providerExtensionId;
    QString providerUriSetting;
    std::vector<std::vector<QString>> providerScopes;

    QString entitlementUrl;
    QString entitlementSignupLimitedUrl;
    QString tokenEntitlementUrl;
    QString mcpRegistryDataUrl;
    std::optional<QString> mcpConnectorsUrl;
    QString managedSettingsUrl;

    QString chatQuotaExceededContext;
    QString completionsQuotaExceededContext;

    QString walkthroughCommand;
    QString completionsMenuCommand;
    QString chatRefreshTokenCommand;
    QString generateCommitMessageCommand;
    QString resolveMergeConflictsCommand;

    QString completionsAdvancedSetting;
    QString completionsEnablementSetting;
    QString nextEditSuggestionsSetting;
};

// 对位 product.ts:99 IProductConfiguration。
struct IProductConfiguration
{
    QString version;
    std::optional<QString> date;
    std::optional<QString> quality;
    std::optional<QString> commit;

    QString nameShort;
    QString nameLong;

    std::optional<QString> win32AppUserModelId;
    std::optional<QString> win32MutexName;
    std::optional<QString> win32SetupMutexName;
    std::optional<QString> win32RegValueName;
    std::optional<QString> win32NameVersion;
    std::optional<bool> win32VersionedUpdate;
    // 基准 product.ts:114 `{ readonly [arch: string]: { readonly clsid: string } }`
    std::optional<IStringDictionary<IStringDictionary<QString>>> win32ContextMenu;
    QString applicationName;
    std::optional<QString> linuxDesktopName;
    std::optional<QString> embedderIdentifier;
    std::optional<QString> agentsTelemetryAppName;

    QString urlProtocol;
    QString dataFolderName;
    QString sharedDataFolderName;

    std::optional<std::vector<IBuiltInExtension>> builtInExtensions;
    std::optional<std::vector<IProductWalkthrough>> walkthroughMetadata;
    std::optional<std::vector<IFeaturedExtension>> featuredExtensions;

    std::optional<QString> downloadUrl;
    std::optional<QString> updateUrl;
    std::optional<QString> webUrl;
    std::optional<QString> webEndpointUrlTemplate;
    std::optional<QString> webviewContentExternalBaseUrlTemplate;
    std::optional<QString> target;
    std::optional<QString> nlsCoreBaseUrl;
    std::optional<QString> nlsMetadataHash;

    std::optional<int> settingsSearchBuildId;
    std::optional<QString> settingsSearchUrl;

    // 基准 product.ts:141-145 `{ endpoint; telemetryEventName; assignmentContextTelemetryPropertyName }`
    std::optional<std::tuple<QString, QString, QString>> tasConfig;

    // 基准 product.ts:147-155 `{ serviceUrl; controlUrl; extensionUrlTemplate; resourceUrlTemplate;
    // nlsBaseUrl; accessSKUs?; accessScopes? }`
    std::optional<std::tuple<QString, QString, QString, QString, QString, std::optional<std::vector<QString>>,
                             std::optional<std::vector<QString>>>>
        extensionsGallery;

    std::optional<IStringDictionary<IAgentSdkProductConfig>> agentSdks;

    // 基准 product.ts:159-162 `{ runtime; sdk }`
    std::optional<std::tuple<QString, QString>> copilotVersions;

    std::optional<IDictationRuntimeProductConfig> dictationRuntime;

    // 基准 product.ts:166-174 `{ serviceUrl; itemWebUrl; publisherUrl; supportUrl; privacyPolicyUrl;
    // termsOfServiceUrl; reportUrl }`
    std::optional<std::tuple<QString, QString, QString, QString, QString, QString, QString>> mcpGallery;

    std::optional<std::vector<QString>> extensionPublisherOrgs;
    std::optional<std::vector<QString>> trustedExtensionPublishers;

    std::optional<IStringDictionary<IExtensionRecommendations>> extensionRecommendations;
    // 基准 product.ts:180-185 `{ name; description; iconUrl; urls? }`
    std::optional<IStringDictionary<std::tuple<QString, QString, QString, std::optional<std::vector<QString>>>>>
        connectorRecommendations;
    std::optional<IStringDictionary<IConfigBasedExtensionTip>> configBasedExtensionTips;
    std::optional<IStringDictionary<IExeBasedExtensionTip>> exeBasedExtensionTips;
    std::optional<IStringDictionary<IRemoteExtensionTip>> remoteExtensionTips;
    std::optional<IStringDictionary<IVirtualWorkspaceExtensionTip>> virtualWorkspaceExtensionTips;
    std::optional<IStringDictionary<std::vector<QString>>> extensionKeywords;
    std::optional<std::vector<QString>> keymapExtensionTips;
    std::optional<std::vector<QString>> webExtensionTips;
    std::optional<std::vector<QString>> languageExtensionTips;
    std::optional<IStringDictionary<std::vector<QString>>> trustedExtensionUrlPublicKeys;
    std::optional<std::variant<std::vector<QString>, IStringDictionary<std::vector<QString>>>>
        trustedExtensionAuthAccess;
    std::optional<std::variant<std::vector<QString>, IStringDictionary<std::vector<QString>>>> trustedMcpAuthAccess;
    std::optional<IStringDictionary<std::vector<QString>>> inheritAuthAccountPreference;
    std::optional<std::vector<QString>> trustedExtensionProtocolHandlers;

    std::optional<std::vector<QString>> commandPaletteSuggestedCommandIds;

    // 基准 product.ts:202-205 `{ companyName; productName }`
    std::optional<std::tuple<QString, QString>> crashReporter;

    std::optional<bool> removeTelemetryMachineId;
    // 基准 product.ts:208 `{ error: boolean; usage: boolean }`
    std::optional<std::tuple<bool, bool>> enabledTelemetryLevels;
    std::optional<bool> enableTelemetry;
    std::optional<bool> openToWelcomeMainPage;
    // 基准 product.ts:211-213 `{ ariaKey: string }`
    std::optional<std::tuple<QString>> aiConfig;

    std::optional<QString> documentationUrl;
    std::optional<QString> serverDocumentationUrl;
    std::optional<QString> releaseNotesUrl;
    std::optional<QString> keyboardShortcutsUrlMac;
    std::optional<QString> keyboardShortcutsUrlLinux;
    std::optional<QString> keyboardShortcutsUrlWin;
    std::optional<QString> introductoryVideosUrl;
    std::optional<QString> tipsAndTricksUrl;
    std::optional<QString> newsletterSignupUrl;
    std::optional<QString> youTubeUrl;
    std::optional<QString> requestFeatureUrl;
    std::optional<QString> reportIssueUrl;
    std::optional<QString> reportMarketplaceIssueUrl;
    std::optional<QString> licenseUrl;
    std::optional<QString> serverLicenseUrl;
    std::optional<QString> privacyStatementUrl;
    std::optional<bool> showTelemetryOptOut;

    std::optional<std::vector<QString>> serverGreeting;
    std::optional<std::vector<QString>> serverLicense;
    std::optional<QString> serverLicensePrompt;
    QString serverApplicationName;
    std::optional<QString> serverDataFolderName;

    std::optional<QString> tunnelApplicationName;
    std::optional<ITunnelApplicationConfig> tunnelApplicationConfig;

    std::optional<QString> npsSurveyUrl;
    std::optional<std::vector<ISurveyData>> surveys;

    std::optional<IStringDictionary<QString>> checksums;
    std::optional<QString> checksumFailMoreInfoUrl;

    std::optional<IAppCenterConfiguration> appCenter;

    std::optional<QString> portable;

    std::optional<IStringDictionary<std::vector<QString>>> extensionKind;
    std::optional<IStringDictionary<std::vector<QString>>> extensionPointExtensionKind;
    std::optional<IStringDictionary<std::vector<QString>>> extensionSyncedKeys;

    std::optional<IStringDictionary<std::vector<QString>>> extensionEnabledApiProposals;
    std::optional<IStringDictionary<ExtensionUntrustedWorkspaceSupport>> extensionUntrustedWorkspaceSupport;
    std::optional<IStringDictionary<ExtensionVirtualWorkspaceSupport>> extensionVirtualWorkspacesSupport;
    // 基准 product.ts:259-262 `IStringDictionary<{ hasPrereleaseVersion?; excludeVersionRange? }>`
    IStringDictionary<std::tuple<std::optional<bool>, std::optional<QString>>> extensionProperties;
    std::optional<std::vector<QString>> extensionsForceVersionByQuality;
    std::vector<QString> builtInExtensionsEnabledWithAutoUpdates;
    std::optional<std::vector<QString>> sessionsWindowAllowedExtensions;

    std::optional<std::vector<QString>> msftInternalDomains;
    std::optional<std::vector<QString>> linkProtectionTrustedDomains;

    std::optional<QString> authClientIdMetadataUrl;

    // 基准 product.ts:272 的属性名原文是 `'configurationSync.store'`
    std::optional<ConfigurationSyncStore> configurationSyncStore;
    // 基准 product.ts:274 的属性名原文是 `'editSessions.store'`，类型是
    // `Omit<ConfigurationSyncStore, 'insidersUrl' | 'stableUrl'>`，故保留 url / canSwitch / authenticationProviders
    std::optional<std::tuple<QString, std::optional<bool>, IStringDictionary<std::tuple<std::vector<QString>>>>>
        editSessionsStore;
    std::optional<QString> darwinUniversalAssetId;
    std::optional<QString> darwinBundleIdentifier;
    std::optional<QString> profileTemplatesUrl;

    std::optional<std::vector<QString>> commonlyUsedSettings;
    std::optional<IAiGeneratedWorkspaceTrust> aiGeneratedWorkspaceTrust;

    IDefaultChatAgent defaultChatAgent;
    std::optional<QString> chatParticipantRegistry;
    std::optional<std::vector<IChatSessionRecommendation>> chatSessionRecommendations;
    std::optional<QString> emergencyAlertUrl;
    std::optional<QString> voiceWsUrl;

    std::optional<std::vector<QString>> remoteDefaultExtensionsIfInstalledLocally;

    std::optional<IStringDictionary<std::variant<IPolicy, IExtensionConfigurationPolicyReference>>>
        extensionConfigurationPolicy;

    std::optional<std::vector<IProductOnboardingKeymap>> onboardingKeymaps;
    std::optional<std::vector<IProductOnboardingTheme>> onboardingThemes;

    // 基准 product.ts:307-311 `{ win32RegValueName?; darwinBundleIdentifier?; urlProtocol? }`
    std::optional<std::tuple<std::optional<QString>, std::optional<QString>, std::optional<QString>>>
        parentPolicyConfig;
};

} // namespace nextpilot::plotscope::base

// ==================== PlotScope 产品 spec（同名不同物，命名空间区分） ====================
//
// 基准 product.ts:99 的 `IProductConfiguration` 是 product.json 的产品配置契约（见上，
// base 命名空间）。PlotScope 不起 product.json，产品身份由组合根构造后注入工作台：
// 「产品叫什么、默认摆哪些视图、装哪些模块」是同名概念的另一个物，故与基准契约并列在
// 基准 home 本文件、用 `product` 命名空间区分（对位守卫的「名字归位」单点）。
namespace nextpilot::plotscope::product {

// 默认布局里的一条视图占位：装配时打开哪个 view。
//   · viewId 为空：该区只放空态占位，不打开任何视图；
//   · 视图未声明/未注册时打开返回 nullptr，工作台安全跳过，不算错误；
//   · raiseAfter：装配后把该视图置前（如完整产品默认停在终端页签）。
// 面板类型字段为 viewId；落区字段退场——落区只来自
// contributes.viewsContainers[].area（工作台 openView 按声明解析），占位不带落区。
struct ProductPanelPlacement
{
    QString viewId;
    QString title; // 可选标题覆盖；空 = 取视图自注册标题
    bool raiseAfter = false;
};

// 一份产品的完整身份：工作台只从这里取身份文案、默认布局与模块清单。
struct IProductConfiguration
{
    // 产品稳定标识（小写 id，如 "plotscope" / "plotscope-minimal"）；默认文件名等派生值用它。
    QString id;
    // 显示名：窗口标题 / 关于页主名。
    QString displayName;
    // 版本号（空 = 不显示版本）。
    QString version;
    // 工作区文件夹（VSCode `--folder-uri` / 位置参数对位）；空 = 无工作区，由使用方回退。
    // 只由组合根填值，不经过 JSON 反序列化，缺省即空字符串。
    QString workspaceFolder;
    // 报告默认标题（空 = 回落 displayName）。
    QString reportTitle;
    // 关于页的用途说明（19b：身份文案归产品，工作台零硬编码业务描述）。
    // 空 = 关于页只显示名称与版本，不显示用途段。
    QString aboutText;
    // 默认视图布局：工作台按此清单依次请求视图；空清单 = 全空态占位。
    QList<ProductPanelPlacement> defaultPanels;
    // 模块清单（mod.* id）：装配层据此装载模块；工作台不遍历、不解析。
    QStringList moduleIds;
};

} // namespace nextpilot::plotscope::product
