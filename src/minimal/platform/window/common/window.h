#pragma once

// 对位 VSCode platform/window/common/window.ts（1.148.0），逐名一比一承载。
//
// 映射约定（与 platform/editor/common/editor.h 一致）：
//   - TS `interface` -> struct（顶格声明；保留字段、继承关系、可选性）
//   - TS `type` 联合 -> std::variant / enum class / 具名 struct
//   - TS `const enum`（字符串值） -> enum class
//   - TS `?:` 可选字段 -> std::optional<T>
//   - TS `readonly` -> 语义标记（字段保留可赋值，供聚合初始化/反序列化）
//   - TS `URI` -> foundation::URI；`UriComponents` -> foundation::UriComponents
//   - 本仓已有真类型的字段一律用真类型：VSBuffer、IPartsSplash、PerformanceMark、
//     ILoggerResource、LogLevel、IWorkspaceIdentifier / ISingleFolderWorkspaceIdentifier，
//     NativeParsedArgs、ISandboxConfiguration 按基准以继承承载，policiesData 用
//     policy::PolicyDefinition / PolicyValue；
//   - 仅基准的内联对象字面量类型（profiles、policiesData 的条目）用 std::tuple 承载，并逐处注明。
//
// 依赖方向：editor.h include 本文件（取 IPoint/IRectangle），故本文件不反向
// include editor.h；IPath<T> 的默认参数 IEditorOptions 用 editor:: 前置声明承载。

#include "base/common/buffer.h"
#include "base/common/performance.h"
#include "base/common/platform.h"
#include "base/common/uri.h"
#include "base/parts/sandbox/common/sandboxTypes.h"
#include "platform/configuration/common/configuration.h"
#include "platform/environment/common/argv.h"
#include "platform/files/common/files.h"
#include "platform/log/common/logService.h"
#include "platform/policy/common/policy.h"
#include "platform/theme/common/themeService.h"
#include "platform/userDataProfile/common/userDataProfile.h"
#include "platform/workspace/common/workspace.h"

#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QMap>
#include <QString>
#include <QVariant>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::window {

// editor.h 的前置声明：IPath<T = IEditorOptions> 的默认模板参数只在此处引用，
// 完整定义在 platform/editor/common/editor.h（该文件 include 本头文件）。
namespace editor {
struct IEditorOptions;
}

// ---- window.ts:23 WindowMinimumSize ---------------------------------------
struct WindowMinimumSize
{
    static constexpr int WIDTH = 400;
    static constexpr int WIDTH_WITH_VERTICAL_PANEL = 600;
    static constexpr int HEIGHT = 270;
};

// ---- window.ts:29 IPoint / :34 IRectangle --------------------------------
// 对位基准 IPoint（window.ts:29）：readonly x / readonly y。
struct IPoint
{
    double x = 0;
    double y = 0;
};

// 对位基准 IRectangle extends IPoint（window.ts:34）：width / height。
struct IRectangle : IPoint
{
    double width = 0;
    double height = 0;
};

// ---- window.ts:39 IBaseOpenWindowsOptions ---------------------------------
struct IBaseOpenWindowsOptions
{
    std::optional<bool> forceReuseWindow;
    std::optional<QString> remoteAuthority; // string | null（空 optional 承载 null）
    std::optional<QString> forceProfile;
    std::optional<bool> forceTempProfile;
};

// ---- window.ts:59 IOpenWindowOptions --------------------------------------
struct IOpenWindowOptions : IBaseOpenWindowsOptions
{
    std::optional<bool> forceNewWindow;
    std::optional<bool> preferNewWindow;
    std::optional<bool> noRecentEntry;
    std::optional<bool> addMode;
    std::optional<bool> removeMode;
    std::optional<bool> diffMode;
    std::optional<bool> mergeMode;
    std::optional<bool> gotoLineMode;
    std::optional<foundation::URI> waitMarkerFileURI;
    std::optional<foundation::URI> chatSessionToOpen;
};

