#pragma once

// 对位 VSCode `src/vs/base/common/uriTransformer.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `createRawURITransformer`（uriTransformer.ts:20）与 `createURITransformer`（:49）。
//
// 语言映射：基准 `createRawURITransformer` 返回对象字面量实现的 `IRawURITransformer`；
// C++ 的对象字面量对应 `IRawURITransformer` 的函数成员聚合初始化，三个成员与基准三个方法逐一对应，
// 不引入额外具名实现类。

#include "base/common/uri.h"
#include "base/common/uriIpc.h"

#include <QString>

#include <optional>

namespace nextpilot::plotscope::foundation {

// 对位 uriTransformer.ts:20 createRawURITransformer(remoteAuthority)。
// ```
// --------------------------------
// |    UI SIDE    |  AGENT SIDE  |
// |---------------|--------------|
// | vscode-remote | file         |
// | file          | vscode-local |
// --------------------------------
// ```
inline IRawURITransformer createRawURITransformer(const QString &remoteAuthority)
{
    return IRawURITransformer{
        // transformIncoming(uri)
        [](const UriParts &uri) -> UriParts {
            if (uri.scheme == QStringLiteral("vscode-remote"))
            {
                return UriParts{QStringLiteral("file"), std::nullopt, uri.path, uri.query, uri.fragment};
            }
            if (uri.scheme == QStringLiteral("file"))
            {
                return UriParts{QStringLiteral("vscode-local"), std::nullopt, uri.path, uri.query, uri.fragment};
            }
            return uri;
        },
        // transformOutgoing(uri)
        [remoteAuthority](const UriParts &uri) -> UriParts {
            if (uri.scheme == QStringLiteral("file"))
            {
                return UriParts{QStringLiteral("vscode-remote"), remoteAuthority, uri.path, uri.query, uri.fragment};
            }
            if (uri.scheme == QStringLiteral("vscode-local"))
            {
                return UriParts{QStringLiteral("file"), std::nullopt, uri.path, uri.query, uri.fragment};
            }
            return uri;
        },
        // transformOutgoingScheme(scheme)
        [](const QString &scheme) -> QString {
            if (scheme == QStringLiteral("file"))
            {
                return QStringLiteral("vscode-remote");
            }
            else if (scheme == QStringLiteral("vscode-local"))
            {
                return QStringLiteral("file");
            }
            return scheme;
        }};
}

// 对位 uriTransformer.ts:49 createURITransformer(remoteAuthority)。
inline URITransformer createURITransformer(const QString &remoteAuthority)
{
    return URITransformer(createRawURITransformer(remoteAuthority));
}

} // namespace nextpilot::plotscope::foundation
