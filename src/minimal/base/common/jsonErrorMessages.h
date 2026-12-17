#pragma once

// 对位 VSCode `src/vs/base/common/jsonErrorMessages.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 搬入：`getParseErrorMessage`（:12）。
//
// 承载差异（如实标注）：基准经 `localize('error.xxx', '...')` 取串，本仓尚无 nls 承载（全仓无 nls.h），
// 故消息直接使用基准的英文原文；接入 nls 后改为 localize 键 + 原文。

#include "base/common/json.h"

namespace nextpilot::plotscope::base {

// jsonErrorMessages.ts:12 `export function getParseErrorMessage(errorCode: ParseErrorCode): string`
inline QString getParseErrorMessage(ParseErrorCode errorCode)
{
    switch (errorCode)
    {
        case ParseErrorCode::InvalidSymbol: return QStringLiteral("Invalid symbol");
        case ParseErrorCode::InvalidNumberFormat: return QStringLiteral("Invalid number format");
        case ParseErrorCode::PropertyNameExpected: return QStringLiteral("Property name expected");
        case ParseErrorCode::ValueExpected: return QStringLiteral("Value expected");
        case ParseErrorCode::ColonExpected: return QStringLiteral("Colon expected");
        case ParseErrorCode::CommaExpected: return QStringLiteral("Comma expected");
        case ParseErrorCode::CloseBraceExpected: return QStringLiteral("Closing brace expected");
        case ParseErrorCode::CloseBracketExpected: return QStringLiteral("Closing bracket expected");
        case ParseErrorCode::EndOfFileExpected: return QStringLiteral("End of file expected");
        default: return QStringLiteral("");
    }
}

} // namespace nextpilot::plotscope::base