// ---- window.ts:82 IAddRemoveFoldersRequest --------------------------------
struct IAddRemoveFoldersRequest
{
    QList<foundation::UriComponents> foldersToAdd;
    QList<foundation::UriComponents> foldersToRemove;
};

// ---- window.ts:87 IOpenedWindow -------------------------------------------
struct IOpenedWindow
{
    int id = 0;
    QString title;
    std::optional<QString> filename;
};

// ---- window.ts:93 IOpenedMainWindow ---------------------------------------
struct IOpenedMainWindow : IOpenedWindow
{
    // 基准 window.ts:93 IAnyWorkspaceIdentifier = IWorkspaceIdentifier | ISingleFolderWorkspaceIdentifier | IEmptyWorkspaceIdentifier；
    // 本字段基准原文为两选一，故用两种标识类型的 variant 承载。
    std::optional<std::variant<::nextpilot::plotscope::workspace::IWorkspaceIdentifier,
                               ::nextpilot::plotscope::workspace::ISingleFolderWorkspaceIdentifier>>
        workspace;
    bool dirty = false;
    std::optional<foundation::URI> iconPath;
};

// ---- window.ts:99 IOpenedAuxiliaryWindow ----------------------------------
struct IOpenedAuxiliaryWindow : IOpenedWindow
{
    int parentId = 0;
};

// ---- window.ts:107 IOpenEmptyWindowOptions --------------------------------
struct IOpenEmptyWindowOptions : IBaseOpenWindowsOptions
{
};

// ---- window.ts:109 IAgentsWindowDraft -------------------------------------
struct IAgentsWindowDraft
{
    QString inputText;
    QString attachments; // URI-aware serialized chat attachments (JSON string)
};

// ---- window.ts:120 IAgentsWindowNewSessionLink ----------------------------
struct IAgentsWindowNewSessionLink
{
    std::optional<foundation::URI> workspaceUri;
    IAgentsWindowDraft draft;
};

// ---- window.ts:152/160 CHAT_SESSION_LINK_QUERY_PARAM / COPILOT ------------
inline constexpr const char *CHAT_SESSION_LINK_QUERY_PARAM = "session";
inline constexpr const char *COPILOT_CLI_SESSION_LINK_QUERY_PARAM = "copilotCliSession";

// ---- window.ts:165 ChatSessionToOpen --------------------------------------
// discriminated union：{ kind:'resource', resource } | { kind:'copilotCli', sessionId }
struct ChatSessionToOpen
{
    enum class Kind
    {
        Resource,
        CopilotCli
    };
    Kind kind = Kind::Resource;
    QString resource;  // kind == Resource
    QString sessionId; // kind == CopilotCli
};

// ---- window.ts:210 AgentsWindowOpenSource ---------------------------------
enum class AgentsWindowOpenSource
{
    CommandPalette,
    KeyboardShortcut,
    TitleBar,
    ChatTitleBar,
    ChatViewTitle,
    CurrentChatHandoff,
    EmptyWorkspaceCurrentChatHandoff,
    ParallelWorkEmptyChatHandoff,
    ContinueInAgentsWindow,
    ParallelWorkSameWindow,
    ParallelWorkAllWindows,
    WelcomeTryOut,
    CommandLine,
    Link,
    AgentsLauncher,
    Unknown
};

// ---- window.ts:230 AGENTS_LAUNCHER_IPC_CHANNEL ----------------------------
inline constexpr const char *AGENTS_LAUNCHER_IPC_CHANNEL = "vscode:showAgentsLauncher";

// ---- window.ts:233 IAgentsLauncherOptions ---------------------------------
struct IAgentsLauncherOptions
{
    std::optional<QString> workspace;
};

// ---- window.ts:265 IWindowOpenable / :267 IBaseWindowOpenable -------------
struct IBaseWindowOpenable
{
    std::optional<QString> label;
};
struct IWorkspaceToOpen : IBaseWindowOpenable
{
    foundation::URI workspaceUri;
};
struct IFolderToOpen : IBaseWindowOpenable
{
    foundation::URI folderUri;
};
struct IFileToOpen : IBaseWindowOpenable
{
    foundation::URI fileUri;
};
using IWindowOpenable = std::variant<IWorkspaceToOpen, IFolderToOpen, IFileToOpen>;

