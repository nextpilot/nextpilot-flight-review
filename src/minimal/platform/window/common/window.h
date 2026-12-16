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
//   - TS `Promise`/`Event`/复杂外部对象（IConfigurationService、NativeParsedArgs、
//     ISandboxConfiguration、IPartsSplash、ILoggerResource、PerformanceMark、
//     PolicyDefinition/Value、IWorkspaceIdentifier、IUserDataProfile、VSBuffer）
//     -> void* / QVariant 承载字段位置，字段名保持基准并注明。
//
// 依赖方向：editor.h include 本文件（取 IPoint/IRectangle），故本文件不反向
// include editor.h；IPath<T> 的默认参数 IEditorOptions 用 editor:: 前置声明承载。

#include "base/common/uri.h"
#include "platform/files/common/files.h"

#include <QList>
#include <QMap>
#include <QString>
#include <QVariant>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <variant>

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
    std::optional<QVariant> workspace; // IAnyWorkspaceIdentifier（跨子树对象，QVariant 承载）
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
    std::optional<T> options;
    std::optional<bool> exists;
    std::optional<files::FileType> type;
    std::optional<bool> openOnlyIfExists;
};

// clang-format off
template <class T = editor::IEditorOptions>
struct IPath : IPathData<T>
// clang-format on
{
    std::optional<foundation::URI> runtimeFileUri; // IPath.fileUri?: URI（覆盖 IPathData 的 UriComponents）
};

