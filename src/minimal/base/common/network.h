/*---------------------------------------------------------------------------------------------
 *  Copyright (c) Microsoft Corporation. All rights reserved.
 *  Licensed under the MIT License. See License.txt in the project root for license information.
 *--------------------------------------------------------------------------------------------*/

// 对位基准 src/vs/base/common/network.ts（VSCode 661626d0）。
//
// 承载取舍（凡未承载者均给出宿主事实，不引入基准以外的名字）：
//  - Schemas：一组 scheme 字符串常量，逐条承载。
//  - matchesScheme / matchesSomeScheme：基准入参是 `URI | string`，靠 URI.isUri 分派；
//    C++ 以两个重载承载同一分派语义。
//  - RemoteAuthoritiesImpl / RemoteAuthorities：桌面宿主同样按 authority 重写远端资源 URI，
//    逐成员承载。基准内联对象字面量 `{ quality?: string; commit?: string }` 以 QVariantMap 承载。
//  - getServerProductSegment：同上。
//  - AppResourcePath：纯 TS 模板字面量类型（编译期约束），无运行期承载。
//  - builtinExtensionsPath / nodeModulesPath / nodeModulesAsarPath / nodeModulesAsarUnpackedPath、
//    AGENTS_AUTHORITY / VSCODE_AUTHORITY：字符串常量，逐条承载。
//  - BrowserUriProvider / FileAccessImpl / FileAccess：浏览器宿主专属（globalThis._VSCODE_FILE_ROOT、
//    webWorkerOrigin、vscode-file 协议传输），本仓为 Qt 桌面宿主且无该协议栈，不承载。
//  - CacheControlheaders / DocumentPolicyheaders：Object.freeze 的只读头表，以 const 容器承载；
//    基准拼写 CacheControlheaders（小写 h）原样保留。
//  - COI：跨源隔离头 + URLSearchParams + globalThis.crossOriginIsolated，属浏览器宿主事实，不承载。
//  - encodeURIComponent：本仓无同名承载，直接用 QUrl::toPercentEncoding（差异：后者额外编码
//    ! ' ( ) *）。

#pragma once

#include "errors.h"
#include "path.h"
#include "platform.h"
#include "strings.h"
#include "uri.h"

#include <QtCore/QString>
#include <QtCore/QUrl>
#include <QtCore/QVariantMap>

#include <functional>
#include <initializer_list>
#include <map>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

// 基准中 URI / UriComponents / platform 均在 foundation 命名空间；本文件按 base 内既有惯例引入。
using foundation::URI;
using foundation::UriComponents;
namespace platform = foundation::platform;