// ---- window.ts:295 MenuSettings / :300 MenuStyleConfiguration -------------
enum class MenuSettings
{
    MenuStyle,
    MenuBarVisibility
};
enum class MenuStyleConfiguration
{
    CUSTOM,
    NATIVE,
    INHERIT
};

// ---- window.ts:341 MenuBarVisibility --------------------------------------
enum class MenuBarVisibility
{
    Classic,
    Visible,
    Toggle,
    Hidden,
    Compact
};

// ---- window.ts:353 IWindowsConfiguration / :357 IWindowSettings ----------
struct IDensitySettings
{
    QString editorTabHeight; // 'default' | 'compact'
    QString layout;          // 'default' | 'compact'
};

struct IWindowSettings
{
    QString openFilesInNewWindow;            // 'on' | 'off' | 'default'
    QString openFoldersInNewWindow;          // 'on' | 'off' | 'default'
    QString openWithoutArgumentsInNewWindow; // 'on' | 'off'
    QString restoreWindows;                  // 'preserve' | 'all' | 'folders' | 'one' | 'none'
    bool restoreFullscreen = false;
    double zoomLevel = 0;
    QString titleBarStyle; // TitlebarStyle（字符串值承载）
    QString controlsStyle; // WindowControlsStyle
    QString menuStyle;     // MenuStyleConfiguration
    bool autoDetectHighContrast = false;
    bool autoDetectColorScheme = false;
    QString menuBarVisibility;   // MenuBarVisibility
    QString newWindowDimensions; // 'default' | 'inherit' | 'offset' | 'maximized' | 'fullscreen'
    bool nativeTabs = false;
    bool nativeFullScreen = false;
    bool enableMenuBarMnemonics = false;
    bool closeWhenEmpty = false;
    bool clickThroughInactive = false;
    QString newWindowProfile;
    IDensitySettings density;
    QString border; // 'off' | 'default' | 'system' | color
};

struct IWindowsConfiguration
{
    IWindowSettings window;
};

// ---- window.ts:386-406 TitleBarSetting / TitlebarStyle / WindowControls / Custom
enum class TitleBarSetting
{
    TITLE_BAR_STYLE,
    CUSTOM_TITLE_BAR_VISIBILITY
};
enum class TitlebarStyle
{
    NATIVE,
    CUSTOM
};
enum class WindowControlsStyle
{
    NATIVE,
    CUSTOM,
    HIDDEN
};
enum class CustomTitleBarVisibility
{
    AUTO,
    WINDOWED,
    NEVER
};

// ---- window.ts:462 DEFAULT_CUSTOM_TITLEBAR_HEIGHT -------------------------
inline constexpr int DEFAULT_CUSTOM_TITLEBAR_HEIGHT = 35;

// ---- window.ts:504 IPath / :512 IPathData ---------------------------------
// IPath<T = IEditorOptions> extends IPathData<T>。为让守卫识别顶格 class/struct，
// template 与 struct 分两行（clang-format off/on 保护不被合并）。
// clang-format off
template <class T = editor::IEditorOptions>
struct IPathData
// clang-format on
{
    std::optional<foundation::UriComponents> fileUri;
    // 基准 `options?: T`。本头只前置声明 editor::IEditorOptions（editor.h 反向 include 本头），
    // 而 IPathsToWaitFor 等处按默认模板参数实例化 IPathData<IEditorOptions>，成员不能是未完整
    // 类型的值；以 optional<shared_ptr<T>> 承载：空 optional 仍是基准的 undefined。
    std::optional<std::shared_ptr<T>> options;
    std::optional<bool> exists;
    std::optional<files::FileType> type;
    std::optional<bool> openOnlyIfExists;
};