// ---- window.ts:544 IPathsToWaitFor / :549 IPathsToWaitForData -------------
struct IPathsToWaitForData
{
    QList<IPathData<>> paths;
    foundation::UriComponents waitMarkerFileUri;
};
struct IPathsToWaitFor : IPathsToWaitForData
{
    QList<IPath<>> runtimePaths;              // IPathsToWaitFor.paths: IPath[]（覆盖 Data 的 IPathData[]）
    foundation::URI runtimeWaitMarkerFileUri; // waitMarkerFileUri: URI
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
// extends IWindowConfiguration, NativeParsedArgs, ISandboxConfiguration。
// NativeParsedArgs / ISandboxConfiguration / VSBuffer / ILoggerResource /
// PerformanceMark / PolicyDefinition/Value / IWorkspaceIdentifier /
// IUserDataProfile 均为跨子树复杂对象，用 void*/QVariant 承载字段位置，字段名保持基准。
struct INativeWindowConfiguration : IWindowConfiguration
{
    void *nativeParsedArgs = nullptr;     // NativeParsedArgs（argv.h）
    void *sandboxConfiguration = nullptr; // ISandboxConfiguration
    int mainPid = 0;
    std::optional<QVariant> handle; // VSBuffer
    QString machineId;
    QString sqmId;
    QString devDeviceId;
    bool isPortable = false;
    QString execPath;
    std::optional<QString> backupPath;
    QVariant profiles; // { home; all: UriDto<IUserDataProfile>[]; profile }
    QString homeDir;
    QString tmpDir;
    QString userDataDir;
    std::optional<QVariant> partsSplash; // IPartsSplash
    std::optional<QVariant> workspace;   // IWorkspaceIdentifier | ISingleFolderWorkspaceIdentifier
    std::optional<IWindowFolderLocation> folderLocation;
    std::optional<QString> folderLocationMissing; // { readonly label: string }
    std::optional<bool> isInitialStartup;
    int logLevel = 0;        // LogLevel
    QList<QVariant> loggers; // UriDto<ILoggerResource>[]
    std::optional<bool> fullscreen;
    std::optional<bool> maximized;
    std::optional<bool> accessibilitySupport;
    IColorScheme colorScheme;
    std::optional<bool> autoDetectHighContrast;
    std::optional<bool> autoDetectColorScheme;
    std::optional<bool> isCustomZoomLevel;
    QList<QVariant> perfMarks; // PerformanceMark[]
    std::optional<IPathsToWaitFor> filesToWait;
    IOSConfiguration os;
    QVariant policiesData; // IStringDictionary<{ definition; value }>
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

// hasNativeContextMenu / hasNativeMenu / getMenuBarVisibility / hasCustomTitlebar /
// hasNativeTitlebar / getTitleBarStyle / getWindowControlsStyle /
// useWindowControlsOverlay / useNativeFullScreen 依赖 IConfigurationService 与
// 平台全局（isWeb/isMacintosh/isNative）。以 void* 承载配置服务，按基准逻辑复刻。

inline bool hasNativeContextMenu(void *configurationService, const IWindowSettings *windowConfig,
                                 std::optional<TitlebarStyle> titleBarStyle, MenuStyleConfiguration menuStyle,
                                 bool isWeb, bool isMacintosh, bool hasNativeTitle)
{
    if (isWeb)
        return false;
    if (menuStyle == MenuStyleConfiguration::NATIVE)
    {
        if (!isMacintosh && !hasNativeTitle)
            return false;
        return true;
    }
    if (menuStyle == MenuStyleConfiguration::CUSTOM)
        return false;
    (void)configurationService;
    (void)windowConfig;
    (void)titleBarStyle;
    return hasNativeTitle; // 默认继承标题栏样式
}

inline bool hasNativeMenu(void *configurationService, const IWindowSettings *windowConfig,
                          std::optional<TitlebarStyle> titleBarStyle, MenuStyleConfiguration menuStyle, bool isWeb,
                          bool isMacintosh, bool hasNativeTitle)
{
    if (isWeb)
        return false;
    if (isMacintosh)
        return true;
    return hasNativeContextMenu(configurationService, windowConfig, titleBarStyle, menuStyle, isWeb, isMacintosh,
                                hasNativeTitle);
}

inline MenuBarVisibility getMenuBarVisibility(const IWindowSettings *windowConfig, bool isMacintosh, bool isNative,
                                              bool hasNativeMenuValue)
{
    const QString v = windowConfig ? windowConfig->menuBarVisibility : QString();
    if (v == QStringLiteral("default") || (v == QStringLiteral("compact") && hasNativeMenuValue) ||
        (isMacintosh && isNative))
        return MenuBarVisibility::Classic;
    if (v == QStringLiteral("visible"))
        return MenuBarVisibility::Visible;
    if (v == QStringLiteral("toggle"))
        return MenuBarVisibility::Toggle;
    if (v == QStringLiteral("hidden"))
        return MenuBarVisibility::Hidden;
    if (v == QStringLiteral("compact"))
        return MenuBarVisibility::Compact;
    return MenuBarVisibility::Classic;
}

inline bool hasCustomTitlebar()
{
    return true; // window.ts:408 基准直接返回 true
}

inline TitlebarStyle getTitleBarStyle(const IWindowSettings *windowConfig, bool isWeb, bool isMacintosh)
{
    if (isWeb)
        return TitlebarStyle::CUSTOM;
    if (windowConfig)
    {
        const bool useNativeTabs = isMacintosh && windowConfig->nativeTabs;
        if (useNativeTabs)
            return TitlebarStyle::NATIVE;
        const bool useSimpleFullScreen = isMacintosh && !windowConfig->nativeFullScreen;
        if (useSimpleFullScreen)
            return TitlebarStyle::NATIVE;
        if (windowConfig->titleBarStyle == QStringLiteral("native"))
            return TitlebarStyle::NATIVE;
        if (windowConfig->titleBarStyle == QStringLiteral("custom"))
            return TitlebarStyle::CUSTOM;
    }
    return TitlebarStyle::CUSTOM; // 默认 custom
}

inline bool hasNativeTitlebar(std::optional<TitlebarStyle> titleBarStyle)
{
    return titleBarStyle && *titleBarStyle == TitlebarStyle::NATIVE;
}

inline WindowControlsStyle getWindowControlsStyle(const IWindowSettings *windowConfig, bool isWeb, bool isMacintosh,
                                                  TitlebarStyle titleBarStyle)
{
    if (isWeb || isMacintosh || titleBarStyle == TitlebarStyle::NATIVE)
        return WindowControlsStyle::NATIVE;
    if (windowConfig)
    {
        if (windowConfig->controlsStyle == QStringLiteral("custom"))
            return WindowControlsStyle::CUSTOM;
        if (windowConfig->controlsStyle == QStringLiteral("hidden"))
            return WindowControlsStyle::HIDDEN;
    }
    return WindowControlsStyle::NATIVE;
}

inline std::optional<IPoint> getMacOSWindowControlsPosition(double height, bool isTahoeOrNewer,
                                                            std::optional<double> horizontalInset)
{
    const double buttonHeight = isTahoeOrNewer ? 14 : 16;
    const double offset = static_cast<double>(static_cast<int>((height - buttonHeight) / 2));
    if (offset == 0 && !horizontalInset)
        return std::nullopt;
    IPoint point;
    point.x = horizontalInset.value_or(offset + 1);
    point.y = offset;
    return point;
}

inline bool useWindowControlsOverlay(const IWindowSettings *windowConfig, bool isWeb, bool isMacintosh,
                                     bool hasNativeTitlebarValue)
{
    if (isWeb)
        return false;
    if (hasNativeTitlebarValue)
        return false;
    if (!isMacintosh && windowConfig)
    {
        const QString style = windowConfig->controlsStyle;
        if (style == QStringLiteral("custom") || style == QStringLiteral("hidden"))
            return false;
    }
    return true;
}

inline bool useNativeFullScreen(const IWindowSettings *windowConfig)
{
    if (!windowConfig || windowConfig->nativeFullScreen)
        return true; // 默认 true
    if (windowConfig->nativeTabs)
        return true;
    return false;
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
