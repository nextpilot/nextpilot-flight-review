#pragma once

// 对位 VSCode `src/vs/base/common/uuid.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`isUUID`（uuid.ts:9）、`generateUuid`（uuid.ts:13-65）、`prefixedUuid`（uuid.ts:68）。
//
// 承载差异（如实标注）：基准用 `crypto.randomUUID()`（不可用时回落 `crypto.getRandomValues`
// 自己拼 v4），C++ 用 `QUuid::createUuid()` 承载——同为 RFC 4122 v4（含版本位 0x40 与变体位 0x80），
// 输出格式为无花括号的 8-4-4-4-12 小写串，与基准 `toString()` 一致。

#include <QRegularExpression>
#include <QString>
#include <QUuid>

namespace nextpilot::plotscope::base {

namespace uuidDetail {

// uuid.ts:7 `const _UUIDPattern = /^[0-9a-f]{8}-...$/i`
inline const QRegularExpression &uuidPattern()
{
    static const QRegularExpression pattern(
        QStringLiteral("^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$"),
        QRegularExpression::CaseInsensitiveOption);
    return pattern;
}

} // namespace uuidDetail

// uuid.ts:9 `export function isUUID(value: string): boolean`
inline bool isUUID(const QString &value) { return uuidDetail::uuidPattern().match(value).hasMatch(); }

// uuid.ts:13 `export const generateUuid = (function (): () => string { ... })()`
inline QString generateUuid() { return QUuid::createUuid().toString(QUuid::WithoutBraces); }

// uuid.ts:68 `export function prefixedUuid(namespace: string): string`——Namespace should be 3 letters, e.g. `abc-<uuid>`.
inline QString prefixedUuid(const QString &ns) { return ns + QStringLiteral("-") + generateUuid(); }

} // namespace nextpilot::plotscope::base