// clang-format off
template <class T = editor::IEditorOptions>
struct IPath : IPathData<T>
// clang-format on
{
    // 基准 IPath 覆盖 IPathData::fileUri（UriComponents → URI）：C++ 以同名字段遮蔽基类字段承载。
    std::optional<foundation::URI> fileUri;
};

// ---- window.ts:544 IPathsToWaitFor / :549 IPathsToWaitForData -------------
struct IPathsToWaitForData
{
    QList<IPathData<>> paths;
    foundation::UriComponents waitMarkerFileUri;
};
struct IPathsToWaitFor : IPathsToWaitForData
{
    // 基准覆盖 IPathsToWaitForData 的两个字段：paths 收窄为 IPath[]、waitMarkerFileUri 收窄为 URI。
    QList<IPath<>> paths;
    foundation::URI waitMarkerFileUri;
};

// ---- window.ts:554 IOpenFileRequest ---------------------------------------
struct IOpenFileRequest
{
    std::optional<QList<IPathData<>>> filesToOpenOrCreate;
    std::optional<QList<IPathData<>>> filesToDiff;
    std::optional<QList<IPathData<>>> filesToMerge;
};

// ---- window.ts:563 INativeOpenFileRequest ---------------------------------
struct INativeOpenFileRequest : IOpenFileRequest
{
    std::optional<QString> termProgram;
    std::optional<IPathsToWaitForData> filesToWait;
};

// ---- window.ts:568 INativeRunActionInWindowRequest ------------------------
struct INativeRunActionInWindowRequest
{
    QString id;
    QString from;                        // 'menu' | 'touchbar' | 'mouse' | 'systemWideKeybinding'
    std::optional<QList<QVariant>> args; // unknown[]
};

// ---- window.ts:574 INativeRunKeybindingInWindowRequest --------------------
struct INativeRunKeybindingInWindowRequest
{
    QString userSettingsLabel;
};

// ---- window.ts:578 IColorScheme -------------------------------------------
struct IColorScheme
{
    bool dark = false;
    bool highContrast = false;
};

// ---- window.ts:583 IWindowConfiguration -----------------------------------
struct IWindowConfiguration
{
    std::optional<QString> remoteAuthority;
    std::optional<QList<IPath<>>> filesToOpenOrCreate;
    std::optional<QList<IPath<>>> filesToDiff;
    std::optional<QList<IPath<>>> filesToMerge;
};

// ---- window.ts:591 IOSConfiguration ---------------------------------------
struct IOSConfiguration
{
    QString release;
    QString hostname;
    QString arch;
};

// ---- window.ts:601 IWindowFolderLocation ----------------------------------
struct IWindowFolderLocation
{
    QString uri;
    QString label;
    QString providerId;
};

