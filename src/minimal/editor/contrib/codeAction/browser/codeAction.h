#pragma once

// codeAction.h —— 对位 VSCode `editor/contrib/codeAction/browser/codeAction.ts`
// + `codeActionModel.ts`（1.148.0）。
//
// 基准出处：codeAction.ts :30 命令 id 常量（codeActionCommandId 等 9 项）、:100
// getCodeActions（filter/notebook 排除 + provider 并行收集 + documentation 面）、
// :265 applyCodeAction（edit 应用）、codeActionModel.ts :120 CodeActionModel
// （activeCodeActions 状态 + trigger 语义）。
//
// 载体差异（登记）：
//   1. lightBulbWidget 灯泡呈现 → 同目录 lightBulbWidget.{h,cpp} 承载（E1-C2 gap
//      清理补录，点击 → QMenu 快速修复面）；codeActionMenu/codeActionKeybindingResolver
//      键位解析面随 workbench 拉起（语义登记）。
//   2. progress 报告（:130 progress.report(provider)）不承载（同步承载无进度点）。
//   3. applyCodeAction 的 SignalSound/AudioCue 与 telemetry 不承载（载体 gap）。

#include <QList>
#include <QString>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

namespace codeAction {
// 对位 codeAction.ts :30-38 命令 id 常量。
inline const char *const codeActionCommandId = "editor.action.codeAction";
inline const char *const quickFixCommandId = "editor.action.quickFix";
inline const char *const autoFixCommandId = "editor.action.autoFix";
inline const char *const refactorCommandId = "editor.action.refactor";
inline const char *const refactorPreviewCommandId = "editor.action.refactor.preview";
inline const char *const sourceActionCommandId = "editor.action.sourceAction";
inline const char *const organizeImportsCommandId = "editor.action.organizeImports";
inline const char *const fixAllCommandId = "editor.action.fixAll";
} // namespace codeAction

// 对位 codeAction.ts CodeActionItem（action + provider 对）。
struct CodeActionItem
{
    CodeAction action;
};

// 对位 codeAction.ts CodeActionSet（收集结果 + valid 记账）。
struct CodeActionSet
{
    QList<CodeActionItem> actions;
};

// 对位 codeAction.ts CodeActionFilter（include/excludes/excludeKeyboardShortcuts）。
struct CodeActionFilter
{
    QString include; // CodeActionKind 值串（空 = 不限）
    QList<QString> excludes;
};

// 对位 codeAction.ts :100 getCodeActions：provider 全量收集 → filtersAction 过滤
// （notebook 类排除 = Auto 触发语义 :128-131）。
CodeActionSet getCodeActions(scintillaeditor::ScintillaEditorWidget *editor, const Range &range,
                             CodeActionTriggerType trigger, const CodeActionFilter &filter);

// 对位 codeAction.ts :265 applyCodeAction：edit 应用（单文档 TextEdit[]，undo 单组——
// formattingEdit 同款算法，登记载体差异同 format）。
bool applyCodeAction(scintillaeditor::ScintillaEditorWidget *editor, const CodeAction &action);

// 对位 codeAction.ts :860-900 filtersAction（kind 包含/排除语义）。
bool filtersAction(const CodeActionFilter &filter, const CodeAction &action);

} // namespace nextpilot::plotscope::editor