// 对位基准 network.ts:15-176 Schemas。
namespace Schemas {

// 对位基准 inMemory：只存在于内存、在服务器上没有对应物的模型的 schema。
inline const QString inMemory = QStringLiteral("inmemory");
// 对位基准 vscode：设置文件的 schema。
inline const QString vscode = QStringLiteral("vscode");
// 对位基准 internal：内部私有文件的 schema（值为 'private'）。
inline const QString internal = QStringLiteral("private");
// 对位基准 walkThrough：演练文档。
inline const QString walkThrough = QStringLiteral("walkThrough");
// 对位基准 walkThroughSnippet：内嵌代码片段。
inline const QString walkThroughSnippet = QStringLiteral("walkThroughSnippet");
inline const QString vscodeOnboardingSample = QStringLiteral("vscode-onboarding-sample");
inline const QString http = QStringLiteral("http");
inline const QString https = QStringLiteral("https");
inline const QString file = QStringLiteral("file");
inline const QString mailto = QStringLiteral("mailto");
inline const QString untitled = QStringLiteral("untitled");
inline const QString data = QStringLiteral("data");
inline const QString command = QStringLiteral("command");
inline const QString vscodeRemote = QStringLiteral("vscode-remote");
inline const QString vscodeRemoteResource = QStringLiteral("vscode-remote-resource");
inline const QString vscodeManagedRemoteResource = QStringLiteral("vscode-managed-remote-resource");
inline const QString vscodeUserData = QStringLiteral("vscode-userdata");
inline const QString vscodeCustomEditor = QStringLiteral("vscode-custom-editor");
inline const QString vscodeWindowCanvas = QStringLiteral("vscode-window-canvas");
inline const QString vscodeNotebookCell = QStringLiteral("vscode-notebook-cell");
inline const QString vscodeNotebookCellMetadata = QStringLiteral("vscode-notebook-cell-metadata");
inline const QString vscodeNotebookCellMetadataDiff = QStringLiteral("vscode-notebook-cell-metadata-diff");
inline const QString vscodeNotebookCellOutput = QStringLiteral("vscode-notebook-cell-output");
inline const QString vscodeNotebookCellOutputDiff = QStringLiteral("vscode-notebook-cell-output-diff");
inline const QString vscodeNotebookMetadata = QStringLiteral("vscode-notebook-metadata");
inline const QString vscodeInteractiveInput = QStringLiteral("vscode-interactive-input");
inline const QString vscodeSettings = QStringLiteral("vscode-settings");
inline const QString vscodeWorkspaceTrust = QStringLiteral("vscode-workspace-trust");
inline const QString vscodeTerminal = QStringLiteral("vscode-terminal");
// 对位基准 vscodeImageCarousel：图片轮播编辑器的 schema。
inline const QString vscodeImageCarousel = QStringLiteral("vscode-image-carousel");
// 对位基准 vscodeChatCodeBlock：聊天中代码块的 schema。
inline const QString vscodeChatCodeBlock = QStringLiteral("vscode-chat-code-block");
// 对位基准 vscodeChatCodeCompareBlock：聊天中对比块左侧（LHS）的 schema。
inline const QString vscodeChatCodeCompareBlock = QStringLiteral("vscode-chat-code-compare-block");
// 对位基准 vscodeChatEditor：聊天输入编辑器的 schema。
inline const QString vscodeChatEditor = QStringLiteral("vscode-chat-editor");
// 对位基准 vscodeChatInput：聊天输入部件（值为 'chatSessionInput'）。
inline const QString vscodeChatInput = QStringLiteral("chatSessionInput");
// 对位基准 sessionsChatInput：Agents 窗口新会话编辑器的 schema（值为 'sessions-chat'）。
inline const QString sessionsChatInput = QStringLiteral("sessions-chat");
// 对位基准 vscodeLocalChatSession：本地聊天会话内容（值为 'vscode-chat-session'）。
inline const QString vscodeLocalChatSession = QStringLiteral("vscode-chat-session");
// 对位基准 vscodeChatResponseResource：聊天响应或附件所拥有的只读资源。
inline const QString vscodeChatResponseResource = QStringLiteral("vscode-chat-response-resource");
// 对位基准 agentHostTerminal：Agent Host 终端通道（值为 'agenthost-terminal'）。
inline const QString agentHostTerminal = QStringLiteral("agenthost-terminal");
// 对位基准 vscodeChatTerminalOutput：订阅式 Agent Host 终端输出编辑器。
inline const QString vscodeChatTerminalOutput = QStringLiteral("vscode-chat-terminal-output");
// 对位基准 webviewPanel：内部使用、未与资源关联的 webview（即非自定义编辑器）。
inline const QString webviewPanel = QStringLiteral("webview-panel");
// 对位基准 vscodeWebview：加载 webview 包装 html 与脚本的 schema。
inline const QString vscodeWebview = QStringLiteral("vscode-webview");
// 对位基准 vscodeBrowser：使用 WebContentsView 的集成浏览器页签。
inline const QString vscodeBrowser = QStringLiteral("vscode-browser");
// 对位基准 extension：扩展页面。
inline const QString extension = QStringLiteral("extension");
// 对位基准 vscodeFileResource：替代 file schema、经自定义协议处理器加载文件（仅桌面）。
inline const QString vscodeFileResource = QStringLiteral("vscode-file");
// 对位基准 tmp：临时资源。
inline const QString tmp = QStringLiteral("tmp");
// 对位基准 vsls：Live Share。
inline const QString vsls = QStringLiteral("vsls");
// 对位基准 git：内置 git 扩展用于特定修订版本上的资源。
inline const QString git = QStringLiteral("git");
// 对位基准 vscodeSourceControl：源代码管理提交输入框的文本文档（值为 'vscode-scm'）。
inline const QString vscodeSourceControl = QStringLiteral("vscode-scm");
// 对位基准 commentsInput：创建评论的输入框（值为 'comment'）。
inline const QString commentsInput = QStringLiteral("comment");
// 对位基准 codeSetting：发行说明中设置的特殊渲染。
inline const QString codeSetting = QStringLiteral("code-setting");
// 对位基准 outputChannel：输出面板资源。
inline const QString outputChannel = QStringLiteral("output");
// 对位基准 accessibleView：无障碍视图。
inline const QString accessibleView = QStringLiteral("accessible-view");
// 对位基准 chatEditingSnapshotScheme：聊天编辑快照。
inline const QString chatEditingSnapshotScheme = QStringLiteral("chat-editing-snapshot-text-model");
inline const QString chatEditingModel = QStringLiteral("chat-editing-text-model");
// 对位基准 copilotPr：copilot agent 会话中多文件 diff 的渲染。
inline const QString copilotPr = QStringLiteral("copilot-pr");

} // namespace Schemas