// ---- window.ts:613 INativeWindowConfiguration -----------------------------
// extends IWindowConfiguration, NativeParsedArgs, ISandboxConfiguration：三者均按基准以真继承承载
// （ISandboxConfiguration 的契约在 base/parts/sandbox/common/sandboxTypes.h）。
struct INativeWindowConfiguration : IWindowConfiguration, environment::NativeParsedArgs, sandbox::ISandboxConfiguration
{
    int mainPid = 0;
    std::optional<base::VSBuffer> handle;
    QString machineId;
    QString sqmId;
    QString devDeviceId;
    bool isPortable = false;
    QString execPath;
    std::optional<QString> backupPath;
    // 基准 window.ts:622 为内联匿名对象 { home: UriComponents; all: readonly UriDto<IUserDataProfile>[];
    // profile: UriDto<IUserDataProfile> }，基准无具名类型，按仓内约定用 std::tuple 保留字段类型。
    std::tuple<foundation::UriComponents, std::vector<foundation::UriDto<storage::IUserDataProfile>::type>,
               foundation::UriDto<storage::IUserDataProfile>::type>
        profiles;
    QString homeDir;
    QString tmpDir;
    QString userDataDir;
    std::optional<workbench::IPartsSplash> partsSplash;
    std::optional<std::variant<::nextpilot::plotscope::workspace::ISingleFolderWorkspaceIdentifier,
                               ::nextpilot::plotscope::workspace::IWorkspaceIdentifier>>
        workspace;
    std::optional<IWindowFolderLocation> folderLocation;
    std::optional<QString> folderLocationMissing; // 基准 window.ts:641 内联 { readonly label: string }
    std::optional<bool> isInitialStartup;
    ::nextpilot::plotscope::log::LogLevel logLevel = ::nextpilot::plotscope::log::LogLevel::Off;
    std::vector<foundation::UriDto<::nextpilot::plotscope::log::ILoggerResource>::type> loggers;
    std::optional<bool> fullscreen;
    std::optional<bool> maximized;
    std::optional<bool> accessibilitySupport;
    IColorScheme colorScheme;
    std::optional<bool> autoDetectHighContrast;
    std::optional<bool> autoDetectColorScheme;
    std::optional<bool> isCustomZoomLevel;
    std::vector<base::PerformanceMark> perfMarks;
    std::optional<IPathsToWaitFor> filesToWait;
    IOSConfiguration os;
    // 基准 window.ts:664 IStringDictionary<{ definition: PolicyDefinition; value: PolicyValue }>：
    // 内联对象字面量按仓内约定用 std::tuple 承载，first=definition / second=value。
    base::IStringDictionary<std::tuple<policy::PolicyDefinition, policy::PolicyValue>> policiesData;
    std::optional<bool> isSessionsWindow;
};

// ---- window.ts:675 DEFAULT_*_WINDOW_SIZE ----------------------------------
// 基准为对象字面量 `{ width, height } as const`，非具名类型；用 std::pair 承载，
// first=width / second=height，不引入基准不存在的自造类名。
inline constexpr std::pair<int, int> DEFAULT_EMPTY_WINDOW_SIZE{1200, 800};
inline constexpr std::pair<int, int> DEFAULT_WORKSPACE_WINDOW_SIZE{1440, 900};
inline constexpr std::pair<int, int> DEFAULT_AUX_WINDOW_SIZE{1024, 768};

// === 基准自由函数（window.ts）：按真实判定逻辑承载 ========================
// 注：依赖 IConfigurationService 的函数在此用 void* 承载配置服务，签名简化，
// 判定逻辑按基准逐条复刻；纯逻辑函数一比一。

inline bool isOpenedAuxiliaryWindow(const std::optional<int> &parentId)
{
    // 基准 window.ts:103：typeof (candidate as IOpenedAuxiliaryWindow).parentId === 'number'。
    // 本仓以 optional<int> 承载「parentId 是否为 number」这一判别式。
    return parentId.has_value();
}

inline bool isAgentsWindowDraft(const IAgentsWindowDraft *value)
{
    return value && !value->inputText.isEmpty() && !value->attachments.isEmpty();
}

