#pragma once

// 对位 VSCode src/vs/editor/common/editorCommon.ts 的 Handler / TypePayload /
// ReplacePreviousCharPayload（本仓只落 Handler，payload 由 QVariantMap 承载）。
// C++ 承载：const enum 的字符串值 → 一组 QString 常量（值逐字对齐，不做大小写/前缀改造）。
//   Handler.CompositionStart       = 'compositionStart'（editorCommon.ts:751）
//   Handler.CompositionEnd         = 'compositionEnd'
//   Handler.Type                   = 'type'
//   Handler.ReplacePreviousChar    = 'replacePreviousChar'
//   Handler.CompositionType        = 'compositionType'
//   Handler.Paste                  = 'paste'
//   Handler.Cut                    = 'cut'

#include <QString>

namespace nextpilot::plotscope::editor {

// 对位 Handler（editorCommon.ts:750）：ICodeEditor.trigger 的 handlerId 取值集合。
namespace Handler {
inline const QString CompositionStart = QStringLiteral("compositionStart");
inline const QString CompositionEnd = QStringLiteral("compositionEnd");
inline const QString Type = QStringLiteral("type");
inline const QString ReplacePreviousChar = QStringLiteral("replacePreviousChar");
inline const QString CompositionType = QStringLiteral("compositionType");
inline const QString Paste = QStringLiteral("paste");
inline const QString Cut = QStringLiteral("cut");
} // namespace Handler

} // namespace nextpilot::plotscope::editor