// 对位基准 network.ts:188 matchesScheme(target, scheme)。
// 基准以 URI.isUri 分派 `URI | string`，C++ 以重载承载。
inline bool matchesScheme(const URI &target, const QString &scheme)
{
    return foundation::strings::equalsIgnoreCase(target.scheme(), scheme);
}

// 对位基准 matchesScheme 的 string 分支：startsWithIgnoreCase(target, scheme + ':')。
inline bool matchesScheme(const QString &target, const QString &scheme)
{
    return foundation::strings::startsWithIgnoreCase(target, scheme + QLatin1Char(':'));
}

// 对位基准 network.ts:196 matchesSomeScheme(target, ...schemes)。
inline bool matchesSomeScheme(const URI &target, std::initializer_list<QString> schemes)
{
    for (const QString &scheme : schemes)
    {
        if (matchesScheme(target, scheme))
        {
            return true;
        }
    }
    return false;
}

// 对位基准 matchesSomeScheme 的 string 分支。
inline bool matchesSomeScheme(const QString &target, std::initializer_list<QString> schemes)
{
    for (const QString &scheme : schemes)
    {
        if (matchesScheme(target, scheme))
        {
            return true;
        }
    }
    return false;
}

// 对位基准 network.ts:201 connectionTokenCookieName。
inline const QString connectionTokenCookieName = QStringLiteral("vscode-tkn");
// 对位基准 network.ts:202 connectionTokenQueryName。
inline const QString connectionTokenQueryName = QStringLiteral("tkn");

// 对位基准 getServerProductSegment 在类后定义，类内 setServerRootPath 需要它，故先声明。
inline QString getServerProductSegment(const QVariantMap &product);

// 对位基准 network.ts:204-273 RemoteAuthoritiesImpl。
class RemoteAuthoritiesImpl
{
public:
    void setPreferredWebSchema(const QString &schema) { m_preferredWebSchema = schema; }

    void setDelegate(std::function<URI(const URI &)> delegate) { m_delegate = std::move(delegate); }

    void setServerRootPath(const QVariantMap &product, const std::optional<QString> &serverBasePath)
    {
        m_serverRootPath = foundation::path::posix.join(
            std::vector<QString>{serverBasePath.value_or(QStringLiteral("/")), getServerProductSegment(product)});
    }

    QString getServerRootPath() const { return m_serverRootPath; }

    QString getPreferredWebSchema() const { return m_preferredWebSchema; }

    void set(const QString &authority, const QString &host, int port)
    {
        m_hosts[authority] = host;
        m_ports[authority] = port;
    }

    void setConnectionToken(const QString &authority, const QString &connectionToken)
    {
        m_connectionTokens[authority] = connectionToken;
    }

