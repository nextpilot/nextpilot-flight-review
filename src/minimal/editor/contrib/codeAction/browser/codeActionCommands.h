#pragma once

// codeActionCommands.h —— 对位 VSCode
// `editor/contrib/codeAction/browser/codeActionCommands.ts`（1.148.0）。
//
// 基准出处：QuickFixAction（:69 quickFixCommandId，"Quick Fix..."）、CodeActionCommand
// （:97 codeActionCommandId，argsSchema kind/apply/preferred）、RefactorAction（:133，
// "Refactor..."）、SourceAction（:183，"Source Action..."）、OrganizeImportsAction（:226，
// "Organize Imports"）、FixAllAction（:254，"Fix All"）、AutoFixAction（:274，
// "Auto Fix..."）、triggerCodeActionsForEditorSelection（:58 —— controller 手动触发）、
// CodeActionController（codeActionController.ts :47 manualTriggerAtCurrentPosition），
// 注册段（:460-540 registerEditorCommand/registerAction2）。
//
// 载体差异（登记）：
//   1. CodeActionMenu/codeActionMenu.ts 动作菜单呈现与 apply:First/IfSingle 的用户确认
//      面不承载——autoApply 语义收敛为"应用唯一命中"（IfSingle 同构；First=应用首个）。
//   2. argsSchema 的 apply 三态枚举 → QVariantMap {'kind','apply','preferred'} 承载。
//   3. CodeActionController（lightBulb 状态机）不承载（同 codeAction.h 差异 1）——
//      manualTriggerAtCurrentPosition 收敛为 collectActions 面板化调用面。

#include "editor/contrib/codeAction/browser/codeAction.h"

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

// 对位 codeActionCommands.ts :58 triggerCodeActionsForEditorSelection +
// codeActionController.ts :47 manualTriggerAtCurrentPosition：收集选区动作并按 autoApply
// 语义应用（First / IfSingle / Never——载体差异 1）。返回应用的 action 数。
int manualTriggerAtCurrentPosition(editor::ICodeEditor *editor, const CodeActionFilter &filter,
                                   CodeActionAutoApply autoApply);

// 对位 argsSchema（:22-57）的 QVariantMap 解析 → CodeActionCommandArgs::fromUser
//（common/types.h:132）承载：kind 写入 filter.include、apply/preferred 直传。
void parseCodeActionCommandArgs(const QVariantMap &userArgs, CodeActionFilter &filter, CodeActionAutoApply &autoApply,
                                bool &preferred);

} // namespace nextpilot::plotscope::editor