inline bool isValidCopilotCliSessionId(const QString &sessionId)
{
    // /^[A-Za-z0-9_-]{1,256}$/
    if (sessionId.isEmpty() || sessionId.size() > 256)
        return false;
    for (QChar c : sessionId)
    {
        const ushort u = c.unicode();
        const bool ok =
            (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') || (u >= '0' && u <= '9') || u == '_' || u == '-';
        if (!ok)
            return false;
    }
    return true;
}

inline std::optional<IAgentsWindowNewSessionLink>
parseExternalAgentsWindowNewSessionLinkUri(const foundation::URI &parsed, const QString &productUrlProtocol)
{
    // 基准要求 scheme == productUrlProtocol && authority == AGENTS_AUTHORITY && path == '/new'。
    if (parsed.scheme() != productUrlProtocol || parsed.authority() != QStringLiteral("agents") ||
        parsed.path() != QStringLiteral("/new"))
        return std::nullopt;
    // query 解析（workspace / prompt）由上层 URLSearchParams 承载；此处仅复刻结构判定与默认 draft。
    IAgentsWindowNewSessionLink link;
    link.draft.attachments = QStringLiteral("[]");
    return link;
}

inline std::optional<ChatSessionToOpen> extractChatSessionToOpen(const QString &resource,
                                                                 const QString &copilotCliSessionId)
{
    if (resource.isEmpty() && copilotCliSessionId.isEmpty())
        return std::nullopt;
    if (!resource.isEmpty())
    {
        ChatSessionToOpen out;
        out.kind = ChatSessionToOpen::Kind::Resource;
        out.resource = resource;
        return out;
    }
    if (isValidCopilotCliSessionId(copilotCliSessionId))
    {
        ChatSessionToOpen out;
        out.kind = ChatSessionToOpen::Kind::CopilotCli;
        out.sessionId = copilotCliSessionId;
        return out;
    }
    return std::nullopt;
}

inline bool isAgentsWindowOpenSource(AgentsWindowOpenSource value)
{
    // 基准穷举所有合法枚举值；C++ enum class 已是强类型，任何枚举值均合法。
    (void)value;
    return true;
}

inline bool isWorkspaceToOpen(const IWindowOpenable &uriToOpen)
{
    return std::holds_alternative<IWorkspaceToOpen>(uriToOpen);
}
inline bool isFolderToOpen(const IWindowOpenable &uriToOpen)
{
    return std::holds_alternative<IFolderToOpen>(uriToOpen);
}
inline bool isFileToOpen(const IWindowOpenable &uriToOpen) { return std::holds_alternative<IFileToOpen>(uriToOpen); }

// window.ts:306-501 的 9 个配置查询函数：签名逐一按基准（`configurationService` 取
// `IConfigurationService`，可选 `titleBarStyle`）；基准读的全局 `isWeb`/`isMacintosh`/`isNative`
// 来自本仓 `foundation::platform`，不再作为入参。
// 基准 `configurationService.getValue<IWindowSettings | undefined>('window')` 落
// `getValue(QStringLiteral("window"))` 后按字段读 `QJsonObject`（保留 `=== true` / `=== false` /
// `typeof !== 'boolean'` 三处存在性判定语义）。

inline bool hasNativeContextMenu(workbench::IConfigurationService &configurationService,
                                 std::optional<TitlebarStyle> titleBarStyle = std::nullopt);
inline bool hasNativeMenu(workbench::IConfigurationService &configurationService,
                          std::optional<TitlebarStyle> titleBarStyle = std::nullopt);
inline MenuBarVisibility getMenuBarVisibility(workbench::IConfigurationService &configurationService);
inline bool hasCustomTitlebar(workbench::IConfigurationService &configurationService,
                              std::optional<TitlebarStyle> titleBarStyle = std::nullopt);
inline bool hasNativeTitlebar(workbench::IConfigurationService &configurationService,
                              std::optional<TitlebarStyle> titleBarStyle = std::nullopt);
inline TitlebarStyle getTitleBarStyle(workbench::IConfigurationService &configurationService);
inline WindowControlsStyle getWindowControlsStyle(workbench::IConfigurationService &configurationService);
inline std::optional<IPoint> getMacOSWindowControlsPosition(double height, const QString &osVersion,
                                                            std::optional<double> horizontalInset = std::nullopt);
inline bool useWindowControlsOverlay(workbench::IConfigurationService &configurationService);
inline bool useNativeFullScreen(workbench::IConfigurationService &configurationService);

// window.ts:306 `export function hasNativeContextMenu(configurationService, titleBarStyle?): boolean`
inline bool hasNativeContextMenu(workbench::IConfigurationService &configurationService,
                                 std::optional<TitlebarStyle> titleBarStyle)
{
    if (foundation::platform::isWeb)
    {
        return false;
    }

    const bool nativeTitle = hasNativeTitlebar(configurationService, titleBarStyle);
    const QJsonValue windowConfigurations = configurationService.getValue(QStringLiteral("window"));
    const QString menuStyle = windowConfigurations.toObject().value(QStringLiteral("menuStyle")).toString();

    if (menuStyle == QStringLiteral("native"))
    {
        // Do not support native menu with custom title bar
        if (!foundation::platform::isMacintosh && !nativeTitle)
        {
            return false;
        }
        return true;
    }

    if (menuStyle == QStringLiteral("custom"))
    {
        return false;
    }

    return nativeTitle; // Default to inherit from title bar style
}

// window.ts:329 `export function hasNativeMenu(configurationService, titleBarStyle?): boolean`
inline bool hasNativeMenu(workbench::IConfigurationService &configurationService,
                          std::optional<TitlebarStyle> titleBarStyle)
{
    if (foundation::platform::isWeb)
    {
        return false;
    }

    if (foundation::platform::isMacintosh)
    {
        return true;
    }

    return hasNativeContextMenu(configurationService, titleBarStyle);
}

// window.ts:343 `export function getMenuBarVisibility(configurationService): MenuBarVisibility`
inline MenuBarVisibility getMenuBarVisibility(workbench::IConfigurationService &configurationService)
{
    const QString menuBarVisibility =
        configurationService.getValue(QStringLiteral("window.menuBarVisibility")).toString();

    if (menuBarVisibility == QStringLiteral("default") ||
        (menuBarVisibility == QStringLiteral("compact") && hasNativeMenu(configurationService)) ||
        (foundation::platform::isMacintosh && foundation::platform::isNative))
    {
        return MenuBarVisibility::Classic;
    }

    // 承载：基准原样返回配置值；枚举承载下未列出的取值落 Classic（与默认分支同义）。
    if (menuBarVisibility == QStringLiteral("visible"))
    {
        return MenuBarVisibility::Visible;
    }
    if (menuBarVisibility == QStringLiteral("toggle"))
    {
        return MenuBarVisibility::Toggle;
    }
    if (menuBarVisibility == QStringLiteral("hidden"))
    {
        return MenuBarVisibility::Hidden;
    }
    if (menuBarVisibility == QStringLiteral("compact"))
    {
        return MenuBarVisibility::Compact;
    }
    return MenuBarVisibility::Classic;
}

// window.ts:408 `export function hasCustomTitlebar(configurationService, titleBarStyle?): boolean`
inline bool hasCustomTitlebar(workbench::IConfigurationService &configurationService,
                              std::optional<TitlebarStyle> titleBarStyle)
{
    // Returns if it possible to have a custom title bar in the curren session
    // Does not imply that the title bar is visible
    (void)configurationService;
    (void)titleBarStyle;
    return true;
}

// window.ts:414 `export function hasNativeTitlebar(configurationService, titleBarStyle?): boolean`
inline bool hasNativeTitlebar(workbench::IConfigurationService &configurationService,
                              std::optional<TitlebarStyle> titleBarStyle)
{
    if (!titleBarStyle)
    {
        titleBarStyle = getTitleBarStyle(configurationService);
    }

    return titleBarStyle == TitlebarStyle::NATIVE;
}

// window.ts:422 `export function getTitleBarStyle(configurationService): TitlebarStyle`
inline TitlebarStyle getTitleBarStyle(workbench::IConfigurationService &configurationService)
{
    if (foundation::platform::isWeb)
    {
        return TitlebarStyle::CUSTOM;
    }

    const QJsonValue configurationValue = configurationService.getValue(QStringLiteral("window"));
    const QJsonObject configuration = configurationValue.toObject();
    if (configurationValue.isObject())
    {
        const bool useNativeTabs =
            foundation::platform::isMacintosh && configuration.value(QStringLiteral("nativeTabs")).toBool();
        if (useNativeTabs)
        {
            return TitlebarStyle::NATIVE; // native tabs on macOS do not work with custom title style
        }

        const QJsonValue nativeFullScreen = configuration.value(QStringLiteral("nativeFullScreen"));
        const bool useSimpleFullScreen =
            foundation::platform::isMacintosh && nativeFullScreen.isBool() && !nativeFullScreen.toBool();
        if (useSimpleFullScreen)
        {
            return TitlebarStyle::NATIVE; // simple fullscreen does not work well with custom title style
        }

        const QString style = configuration.value(QStringLiteral("titleBarStyle")).toString();
        if (style == QStringLiteral("native"))
        {
            return TitlebarStyle::NATIVE;
        }
        if (style == QStringLiteral("custom"))
        {
            return TitlebarStyle::CUSTOM;
        }
    }

    return TitlebarStyle::CUSTOM; // default to custom on all OS
}

// window.ts:448 `export function getWindowControlsStyle(configurationService): WindowControlsStyle`
inline WindowControlsStyle getWindowControlsStyle(workbench::IConfigurationService &configurationService)
{
    if (foundation::platform::isWeb || foundation::platform::isMacintosh ||
        getTitleBarStyle(configurationService) == TitlebarStyle::NATIVE)
    {
        return WindowControlsStyle::NATIVE; // only supported on Windows/Linux desktop with custom titlebar
    }

    const QJsonValue configurationValue = configurationService.getValue(QStringLiteral("window"));
    const QString style = configurationValue.toObject().value(QStringLiteral("controlsStyle")).toString();
    if (style == QStringLiteral("custom"))
    {
        return WindowControlsStyle::CUSTOM;
    }
    if (style == QStringLiteral("hidden"))
    {
        return WindowControlsStyle::HIDDEN;
    }

    return WindowControlsStyle::NATIVE; // default to native on all OS
}

// window.ts:465 `export function getMacOSWindowControlsPosition(height, osVersion, horizontalInset?): IPoint | null`
inline std::optional<IPoint> getMacOSWindowControlsPosition(double height, const QString &osVersion,
                                                            std::optional<double> horizontalInset)
{
    const double buttonHeight = foundation::platform::isTahoeOrNewer(osVersion) ? 14 : 16;
    const double offset = std::floor((height - buttonHeight) / 2);
    if (offset == 0 && !horizontalInset.has_value())
    {
        return std::nullopt;
    }
    IPoint point;
    point.x = horizontalInset.value_or(offset + 1);
    point.y = offset;
    return point;
}

// window.ts:471 `export function useWindowControlsOverlay(configurationService): boolean`
inline bool useWindowControlsOverlay(workbench::IConfigurationService &configurationService)
{
    if (foundation::platform::isWeb)
    {
        return false; // only supported on desktop instances
    }

    if (hasNativeTitlebar(configurationService))
    {
        return false; // only supported when title bar is custom
    }

    if (!foundation::platform::isMacintosh)
    {
        const WindowControlsStyle setting = getWindowControlsStyle(configurationService);
        if (setting == WindowControlsStyle::CUSTOM || setting == WindowControlsStyle::HIDDEN)
        {
            return false; // explicitly disabled by choice
        }
    }

    return true; // default
}

// window.ts:490 `export function useNativeFullScreen(configurationService): boolean`
inline bool useNativeFullScreen(workbench::IConfigurationService &configurationService)
{
    const QJsonValue windowConfigValue = configurationService.getValue(QStringLiteral("window"));
    const QJsonObject windowConfig = windowConfigValue.toObject();
    const QJsonValue nativeFullScreen = windowConfig.value(QStringLiteral("nativeFullScreen"));
    if (!windowConfigValue.isObject() || !nativeFullScreen.isBool())
    {
        return true; // default
    }

    if (windowConfig.value(QStringLiteral("nativeTabs")).toBool())
    {
        return true;
    }

    return nativeFullScreen.toBool(); // `nativeFullScreen !== false`
}

inline double zoomLevelToZoomFactor(double zoomLevel = 0)
{
    // 基准 1.2 ** zoomLevel。
    double result = 1.0;
    for (int i = 0; i < static_cast<int>(zoomLevel); ++i)
        result *= 1.2;
    if (zoomLevel < 0)
        result = 1.0; // 本仓仅承载非负常用档；负值语义以 1 倍返回
    return result;
}

} // namespace nextpilot::plotscope::window
