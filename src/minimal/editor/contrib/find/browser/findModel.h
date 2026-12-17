#pragma once

// findModel.h —— 对位 VSCode `src/vs/editor/contrib/find/browser/findModel.ts`
// （1.148.0，commit 661626d0）的命令 id home。
//
// 基准出处：findModel.ts:60 `export const FIND_IDS = { … }` —— find 子系统 18 条命令 id
// 的唯一常量表（findController.ts / findWidget.ts 一律引用 `FIND_IDS.*`，字面量只此一处）。
// 本仓按仓内既有承载（见 editor/contrib/hover/browser/hoverActionIds.h）把对象字面量落成
// 同名扁平命名空间：命名空间名取基准文件基名，成员名逐字照 FIND_IDS 的键。
//
// 承载差异（登记）：
//   1. 基准 findModel.ts 的 `FindModelBoundToEditorModel` 等查找模型实现面，本仓由
//      editor/contrib/find/browser/findController.{h,cpp} 的 CommonFindController 承载
//      （见该文件的承载差异说明），本头只承载命令 id 常量表。

namespace nextpilot::plotscope::editor::findModel {

// 对位 findModel.ts:60 `export const FIND_IDS`（键顺序与取值逐字一致）。
inline const char *const StartFindAction = "actions.find";
inline const char *const StartFindWithSelection = "actions.findWithSelection";
inline const char *const StartFindWithArgs = "editor.actions.findWithArgs";
inline const char *const NextMatchFindAction = "editor.action.nextMatchFindAction";
inline const char *const PreviousMatchFindAction = "editor.action.previousMatchFindAction";
inline const char *const GoToMatchFindAction = "editor.action.goToMatchFindAction";
inline const char *const NextSelectionMatchFindAction = "editor.action.nextSelectionMatchFindAction";
inline const char *const PreviousSelectionMatchFindAction = "editor.action.previousSelectionMatchFindAction";
inline const char *const StartFindReplaceAction = "editor.action.startFindReplaceAction";
inline const char *const CloseFindWidgetCommand = "closeFindWidget";
inline const char *const ToggleCaseSensitiveCommand = "toggleFindCaseSensitive";
inline const char *const ToggleWholeWordCommand = "toggleFindWholeWord";
inline const char *const ToggleRegexCommand = "toggleFindRegex";
inline const char *const ToggleSearchScopeCommand = "toggleFindInSelection";
inline const char *const TogglePreserveCaseCommand = "togglePreserveCase";
inline const char *const ReplaceOneAction = "editor.action.replaceOne";
inline const char *const ReplaceAllAction = "editor.action.replaceAll";
inline const char *const SelectAllMatchesAction = "editor.action.selectAllMatches";

} // namespace nextpilot::plotscope::editor::findModel
