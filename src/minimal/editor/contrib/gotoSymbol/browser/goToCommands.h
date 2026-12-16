#pragma once

// goToCommands.h —— 对位 VSCode
// `editor/contrib/gotoSymbol/browser/goToCommands.ts`（1.148.0）。
//
// 基准出处：SymbolNavigationAction（:75 abstract —— goToLocations/peekLocations 双分支：
// goto = :200 moveToLocation 首目标；peek = :230 ReferencesController.toggleWidget）、
// DefinitionAction（:253）、DeclarationAction（:380）、TypeDefinitionAction（:467）、
// ImplementationAction（:553）、ReferencesAction（:644）、GenericGoToLocationAction（:735）、
// registerAction2 五类 15 动作（:274-840：revealDefinition / revealDefinitionAside /
// peekDefinition / revealDeclaration / peekDeclaration / goToTypeDefinition /
// peekTypeDefinition / goToImplementation / peekImplementation / goToReferences /
// referenceSearch.trigger / goToLocation / goToLocations / peekLocations / findReferences）。
//
// 载体差异（登记）：
//   1. revealDefinitionAside（:314，分栏打开）不承载——本仓编辑器无分栏 editor pane 面
//      （登记 gap）；aside 变体与 goto 变体同语义（单编辑器）。
//   2. goToLocations/peekLocations/findReferences 三个注册式命令（:770-856）→
//      CommandsRegistry 命令承载（args QVariantMap {lineNumber, column, locations,
//      openInPeek} / references 触发面）；'editor.action.goToLocation'（:743）只是
//      GenericGoToLocationAction 的类 id、无 CommandsRegistry 注册 → 不承载独立命令
//      （PM 对位修正：原自造定位命令删除）；'editor.action.showReferences' 别名
//      （:856 registerCommandAlias）不承载（workbench 别名装配面 gap）。
//   3. peek 分支经 ReferencesController（peek/referencesController 对位物）；引用动作
//      （goToReferences / referenceSearch.trigger）全走 peek（基准 ReferencesAction
//      :650 openReferenceWidget 强制 peek 同构）。

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

namespace nextpilot::plotscope::editor {

// 对位 goToCommands.ts :75 SymbolNavigationAction（结果类命令面共用骨架）。
// kind: definition/declaration/implementation/typeDefinition/references。
enum class SymbolNavigationKind
{
    Definition,
    Declaration,
    Implementation,
    TypeDefinition,
    References,
};

} // namespace nextpilot::plotscope::editor
