#pragma once

// format.h —— 对位 VSCode `editor/contrib/format/browser/format.ts` + `formattingEdit.ts`
// + `formatActions.ts`（1.148.0）。
//
// 基准出处：formattingEdit.ts :38 EditingState/:68 executeFormatDocumentProvider/
// :110 executeFormatRangeProvider（TextEdit[] 应用算法）；formatActions.ts :214
// FormatDocumentAction('editor.action.formatDocument') / :246 FormatSelectionAction
// ('editor.action.formatSelection')，注册 :289-290；format.ts :66 alertFormattingEditFailure/
// :75 NoProviderError（无 provider 报警面）。
//
// 载体差异（登记）：
//   1. TextEdit 应用走 ScintillaEditUtil（SCI 目标范围替换），undo 单组承载
//      （基准 executeEdits undo stop 语义同构）。
//   2. 基准无 provider 时 alertFormattingEditFailure（NotificationService 弹窗）；
//      本仓 editor 层无 notifications 服务——静默返回 false，呈现面由 workbench
//      命令结果承载（载体差异，notifications 面随 workbench 拉起）。
//   3. 选区格式化的 minimumFormattingRange 裁剪逻辑（formatActions.ts :260）按基准
//      语义：无选区 → 光标行。

#include "editor/browser/editorExtensions.h"
#include "editor/common/core/range.h"
#include "editor/common/model.h"

#include <QVariant>
#include <functional>
#include <memory>
#include <vector>

namespace nextpilot::plotscope::editor {

// 对位 FormattingKind（format.ts:72 const enum）。
enum class FormattingKind
{
    File = 1,      // :73
    Selection = 2, // :74
};

// 对位 FormattingMode（format.ts:77 const enum）。
enum class FormattingMode
{
    Explicit = 1, // :78
    Silent = 2,   // :79
};

// 对位 IFormattingEditProviderSelector（format.ts:82）：泛型函数接口。
// formatter 数组 + document + mode + kind → 选中的 provider（本仓以 QVariant 承载 provider）。
using IFormattingEditProviderSelector =
    std::function<QVariant(const std::vector<QVariant> &, ITextModel *, FormattingMode, FormattingKind)>;

// 对位 FormattingConflicts（format.ts:86）：格式化 provider 冲突选择器注册表。
class FormattingConflicts
{
public:
    // 对位 setFormatterSelector（:90）：注册选择器，返回 disposable。
    static std::unique_ptr<base::IDisposable> setFormatterSelector(IFormattingEditProviderSelector selector);
    // 对位 select（:95）：取首个选择器从 formatter 中选 provider。
    static QVariant select(const std::vector<QVariant> &formatter, ITextModel *document, FormattingMode mode,
                           FormattingKind kind);
};

// 对位 formattingEdit.ts executeFormatDocumentProvider：取 provider → 应用 TextEdit[]。
// 返回是否成功（无 provider false）。
bool executeFormatDocumentProvider(scintillaeditor::ScintillaEditorWidget *editor);
// 对位 formattingEdit.ts executeFormatRangeProvider。
bool executeFormatRangeProvider(scintillaeditor::ScintillaEditorWidget *editor, const core::Range &range);

// 对位 languages.ts OnTypeFormattingEditProvider 消费面 + format.ts :66 调度：
// charAdded 挂点 → OnTypeFormatting provider 编辑应用；
// 无 provider 时换行走基本 autoIndent（缩进继承 + 括号加深，基准语言配置默认面）。
// 返回是否发生编辑。
bool triggerOnTypeFormatting(scintillaeditor::ScintillaEditorWidget *editor, QChar ch);

} // namespace nextpilot::plotscope::editor
