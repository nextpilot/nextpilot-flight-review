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

#include "editor/common/core/selection.h"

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

// 对位 ICodeEditorViewState（editorCommon.ts）：编辑器视口快照。基准含选区、首可见行
// 与横向滚动等字段，本仓承载选区与纵向首可见行两元。
struct ICodeEditorViewState
{
    core::Selection selection;
    int firstVisibleLine = 0;
};

// 对位 ScrollType（editorCommon.ts:32）：revealRange 等滚动动作的平滑度。
// 基准是 const enum，取值按声明顺序；本仓只区分平滑与立即两档。
enum class ScrollType
{
    Smooth = 0,
    Immediate = 1
};

// 对位 IEditorContribution（editorCommon.ts:583）：编辑器贡献生命周期契约——
// 贡献的生命周期绑定到具体编辑器实例，随编辑器销毁/切换文档而终结。
// 基准由 Disposable 基类承载 dispose；C++ 承载为纯虚契约，各贡献实现真实清理。
class IEditorContribution
{
public:
    virtual ~IEditorContribution() = default;
    // 对位 dispose()（editorCommon.ts:587）：撤销订阅、清装饰、置空宿主引用。幂等。
    virtual void dispose() = 0;
};

} // namespace nextpilot::plotscope::editor