    URI rewrite(const URI &uri) const
    {
        if (m_delegate)
        {
            try
            {
                return m_delegate(uri);
            }
            catch (const std::exception &err)
            {
                foundation::onUnexpectedExternalError(err);
                return uri;
            }
        }
        const QString authority = uri.authority();
        const auto hostIt = m_hosts.find(authority);
        QString host = hostIt != m_hosts.end() ? hostIt->second : QString();
        // IPv6 字面量需要方括号；已带方括号的不再包一层。
        if (!host.isEmpty() && host.indexOf(QLatin1Char(':')) != -1 && host.indexOf(QLatin1Char('[')) == -1)
        {
            host = QStringLiteral("[") + host + QStringLiteral("]");
        }
        const auto portIt = m_ports.find(authority);
        const std::optional<int> port = portIt != m_ports.end() ? std::optional<int>(portIt->second) : std::nullopt;
        const auto tokenIt = m_connectionTokens.find(authority);
        const std::optional<QString> connectionToken =
            tokenIt != m_connectionTokens.end() ? std::optional<QString>(tokenIt->second) : std::nullopt;
        QString query = QStringLiteral("path=") + QUrl::toPercentEncoding(uri.path());
        if (connectionToken.has_value())
        {
            query += QStringLiteral("&") + connectionTokenQueryName + QStringLiteral("=") +
                     QUrl::toPercentEncoding(*connectionToken);
        }
        // 基准模板 `authority: \`${host}:${port}\``：port 未登记时字面产出 "undefined"，此处如实沿用。
        const QString authorityWithPort =
            host + QStringLiteral(":") + (port.has_value() ? QString::number(*port) : QStringLiteral("undefined"));
        return URI::from(UriComponents{platform::isWeb ? m_preferredWebSchema : Schemas::vscodeRemoteResource,
                                       authorityWithPort, _remoteResourcesPath(), query, std::nullopt});
    }

private:
    // 对位基准 private getter `_remoteResourcesPath`：本仓访问器属性一律落成同名无参方法。
    QString _remoteResourcesPath() const
    {
        return foundation::path::posix.join(std::vector<QString>{m_serverRootPath, Schemas::vscodeRemoteResource});
    }

    std::map<QString, QString> m_hosts;
    std::map<QString, int> m_ports;
    std::map<QString, QString> m_connectionTokens;
    QString m_preferredWebSchema = QStringLiteral("http");
    std::function<URI(const URI &)> m_delegate;
    QString m_serverRootPath = QStringLiteral("/");
};

// 对位基准 network.ts:275 `export const RemoteAuthorities = new RemoteAuthoritiesImpl()`。
inline RemoteAuthoritiesImpl RemoteAuthorities;

// 对位基准 network.ts:274 getServerProductSegment(product)。
inline QString getServerProductSegment(const QVariantMap &product)
{
    const QString quality = product.contains(QStringLiteral("quality"))
                                ? product.value(QStringLiteral("quality")).toString()
                                : QStringLiteral("oss");
    const QString commit = product.contains(QStringLiteral("commit"))
                               ? product.value(QStringLiteral("commit")).toString()
                               : QStringLiteral("dev");
    return quality + QStringLiteral("-") + commit;
}

// 对位基准 network.ts:294-298 内置扩展与 node_modules 的资源路径。
inline const QString builtinExtensionsPath = QStringLiteral("vs/../../extensions");
inline const QString nodeModulesPath = QStringLiteral("vs/../../node_modules");
inline const QString nodeModulesAsarPath = QStringLiteral("vs/../../node_modules.asar");
inline const QString nodeModulesAsarUnpackedPath = QStringLiteral("vs/../../node_modules.asar.unpacked");

// 对位基准 network.ts:300-301 authority 常量。
inline const QString AGENTS_AUTHORITY = QStringLiteral("agents");
inline const QString VSCODE_AUTHORITY = QStringLiteral("vscode-app");

// 对位基准 network.ts:441-447 CacheControlheaders / DocumentPolicyheaders。
inline const std::map<QString, QString> CacheControlheaders = {
    {QStringLiteral("Cache-Control"), QStringLiteral("no-cache, no-store")}};

inline const std::map<QString, QString> DocumentPolicyheaders = {
    {QStringLiteral("Document-Policy"), QStringLiteral("include-js-call-stacks-in-crash-reports")}};

} // namespace nextpilot::plotscope::base
